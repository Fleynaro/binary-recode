// Module purpose: This module ports the semantic extraction boundary from Ghidra's ProgramDB managers onto the
// native MasterTable reader. It normalizes manager rows into the provider-neutral migration envelope while retaining
// the original schema, key, and typed columns so source facts not yet mapped to ReCode entities remain recoverable.
module;

#include <nlohmann/json.hpp>
#include <sqlite3.h>

export module recode.services.migrators.ghidra.gzf.entity_extractor;

import std;
import recode.core.address;
import recode.core.bytes;
import recode.core.contracts.migration;
import recode.core.diagnostics;
import recode.core.entity_namespace_inference;
import recode.core.flow;
import recode.core.generated_source;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.operand;
import recode.observability.telemetry;
import recode.services.migrators.ghidra.gzf.chained_buffer_reader;
import recode.services.migrators.ghidra.gzf.database_reader;
import recode.services.migrators.ghidra.gzf.bitfield_type_id;
import recode.services.migrators.ghidra.gzf.source_file_grouping;
import sleigh_runtime;

export namespace recode::services::migrators::ghidra::gzf {

namespace core = recode::core;
namespace contracts = recode::core::contracts;
namespace telemetry = recode::observability::telemetry;
using contracts::MigrationEntity;
using contracts::MigrationEntityHandler;
using contracts::MigrationEntityProgress;
using contracts::MigrationManifest;
using contracts::MigrationProgressHandler;
using contracts::MigrationProgressSnapshot;
using contracts::MigrationSourceInspection;
using Json = nlohmann::json;

/// Holds the optional local Sleigh decoder and the language context needed for saved Program-memory bytes.
///
/// Ghidra stores instruction prototype IDs separately from current instruction bytes in MemoryMapDB. The decoder is
/// optional because a valid archive may target a language whose compiled SLA is not shipped in this ReCode build.
struct GzfInstructionDecoder final {
    /// Decoder for one supported source language, or null when no local SLA can represent the language.
    std::unique_ptr<sleigh_runtime::Decoder> decoder;
    /// Processor context required to interpret prefixes and default operand widths in the source language.
    sleigh_runtime::ProcessorContext context;
};

/// Holds compact saved instruction bytes so millions of instruction rows do not repeat SQLite and JSON work.
///
/// Prototype payloads remain independently preserved as instruction_prototype entities. The cache contains only
/// decoded bytes and is capped so an unusually large source prototype table cannot dominate migration memory.
struct GzfInstructionPrototypeCache final {
    /// Saved instruction bytes keyed by their original Ghidra prototype record ID.
    std::unordered_map<std::string, std::vector<std::uint8_t>> bytes_by_id;
    /// Total number of cached bytes, used to keep lookup acceleration within a fixed memory budget.
    std::size_t cached_bytes{};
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

/// Normalized layout produced by a class-registered Ghidra dynamic-datatype resolver.
///
/// Dynamic layouts are resolved from saved Data instances because the GZF datatype row stores only the Java class,
/// not the instance-dependent component list. Fields use the same descriptor schema as persisted composites.
struct GzfDynamicTypeLayout final {
    /// Byte extent discovered from the bounded instance sample.
    std::uint32_t byte_length{};
    /// Natural alignment used by the materialized C++ structure.
    std::uint32_t alignment{};
    /// Canonical DataTypeField records matching the ordinary GZF composite model.
    Json fields{Json::array()};
    /// Ordinary datatype models synthesized for dynamic component types absent from persisted GZF tables.
    Json helper_types{Json::array()};

    /// Compares layouts from multiple instances of the same saved dynamic datatype.
    [[nodiscard]] bool operator==(const GzfDynamicTypeLayout&) const = default;
};

/// Keeps an instance sample at the provider's fixed byte cap without retaining a full Ghidra memory block.
struct GzfDynamicTypeSample final {
    /// Maximum source bytes inspected by a dynamic datatype provider.
    std::array<std::uint8_t, 400U> values{};
    /// Number of initialized bytes copied from the matching source sub-block.
    std::size_t size{};
};

/// Holds the canonical identity and bounded display name needed to normalize a Ghidra Data row without repeated
/// SQLite table probes. Oversized or uncached names retain a fallback marker so the row can still resolve exactly.
struct GzfResolvedDataType final {
    /// Provider-neutral identity shared with datatype entities and function signatures.
    std::string canonical_identity;
    /// Saved source spelling when it fit the bounded aggregate name budget.
    std::optional<std::string> source_name;
    /// Fixed storage extent used to promote defined Data records into canonical address-backed objects.
    std::uint32_t byte_length{};
    /// True when the exact name was omitted from the bounded map and must be loaded from the indexed source table.
    bool source_name_requires_lookup{};
    /// The type referenced by a typedef or array when its persisted byte extent is omitted.
    std::uint64_t referenced_type_id{};
    /// Fixed element count for arrays; typedef aliases use one when their referenced extent needs resolving.
    std::uint32_t referenced_element_count{};
    /// Whether `referenced_type_id` is available for generic byte-extent resolution.
    bool has_referenced_type{};
    /// Whether the entry is a fixed array whose count contributes to its inferred byte extent.
    bool is_array{};
    /// Persisted implementation class used to select an extensible dynamic-layout provider.
    std::string source_class_name;
    /// Instance-derived fixed layout when all observed Data rows agree on one representation.
    std::optional<GzfDynamicTypeLayout> dynamic_layout;
    /// True when instances of this dynamic datatype have conflicting component layouts.
    bool dynamic_layout_conflict{};
};

/// Bounded immutable lookup for source datatypes referenced by high-volume data rows and function signatures.
/// A complete catalog also proves that absent IDs can use Ghidra's deterministic unknown-type identity directly.
struct GzfDataTypeLookup final {
    /// Hash map type used by immutable lookup readers.
    using Entries = std::unordered_map<std::uint64_t, GzfResolvedDataType>;
    /// Canonical identities and bounded names indexed by saved Ghidra datatype ID.
    Entries entries;
    /// False only when the entry cap excluded at least one distinct source datatype ID.
    bool complete{true};
    /// Arrays whose omitted element extent was recovered from the referenced type graph.
    std::uint64_t inferred_array_sizes{};
    /// Arrays that had no recoverable fixed element extent in the bounded type graph.
    std::uint64_t unresolved_array_sizes{};
    /// Data instances inspected for registered dynamic datatype providers.
    std::uint64_t dynamic_data_instances_seen{};
    /// Dynamic instances for which a provider recovered a valid layout.
    std::uint64_t dynamic_data_instances_resolved{};
    /// Dynamic instances with missing bytes or invalid provider-specific layout.
    std::uint64_t dynamic_data_instances_unresolved{};
    /// Dynamic types whose instances did not agree on one materializable fixed layout.
    std::uint64_t dynamic_layout_conflicts{};
};

/// Immutable lookup for Ghidra calling-convention IDs, including whether it represents the full source table.
/// Completeness allows missing IDs to retain the source behavior (empty convention) without repeated SQLite seeks.
struct GzfCallingConventionLookup final {
    /// Hash map type used by immutable lookup readers.
    using Entries = std::unordered_map<std::uint64_t, std::string>;
    /// Saved convention names indexed by their numeric source IDs.
    Entries entries;
    /// False only when the configured entry cap excluded a distinct numeric source ID.
    bool complete{true};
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

/// Shares one initialized address range retained by the bounded string-decoding cache.
struct GzfMemoryByteSegment final {
    /// Inclusive starting default-space address for this decoded range.
    std::uint64_t start_address{};
    /// Immutable range bytes shared by string rows that address the same initialized memory segment.
    std::shared_ptr<const std::vector<std::uint8_t>> bytes;
};

/// Holds at most one exact instruction-byte sample copied from a bounded staged-memory window.
///
/// Ghidra's `Instructions` table stores prototype IDs, not concrete instruction bytes. The imported current bytes come
/// from MemoryMapDB and are sampled here without materializing an entire memory block or allocating per instruction.
struct GzfInstructionBytes final {
    /// Largest supported x86/ARM instruction byte count used by this extractor's decoder boundary.
    static constexpr std::size_t capacity{16U};
    /// Exact bytes copied from initialized Program memory at this instruction address.
    std::array<std::uint8_t, capacity> values{};
    /// Number of valid bytes copied, or zero when the address has no saved initialized memory.
    std::uint8_t size{};

    /// Exposes the valid prefix to the native Sleigh decoder.
    /// @return Exact initialized-memory prefix for one saved instruction address.
    [[nodiscard]] std::span<const std::uint8_t> view() const noexcept {
        return std::span<const std::uint8_t>{values}.first(size);
    }
};

/// Carries a typed instruction location and its bounded memory sample into a decode worker.
struct GzfInstructionInput final {
    /// Address decoded once by the table reader and reused by the worker and canonical listing model.
    core::Address address;
    /// Exact initialized bytes sampled from the bounded memory window, when available.
    GzfInstructionBytes memory_bytes;
};

/// Reads one named Ghidra schema column from a decoded typed-field array.
/// @param fields Parsed JSON array emitted by GzfDatabaseReader for one primary record.
/// @param field_name Persisted column name from the owning MasterTable descriptor.
/// @return The scalar value, a binary value object, null for a sparse column, or null when absent.
[[nodiscard]] inline Json parsed_field_value(const Json& fields, std::string_view field_name) {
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

/// Reads one named Ghidra schema column while reusing the last small streamed row's decoded JSON fields.
/// @param fields_json JSON array emitted by GzfDatabaseReader for one primary record.
/// @param field_name Persisted column name from the owning MasterTable descriptor.
/// @return The scalar value, a binary value object, null for a sparse column, or null when absent.
[[nodiscard]] inline Json field_value(std::string_view fields_json, std::string_view field_name) {
    // The extractor asks for several columns from the same row. Keep exactly one bounded row per thread so those
    // lookups share a single DOM parse; compare complete contents so allocator address reuse cannot return stale data.
    constexpr std::size_t maximum_cached_row_bytes{16U * 1024U};
    static thread_local std::string cached_source;
    static thread_local Json cached_fields;
    if (fields_json.size() > maximum_cached_row_bytes) {
        // A large variable field is parsed only for this lookup and is never retained past the current callback.
        cached_source.clear();
        cached_fields = nullptr;
        return parsed_field_value(Json::parse(fields_json, nullptr, false), field_name);
    }
    if (cached_source != fields_json) {
        cached_source.assign(fields_json);
        cached_fields = Json::parse(cached_source, nullptr, false);
    }
    return parsed_field_value(cached_fields, field_name);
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
        const auto address = decode_address(key);
        return address.space == "ram" ? "0x" + hexadecimal(address.offset)
                                       : address.space.name() + ":0x" + hexadecimal(address.offset);
    }

    /// Decodes an AddressMapDB key directly into the typed common address without formatting and reparsing text.
    /// @param key Raw signed DB LongField bits stored by a ProgramDB manager.
    /// @return Typed address with the same RAM, named-space, or opaque-key semantics as `decode`.
    [[nodiscard]] core::Address decode_address(std::uint64_t key) const {
        constexpr std::uint64_t address_type_mask{0x0fU};
        constexpr std::uint64_t base_index_mask{0x0fffffffU};
        constexpr std::uint64_t offset_mask{0xffffffffU};
        const auto type = (key >> 60U) & address_type_mask;
        if (type != 1U && type != 2U)
            return core::Address{core::AddressSpaceId{"ghidra-key"}, key};

        const auto base_index = (key >> 32U) & base_index_mask;
        const auto base = bases_.find(static_cast<std::int64_t>(base_index));
        if (base == bases_.end())
            return core::Address{core::AddressSpaceId{"ghidra-key"}, key};
        std::uint64_t address = base->second.offset + (key & offset_mask);
        if (type == 2U && base->second.space == "ram")
            address += image_offset_;
        const auto space = base->second.deleted ? "Deleted_" + base->second.space : base->second.space;
        return core::Address{core::AddressSpaceId{space}, address};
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

/// Keeps one packed Ghidra reference small while bounded workers build the larger common JSON entity.
///
/// Source addresses remain encoded as integers until a worker handles the fact. This avoids duplicating a decoded
/// address string for every edge while the owner fills a bounded batch, which matters for multi-million-reference
/// programs.
struct GzfReferenceFact final {
    /// Encoded FROM REFS address key that owns the outgoing relationship.
    std::uint64_t source_key{};
    /// Encoded target address or non-memory key stored in the packed reference list.
    std::uint64_t target_key{};
    /// Zero-based position within the owning Ghidra reference list, used in the stable relationship ID.
    std::uint64_t ordinal{};
    /// Optional Symbol database key attached to an external or symbol-backed reference.
    std::optional<std::uint64_t> symbol_id;
    /// Optional offset or shift value selected by the packed reference flags.
    std::optional<std::uint64_t> offset_or_shift;
    /// Persisted source flags describing origin, primary status, and optional metadata.
    std::uint8_t flags{};
    /// Persisted RefType identifier translated into the common relationship kind.
    std::uint8_t type_id{};
    /// Signed operand index, where a negative value means that no operand was saved.
    std::int8_t operand_index{};
};

/// Extracts native ProgramDB tables into common entity records and emits bounded per-family progress snapshots.
///
/// This boundary deliberately stores each source schema row inside the common envelope. That allows the current
/// projection to retain every supported primary record, including source-only manager state, without claiming that
/// opaque Ghidra records already satisfy ReCode's analysis-event invariants.
class GzfEntityExtractor final {
    /// Exact migration-progress total and stable shard counts for the streamed datatype catalog.
    struct SourceFileGroupingPlan final {
        /// Number of non-empty generated headers, including every namespace group and planned shard.
        std::uint64_t file_count{};
        /// Planned bounded shard count for each complete namespace/table root; one means no shard suffix is needed.
        std::unordered_map<std::string, std::uint32_t> shard_count_by_root;
        /// Numeric identities of function-definition types, used to keep private vfunction prototypes beside owners.
        std::unordered_set<std::uint64_t> function_signature_type_ids;
        /// One-hop pointer, array, and typedef relationships used to resolve aggregate callback fields.
        std::unordered_map<std::uint64_t, std::uint64_t> function_signature_wrapper_targets;
        /// Owner category IDs for generated composite member types stored under a synthetic Ghidra category.
        std::unordered_map<std::uint64_t, std::uint64_t> nested_composite_type_category_ids;
        /// Shared prefix plan applied to datatype, function, symbol, and namespace payloads before emission.
        core::EntityNamespaceInferencePlan entity_namespace_plan;
        /// Number of candidate observations accumulated in the temporary frequency table.
        std::uint64_t namespace_inference_candidate_observations{};
        /// Number of unique source namespace path nodes considered as entities.
        std::uint64_t namespace_inference_namespace_nodes{};
    };

    /// Builds typed common references in parallel while the caller retains bounded, ordered sink ownership.
    ///
    /// Reference facts are fixed-size source values, so this pool can process a 2,048-edge batch without multiplying
    /// the archive's reference count into a resident entity collection. Workers only read the immutable address map;
    /// the owner alone emits events and advances progress after results return in source order.
    class ReferenceTransformWorkers final {
    public:
        /// Converts one compact source fact into its typed provider-neutral edge.
        using Transform = std::function<core::Result<core::Reference>(const GzfReferenceFact&)>;

        /// Starts a bounded set of persistent workers for the source reference family.
        /// @param requested_workers Maximum concurrent address/model transforms selected for this archive.
        /// @param transform Pure conversion that reads immutable source metadata and returns one typed reference.
        ReferenceTransformWorkers(std::size_t requested_workers, Transform transform)
            : transform_(std::move(transform)) {
            workers_.reserve(requested_workers);
            for (std::size_t index{}; index < requested_workers; ++index) {
                try {
                    workers_.emplace_back([this] { worker_loop(); });
                } catch (const std::system_error&) {
                    // Keep already-started workers available when the host cannot honor the whole thread budget.
                    break;
                }
            }
        }

        /// Joins sleeping workers before the immutable address decoder or transform closure can be released.
        ~ReferenceTransformWorkers() {
            {
                std::scoped_lock lock{mutex_};
                stopping_ = true;
                ++generation_;
            }
            work_available_.notify_all();
            workers_.clear();
        }

        /// Prevents copied pools from sharing a work generation or result storage.
        ReferenceTransformWorkers(const ReferenceTransformWorkers&) = delete;

        /// Prevents copied pools from sharing a work generation or result storage.
        ReferenceTransformWorkers& operator=(const ReferenceTransformWorkers&) = delete;

        /// Reports how many workers survived bounded thread creation.
        /// @return Persistent worker count; fewer than two selects the caller's exact serial fallback.
        [[nodiscard]] std::size_t worker_count() const noexcept {
            return workers_.size();
        }

        /// Transforms one bounded fact batch concurrently and returns typed edges in source order.
        /// @param facts Fixed-size source facts owned by the caller until all workers complete this batch.
        /// @return Ordered typed references or the first malformed-reference diagnostic.
        [[nodiscard]] core::Result<std::vector<core::Reference>> transform_batch(
            const std::vector<GzfReferenceFact>& facts) {
            if (facts.empty())
                return std::vector<core::Reference>{};
            if (workers_.size() < 2U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "Parallel GZF reference transformation requires at least two worker threads"));

            std::vector<std::optional<core::Result<core::Reference>>> results(facts.size());
            {
                std::scoped_lock lock{mutex_};
                current_facts_ = &facts;
                current_results_ = &results;
                next_fact_.store(0U, std::memory_order_relaxed);
                active_workers_ = workers_.size();
                ++generation_;
            }
            work_available_.notify_all();
            {
                std::unique_lock lock{mutex_};
                batch_complete_.wait(lock, [this] { return active_workers_ == 0U; });
                current_facts_ = nullptr;
                current_results_ = nullptr;
            }

            std::vector<core::Reference> references;
            references.reserve(facts.size());
            for (std::size_t index{}; index < results.size(); ++index) {
                if (!results[index])
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unknown,
                        "A GZF reference worker did not return its assigned edge"));
                if (!*results[index])
                    return std::unexpected((*results[index]).error());
                references.push_back(std::move(**results[index]));
            }
            return std::move(references);
        }

    private:
        /// Converts disjoint fact ranges and stores every result in its original source-list position.
        void worker_loop() {
            std::uint64_t observed_generation{};
            for (;;) {
                std::unique_lock lock{mutex_};
                work_available_.wait(lock, [this, observed_generation] {
                    return stopping_ || generation_ != observed_generation;
                });
                if (stopping_)
                    return;
                observed_generation = generation_;
                const auto* facts = current_facts_;
                auto* results = current_results_;
                lock.unlock();

                for (;;) {
                    const auto index = next_fact_.fetch_add(facts_per_claim, std::memory_order_relaxed);
                    if (facts == nullptr || results == nullptr || index >= facts->size())
                        break;
                    const auto end = std::min(facts->size(), index + facts_per_claim);
                    for (auto fact_index = index; fact_index < end; ++fact_index) {
                        try {
                            (*results)[fact_index].emplace(transform_((*facts)[fact_index]));
                        } catch (const std::exception& error) {
                            (*results)[fact_index].emplace(std::unexpected(record_error(
                                "Unexpected GZF reference transformation error: " + std::string{error.what()},
                                "FROM REFS", std::to_string((*facts)[fact_index].ordinal))));
                        }
                    }
                }

                lock.lock();
                if (--active_workers_ == 0U)
                    batch_complete_.notify_one();
            }
        }

        /// Immutable reference transform closure shared across bounded batches.
        Transform transform_;
        /// Persistent workers process one batch at a time and retain no source entities between generations.
        std::vector<std::jthread> workers_;
        /// Protects published batch pointers, completion state, and shutdown signaling.
        std::mutex mutex_;
        /// Wakes workers when a new bounded batch is available or shutdown begins.
        std::condition_variable work_available_;
        /// Wakes the owner after all workers finish the active batch.
        std::condition_variable batch_complete_;
        /// Active compact source facts, valid only until all worker completions are observed.
        const std::vector<GzfReferenceFact>* current_facts_{};
        /// Distinct ordered result slots written by workers and consumed by the owner.
        std::vector<std::optional<core::Result<core::Reference>>>* current_results_{};
        /// Atomically reserves the next disjoint source-fact range.
        std::atomic_size_t next_fact_{};
        /// Groups adjacent short transforms to reduce atomic cursor contention without harming balance.
        static constexpr std::size_t facts_per_claim{32U};
        /// Incremented once per batch so waiting workers cannot miss a published generation.
        std::uint64_t generation_{};
        /// Number of workers still reading the currently published batch.
        std::size_t active_workers_{};
        /// Shutdown flag checked while holding mutex_.
        bool stopping_{};
    };

    /// Transforms a bounded instruction batch on persistent workers while preserving source-row order at emission.
    ///
    /// Each worker owns an isolated Sleigh translator because the shared runtime intentionally serializes mutable
    /// parser state. The extractor remains the sole writer, so normalized snapshot ordering and progress callbacks
    /// stay deterministic while expensive decoding can use several cores.
    class InstructionDecodeWorkers final {
    public:
        /// Starts up to the requested number of independent decoder workers for one Instructions table.
        /// @param language_id Source Program language identity used to choose the matching compiled SLA.
        /// @param requested_workers Upper bound selected from hardware concurrency and instruction-table size.
        /// @param transform Pure per-row snapshot builder; shared source lookups use the worker-safe source index.
        InstructionDecodeWorkers(std::string language_id, std::size_t requested_workers,
                                  std::function<core::Result<core::Instruction>(
                                     const GzfDatabaseRecord&, const GzfInstructionDecoder&,
                                     const GzfInstructionInput&)> transform)
            : language_id_(std::move(language_id)), transform_(std::move(transform)) {
            workers_.reserve(requested_workers);
            for (std::size_t index{}; index < requested_workers; ++index) {
                try {
                    workers_.emplace_back([this] { worker_loop(); });
                } catch (const std::system_error&) {
                    // Keep already-created workers usable if the host cannot provide the full concurrency budget.
                    break;
                }
            }
        }

        /// Stops waiting workers and joins them before any referenced extraction state can be released.
        ~InstructionDecodeWorkers() {
            {
                std::scoped_lock lock{mutex_};
                stopping_ = true;
                ++generation_;
            }
            work_available_.notify_all();
            workers_.clear();
        }

        /// Prevents copied pools from sharing worker queues or decoder ownership.
        InstructionDecodeWorkers(const InstructionDecodeWorkers&) = delete;

        /// Prevents copied pools from sharing worker queues or decoder ownership.
        InstructionDecodeWorkers& operator=(const InstructionDecodeWorkers&) = delete;

        /// Reports how many workers survived bounded thread creation on this host.
        /// @return Persistent worker count; fewer than two selects the caller's serial fallback.
        [[nodiscard]] std::size_t worker_count() const noexcept {
            return workers_.size();
        }

        /// Decodes one bounded row batch in parallel, returning typed snapshots in source scan order.
        /// @param rows Owned rows whose strings stay alive until every worker has completed the current batch.
        /// @return Ordered instruction snapshots, or the first source-row diagnostic raised by a worker.
        [[nodiscard]] core::Result<std::vector<core::Instruction>> transform_batch(
            const std::vector<GzfDatabaseRecord>& rows,
            const std::vector<GzfInstructionInput>& instruction_inputs) {
            if (rows.empty())
                return std::vector<core::Instruction>{};
            if (rows.size() != instruction_inputs.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A GZF typed instruction batch does not match its source-row batch"));
            if (workers_.size() < 2U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "Parallel GZF instruction decoding requires at least two worker threads"));

            std::vector<std::optional<core::Result<core::Instruction>>> results(rows.size());
            {
                std::scoped_lock lock{mutex_};
                current_rows_ = &rows;
                current_instruction_inputs_ = &instruction_inputs;
                current_results_ = &results;
                next_row_.store(0U, std::memory_order_relaxed);
                active_workers_ = workers_.size();
                ++generation_;
            }
            work_available_.notify_all();
            {
                std::unique_lock lock{mutex_};
                batch_complete_.wait(lock, [this] { return active_workers_ == 0U; });
                current_rows_ = nullptr;
                current_instruction_inputs_ = nullptr;
                current_results_ = nullptr;
            }

            std::vector<core::Instruction> instructions;
            instructions.reserve(rows.size());
            for (std::size_t index{}; index < results.size(); ++index) {
                if (!results[index])
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unknown,
                        "A GZF instruction worker did not return its assigned row"));
                if (!*results[index])
                    return std::unexpected((*results[index]).error());
                instructions.push_back(std::move(**results[index]));
            }
            return instructions;
        }

    private:
        /// Decodes assigned rows using one worker-owned translator and one immutable source lookup context.
        void worker_loop() {
            auto decoder = GzfEntityExtractor::create_instruction_decoder(
                language_id_, sleigh_runtime::DecoderRuntimeSharing::isolated);
            std::uint64_t observed_generation{};
            for (;;) {
                std::unique_lock lock{mutex_};
                work_available_.wait(lock, [this, observed_generation] {
                    return stopping_ || generation_ != observed_generation;
                });
                if (stopping_)
                    return;
                observed_generation = generation_;
                const auto* rows = current_rows_;
                auto* results = current_results_;
                const auto* instruction_inputs = current_instruction_inputs_;
                lock.unlock();

                std::size_t range_begin{};
                std::size_t range_end{};
                for (;;) {
                    if (range_begin == range_end) {
                        range_begin = next_row_.fetch_add(instruction_rows_per_claim, std::memory_order_relaxed);
                        if (rows == nullptr || instruction_inputs == nullptr || results == nullptr ||
                            range_begin >= rows->size())
                            break;
                        range_end = std::min(rows->size(), range_begin + instruction_rows_per_claim);
                    }
                    const auto index = range_begin++;
                    try {
                        (*results)[index].emplace(
                            transform_((*rows)[index], decoder, (*instruction_inputs)[index]));
                    } catch (const std::exception& error) {
                        (*results)[index].emplace(std::unexpected(record_error(
                            "Unexpected instruction-row decoding error: " + std::string{error.what()},
                            "Instructions", (*rows)[index].key)));
                    }
                }

                lock.lock();
                if (--active_workers_ == 0U)
                    batch_complete_.notify_one();
            }
        }

        /// Source language identity copied into each independent worker decoder.
        std::string language_id_;
        /// Snapshot conversion callback shared read-only by the worker threads.
        std::function<core::Result<core::Instruction>(
            const GzfDatabaseRecord&, const GzfInstructionDecoder&, const GzfInstructionInput&)> transform_;
        /// Persistent workers each retain their own mutable Sleigh runtime between bounded batches.
        std::vector<std::jthread> workers_;
        /// Protects batch pointers, completion counts, and worker generation publication.
        std::mutex mutex_;
        /// Wakes workers for a newly published batch or pool shutdown.
        std::condition_variable work_available_;
        /// Wakes the extractor when every worker has finished the current bounded batch.
        std::condition_variable batch_complete_;
        /// Current immutable source batch; valid only while active_workers_ is nonzero.
        const std::vector<GzfDatabaseRecord>* current_rows_{};
        /// Typed addresses and bounded memory-byte samples prepared serially before decoding the current batch.
        const std::vector<GzfInstructionInput>* current_instruction_inputs_{};
        /// Per-row snapshots written at distinct indices before the batch completion notification.
        std::vector<std::optional<core::Result<core::Instruction>>>* current_results_{};
        /// Next row claimed by a worker without serializing the expensive transformation.
        std::atomic_size_t next_row_{};
        /// Reserves adjacent rows in one atomic operation to reduce shared-cursor cache-line traffic on millions of instructions.
        static constexpr std::size_t instruction_rows_per_claim{32U};
        /// Incremented once per batch so workers cannot miss notifications between scans.
        std::uint64_t generation_{};
        /// Number of workers that still own a row range in the active batch.
        std::size_t active_workers_{};
        /// Shutdown flag read only while holding mutex_.
        bool stopping_{};
    };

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
        telemetry::Span extraction_span{"migration.ghidra.gzf.extract", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
        extraction_span.attribute("recode.migration.format_id", inspection.format.id);
        extraction_span.attribute("recode.migration.source_bytes", static_cast<std::int64_t>(std::min<std::uint64_t>(
            inspection.source_size_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        if (!accept)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A GZF migration requires an entity receiver",
                "Provide a callback that accepts normalized entities before starting extraction."));

        const auto catalog = GzfDatabaseReader::read_table_catalog(database_path);
        if (!catalog)
            return std::unexpected(catalog.error());
        // Reference cardinality is needed for stable progress totals, but its archive scan is independent of source
        // join indexing. Overlap the two bounded streaming reads so a multi-million-row reference table does not add a
        // full serial pass to the migration's critical path.
        std::optional<std::future<core::Result<std::uint64_t>>> reference_count_task;
        const auto reference_table = std::ranges::find_if(*catalog, [](const GzfTableDescriptor& table) {
            return table.indexed_column == -1 && table.name == "FROM REFS" && table.record_count >= 256U;
        });
        if (reference_table != catalog->end()) {
            auto reference_catalog = *catalog;
            auto reference_database_path = database_path;
            auto reference_context = telemetry::capture_context(telemetry::current_operation_id());
            try {
                reference_count_task.emplace(std::async(
                    std::launch::async,
                    [path = std::move(reference_database_path), catalog = std::move(reference_catalog),
                     context = std::move(reference_context)] {
                        telemetry::ContextScope context_scope{context};
                        return count_saved_references(path, catalog);
                    }));
                telemetry::log_required(
                    telemetry::Severity::info, "project", "GZF reference counting overlapped with source indexing",
                    std::array{telemetry::Field{"recode.migration.source_table", std::string{"FROM REFS"}},
                               telemetry::Field{"recode.migration.source_rows_total",
                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                    reference_table->record_count,
                                                    static_cast<std::uint64_t>(
                                                        std::numeric_limits<std::int64_t>::max())))}});
            } catch (const std::system_error& error) {
                telemetry::log_required(
                    telemetry::Severity::warning, "project",
                    "GZF reference-count worker unavailable; using serial preflight",
                    std::array{telemetry::Field{"recode.migration.worker_start_error", std::string{error.what()}}});
            }
        }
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
            "Calling Conventions", "Thunk Functions", "Categories"};
        std::uint64_t staged_source_rows{};
        std::uint64_t source_rows_total{};
        std::uint64_t indexed_source_table_count{};
        for (const auto& table : *catalog) {
            if (table.indexed_column == -1 && dependency_tables.contains(table.name)) {
                ++indexed_source_table_count;
                source_rows_total = table.record_count > std::numeric_limits<std::uint64_t>::max() - source_rows_total
                                        ? std::numeric_limits<std::uint64_t>::max()
                                        : source_rows_total + table.record_count;
            }
        }
        {
            telemetry::Span stage_span{"migration.ghidra.gzf.source_index", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
            auto last_source_progress_log = std::chrono::steady_clock::now();
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF source-table indexing started",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"source_index"}},
                           telemetry::Field{"recode.migration.source_rows_total", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(source_rows_total,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.source_table_count",
                                            static_cast<std::int64_t>(indexed_source_table_count)}});
            for (const auto& table : *catalog) {
                if (table.indexed_column != -1 || !dependency_tables.contains(table.name))
                    continue;
                std::uint64_t table_rows_completed{};
                const auto staged = GzfDatabaseReader::for_each_table_record(
                    database_path, table, [&](GzfDatabaseRecord row) -> core::Result<void> {
                        if (const auto inserted = source_index.insert_record(table.name, row); !inserted)
                            return inserted;
                        ++staged_source_rows;
                        ++table_rows_completed;
                        if (staged_source_rows % 8192U == 0U) {
                            const auto now = std::chrono::steady_clock::now();
                            if (now - last_source_progress_log >= std::chrono::seconds{3}) {
                                const auto percent = source_rows_total == 0U ? 0.0 : std::min(
                                    100.0, static_cast<double>(staged_source_rows) * 100.0 /
                                               static_cast<double>(source_rows_total));
                                telemetry::log_required(
                                    telemetry::Severity::info, "project", "GZF source-table indexing progress",
                                    std::array{telemetry::Field{"recode.migration.phase", std::string{"source_index"}},
                                               telemetry::Field{"recode.migration.source_table", table.name},
                                               telemetry::Field{"recode.migration.table_rows_completed",
                                                                static_cast<std::int64_t>(table_rows_completed)},
                                               telemetry::Field{"recode.migration.table_rows_total",
                                                                static_cast<std::int64_t>(table.record_count)},
                                               telemetry::Field{"recode.migration.source_rows_completed",
                                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                                    staged_source_rows,
                                                                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                                               telemetry::Field{"recode.migration.source_rows_total",
                                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                                    source_rows_total,
                                                                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                                               telemetry::Field{"recode.migration.progress_percent", percent}});
                                last_source_progress_log = now;
                            }
                        }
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
                if (!staged) {
                    stage_span.fail(staged.error(), "stage_source_tables");
                    extraction_span.fail(staged.error(), "stage_source_tables");
                    return std::unexpected(staged.error());
                }
                telemetry::log_required(
                    telemetry::Severity::info, "project", "GZF source table indexed",
                    std::array{telemetry::Field{"recode.migration.phase", std::string{"source_index"}},
                               telemetry::Field{"recode.migration.source_table", table.name},
                               telemetry::Field{"recode.migration.table_rows_completed",
                                                static_cast<std::int64_t>(table_rows_completed)},
                               telemetry::Field{"recode.migration.table_rows_total",
                                                static_cast<std::int64_t>(table.record_count)},
                               telemetry::Field{"recode.migration.source_rows_completed",
                                                static_cast<std::int64_t>(staged_source_rows)},
                               telemetry::Field{"recode.migration.source_rows_total",
                                                static_cast<std::int64_t>(source_rows_total)}});
            }
            if (const auto committed = source_index.finish_writes(); !committed) {
                stage_span.fail(committed.error(), "index_source_tables");
                extraction_span.fail(committed.error(), "index_source_tables");
                return std::unexpected(committed.error());
            }
            const auto receiver_index_started = std::chrono::steady_clock::now();
            auto receiver_index_result = build_receiver_type_index(source_index);
            if (!receiver_index_result) {
                stage_span.fail(receiver_index_result.error(), "index_receiver_types");
                extraction_span.fail(receiver_index_result.error(), "index_receiver_types");
                return std::unexpected(receiver_index_result.error());
            }
            stage_span.attribute("recode.migration.receiver_class_rows_indexed",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(
                                     receiver_index_result->class_rows,
                                     static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.attribute("recode.migration.receiver_pointer_rows_indexed",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(
                                     receiver_index_result->pointer_rows,
                                     static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.attribute("recode.migration.receiver_type_index_elapsed_ms",
                                 std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::steady_clock::now() - receiver_index_started).count());
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF receiver datatype lookup index completed",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"source_index"}},
                           telemetry::Field{"recode.migration.receiver_class_rows_indexed",
                                            static_cast<std::int64_t>(receiver_index_result->class_rows)},
                           telemetry::Field{"recode.migration.receiver_pointer_rows_indexed",
                                            static_cast<std::int64_t>(receiver_index_result->pointer_rows)},
                           telemetry::Field{"recode.migration.receiver_type_index_elapsed_ms",
                                            std::chrono::duration_cast<std::chrono::milliseconds>(
                                                std::chrono::steady_clock::now() - receiver_index_started).count()}});
            stage_span.attribute("recode.migration.source_rows_staged", static_cast<std::int64_t>(std::min<std::uint64_t>(
                staged_source_rows, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.attribute("recode.migration.source_table_count", static_cast<std::int64_t>(indexed_source_table_count));
            stage_span.attribute("recode.migration.function_parameter_rows_staged",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(
                                     source_index.function_parameter_rows_staged(),
                                     static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.result("completed");
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF source-table indexing completed",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"source_index"}},
                           telemetry::Field{"recode.migration.source_rows_completed", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(staged_source_rows,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.source_rows_total", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(source_rows_total,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))}});
        }

        const auto instruction_prototypes_result = load_instruction_prototype_cache(source_index);
        if (!instruction_prototypes_result) {
            extraction_span.fail(instruction_prototypes_result.error(), "cache_instruction_prototypes");
            return std::unexpected(instruction_prototypes_result.error());
        }
        const auto& instruction_prototypes = *instruction_prototypes_result;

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
        std::uint64_t saved_reference_count{};
        std::uint64_t initialized_memory_count{};
        std::uint64_t generated_source_file_count{};
        SourceFileGroupingPlan generated_source_grouping_plan;
        {
            telemetry::Span stage_span{"migration.ghidra.gzf.preflight_counts", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
            for (const auto& table : *catalog) {
                if (table.indexed_column != -1 || table.name != "Data")
                    continue;
                GzfScanProgress scan_progress{"string_count", table.name, table.record_count,
                                               "string_entities_found"};
                std::uint64_t rows_scanned{};
                const auto counted = GzfDatabaseReader::for_each_table_record(
                    database_path, table, [&](GzfDatabaseRecord row) -> core::Result<void> {
                        const auto is_string = is_string_data(row, string_types);
                        if (!is_string)
                            return std::unexpected(is_string.error());
                        if (*is_string)
                            ++string_record_count;
                        scan_progress.advance(++rows_scanned, string_record_count);
                        return core::Result<void>{};
                    });
                if (!counted) {
                    stage_span.fail(counted.error(), "count_string_entities");
                    extraction_span.fail(counted.error(), "count_string_entities");
                    return std::unexpected(counted.error());
                }
                scan_progress.finish(rows_scanned, string_record_count);
            }
            core::Result<std::uint64_t> references = std::unexpected(core::Error::make(
                core::DiagnosticCode::unknown, "The GZF reference count did not complete"));
            if (reference_count_task) {
                try {
                    references = reference_count_task->get();
                } catch (const std::exception& error) {
                    references = std::unexpected(core::Error::make(
                        core::DiagnosticCode::unknown, "The GZF reference-count worker failed", error.what()));
                }
            } else {
                references = count_saved_references(database_path, *catalog);
            }
            const auto initialized_memory = count_initialized_memory_entities(
                source_index, primary_table_record_count(*catalog, "Sub Memory Blocks"));
            auto generated_source_plan = count_unique_generated_source_groups(*catalog, source_index);
            if (!references || !initialized_memory || !generated_source_plan) {
                const auto& error = !references ? references.error()
                                  : !initialized_memory ? initialized_memory.error()
                                                        : generated_source_plan.error();
                stage_span.fail(error, "count_entity_totals");
                extraction_span.fail(error, "count_entity_totals");
                return std::unexpected(error);
            }
            saved_reference_count = *references;
            initialized_memory_count = *initialized_memory;
            generated_source_grouping_plan = std::move(*generated_source_plan);
            generated_source_file_count = generated_source_grouping_plan.file_count;
            stage_span.attribute("recode.migration.string_entity_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
                string_record_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.attribute("recode.migration.reference_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
                saved_reference_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.attribute("recode.migration.initialized_memory_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
                initialized_memory_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.attribute("recode.migration.generated_source_file_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
                generated_source_file_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            stage_span.result("completed");
        }
        ProgressTracker progress{report, progress_totals(
            *catalog, initialized_memory_count, string_record_count, saved_reference_count,
            generated_source_file_count)};
        std::uint64_t omitted_raw_payload_rows{};
        std::uint64_t omitted_raw_payload_tables{};
        std::uint64_t normalized_reference_side_rows{};
        for (const auto& table : *catalog) {
            if (table.indexed_column != -1 || table.name == "Program" || table.name == "Metadata")
                continue;
            const auto kind = entity_kind(table.name);
            if (kind != "database_record" && kind != "reference_storage")
                continue;
            ++omitted_raw_payload_tables;
            omitted_raw_payload_rows = table.record_count > std::numeric_limits<std::uint64_t>::max() -
                    omitted_raw_payload_rows
                ? std::numeric_limits<std::uint64_t>::max()
                : omitted_raw_payload_rows + table.record_count;
            if (table.name.starts_with("FromBigRefList_"))
                normalized_reference_side_rows = table.record_count >
                        std::numeric_limits<std::uint64_t>::max() - normalized_reference_side_rows
                    ? std::numeric_limits<std::uint64_t>::max()
                    : normalized_reference_side_rows + table.record_count;
        }
        telemetry::log_required(
            telemetry::Severity::info, "project", "GZF noncanonical source rows excluded from entity history",
            std::array{telemetry::Field{"recode.migration.raw_payload_tables_omitted",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            omitted_raw_payload_tables,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.raw_payload_rows_omitted",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            omitted_raw_payload_rows,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.normalized_reference_side_rows",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            normalized_reference_side_rows,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))}});
        {
            telemetry::Span stage_span{"migration.ghidra.gzf.file_bytes", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
            const auto cached_file_bytes = stage_file_bytes(
                database_path, source_index, primary_table_record_count(*catalog, "File Bytes"));
            if (!cached_file_bytes) {
                stage_span.fail(cached_file_bytes.error(), "stage_file_bytes");
                extraction_span.fail(cached_file_bytes.error(), "stage_file_bytes");
                return std::unexpected(cached_file_bytes.error());
            }
            stage_span.result("completed");
        }
        const auto program_result = emit(program_entity, accept, progress);
        if (!program_result)
            return std::unexpected(program_result.error());
        const auto program_payload = Json::parse(program_entity.payload_json);
        const auto builtin_type_widths = source_builtin_type_widths(program_payload);
        GzfDataTypeLookup data_type_lookup;
        {
            // Keep this span around only the precomputed lookup build; a wider lifetime would mislabel every later
            // import stage as a child and make the migration trace misleading during performance investigations.
            telemetry::Span data_type_lookup_span{"migration.ghidra.gzf.data_type_lookup",
                                                  telemetry::current_operation_id(),
                                                  telemetry::SpanKind::internal, "project"};
            const auto source_language_id = program_payload.value("language_id", std::string{});
            const bool source_big_endian = source_language_id.find(":BE:") != std::string::npos;
            auto data_type_lookup_result = build_data_type_lookup(
                database_path, *catalog, *address_decoder, source_big_endian, source_index, builtin_type_widths);
            if (!data_type_lookup_result) {
                data_type_lookup_span.fail(data_type_lookup_result.error(), "resolve_data_type_metadata");
                extraction_span.fail(data_type_lookup_result.error(), "resolve_data_type_metadata");
                return std::unexpected(data_type_lookup_result.error());
            }
            data_type_lookup = std::move(*data_type_lookup_result);
            data_type_lookup_span.attribute("recode.migration.data_type_lookup_entries",
                                            static_cast<std::int64_t>(std::min<std::size_t>(
                                                data_type_lookup.entries.size(),
                                                static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
            data_type_lookup_span.attribute("recode.migration.data_type_lookup_complete",
                                            data_type_lookup.complete);
            data_type_lookup_span.attribute(
                "recode.migration.data_type_lookup_inferred_array_sizes",
                static_cast<std::int64_t>(std::min<std::uint64_t>(
                    data_type_lookup.inferred_array_sizes,
                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            data_type_lookup_span.attribute(
                "recode.migration.data_type_lookup_unresolved_array_sizes",
                static_cast<std::int64_t>(std::min<std::uint64_t>(
                    data_type_lookup.unresolved_array_sizes,
                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            data_type_lookup_span.attribute(
                "recode.migration.data_type_lookup_dynamic_instances_seen",
                static_cast<std::int64_t>(std::min<std::uint64_t>(
                    data_type_lookup.dynamic_data_instances_seen,
                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            data_type_lookup_span.attribute(
                "recode.migration.data_type_lookup_dynamic_instances_resolved",
                static_cast<std::int64_t>(std::min<std::uint64_t>(
                    data_type_lookup.dynamic_data_instances_resolved,
                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            data_type_lookup_span.attribute(
                "recode.migration.data_type_lookup_dynamic_instances_unresolved",
                static_cast<std::int64_t>(std::min<std::uint64_t>(
                    data_type_lookup.dynamic_data_instances_unresolved,
                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            data_type_lookup_span.attribute(
                "recode.migration.data_type_lookup_dynamic_layout_conflicts",
                static_cast<std::int64_t>(std::min<std::uint64_t>(
                    data_type_lookup.dynamic_layout_conflicts,
                    static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            data_type_lookup_span.result("completed");
        }
        telemetry::log_required(
            telemetry::Severity::info, "project", "GZF defined-data datatype lookup completed",
            std::array{telemetry::Field{"recode.migration.data_type_lookup_entries",
                                        static_cast<std::int64_t>(std::min<std::size_t>(
                                            data_type_lookup.entries.size(),
                                            static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.data_type_lookup_complete",
                                        data_type_lookup.complete},
                       telemetry::Field{"recode.migration.data_type_lookup_inferred_array_sizes",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            data_type_lookup.inferred_array_sizes,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.data_type_lookup_unresolved_array_sizes",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            data_type_lookup.unresolved_array_sizes,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.data_type_lookup_dynamic_instances_seen",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            data_type_lookup.dynamic_data_instances_seen,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.data_type_lookup_dynamic_instances_resolved",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            data_type_lookup.dynamic_data_instances_resolved,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.data_type_lookup_dynamic_instances_unresolved",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            data_type_lookup.dynamic_data_instances_unresolved,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                       telemetry::Field{"recode.migration.data_type_lookup_dynamic_layout_conflicts",
                                        static_cast<std::int64_t>(std::min<std::uint64_t>(
                                            data_type_lookup.dynamic_layout_conflicts,
                                            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))}});
        GzfCallingConventionLookup calling_convention_lookup;
        {
            telemetry::Span convention_lookup_span{"migration.ghidra.gzf.calling_convention_lookup",
                                                    telemetry::current_operation_id(),
                                                    telemetry::SpanKind::internal, "project"};
            auto convention_lookup_result = build_calling_convention_lookup(source_index);
            if (!convention_lookup_result) {
                convention_lookup_span.fail(convention_lookup_result.error(), "read_calling_conventions");
                extraction_span.fail(convention_lookup_result.error(), "read_calling_conventions");
                return std::unexpected(convention_lookup_result.error());
            }
            calling_convention_lookup = std::move(*convention_lookup_result);
            convention_lookup_span.attribute("recode.migration.calling_convention_lookup_entries",
                                             static_cast<std::int64_t>(calling_convention_lookup.entries.size()));
            convention_lookup_span.attribute("recode.migration.calling_convention_lookup_complete",
                                             calling_convention_lookup.complete);
            convention_lookup_span.result("completed");
        }
        telemetry::log_required(
            telemetry::Severity::info, "project", "GZF function calling-convention lookup completed",
            std::array{telemetry::Field{"recode.migration.calling_convention_lookup_entries",
                                        static_cast<std::int64_t>(calling_convention_lookup.entries.size())},
                       telemetry::Field{"recode.migration.calling_convention_lookup_complete",
                                        calling_convention_lookup.complete}});
        const auto instruction_language_id = program_payload.value("language_id", std::string{});
        const auto instruction_table = std::ranges::find(*catalog, "Instructions", &GzfTableDescriptor::name);
        const auto instruction_workers = instruction_table == catalog->end()
                                             ? 1U
                                             : recommended_instruction_worker_count(
                                                   instruction_table->record_count, instruction_language_id);
        const bool parallel_instruction_decode = instruction_workers >= 2U;
        // The supported parallel path owns isolated decoders in workers; load the shared decoder only for serial input.
        GzfInstructionDecoder instruction_decoder;
        if (!parallel_instruction_decode)
            instruction_decoder = create_instruction_decoder(instruction_language_id);

        // The runtime needs the primary executable before it can open the destination project. Emit the
        // reconstructed File Bytes entity immediately after Program so the migration RPC can materialize
        // the binary without buffering an unbounded prefix of later project entities.
        const auto file_bytes_table = std::ranges::find(*catalog, "File Bytes", &GzfTableDescriptor::name);
        if (file_bytes_table != catalog->end()) {
            telemetry::Span file_bytes_span{"migration.ghidra.gzf.file_bytes_entities",
                                            telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                            "project"};
            file_bytes_span.attribute("recode.migration.file_bytes_rows_total",
                                      static_cast<std::int64_t>(std::min<std::uint64_t>(
                                          file_bytes_table->record_count,
                                          static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            GzfScanProgress file_bytes_progress{"file_bytes_entities", file_bytes_table->name,
                                                 file_bytes_table->record_count};
            std::uint64_t file_bytes_rows_completed{};
            const auto streamed = source_index.for_each_record(
                file_bytes_table->name, [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                    auto payload = build_record_payload(
                        *file_bytes_table, row, *address_decoder, source_index, instruction_decoder,
                        builtin_type_widths, instruction_prototypes);
                    if (!payload)
                        return std::unexpected(payload.error());
                    const auto bytes = source_index.file_bytes_original_contents(row.key);
                    if (!bytes)
                        return std::unexpected(bytes.error());
                    (*payload)["original_bytes_hex"] = hexadecimal_bytes(*bytes);
                    const auto emitted = emit(MigrationEntity{
                        "memory_file_bytes", source_id(file_bytes_table->name, row.key), payload->dump()},
                        accept, progress);
                    if (!emitted)
                        return emitted;
                    ++file_bytes_rows_completed;
                    file_bytes_progress.advance(file_bytes_rows_completed);
                    return {};
                });
            if (!streamed) {
                file_bytes_span.fail(streamed.error(), "emit_file_bytes_entities");
                extraction_span.fail(streamed.error(), "emit_file_bytes_entities");
                return std::unexpected(streamed.error());
            }
            file_bytes_progress.finish(file_bytes_rows_completed);
            file_bytes_span.attribute("recode.migration.file_bytes_rows_completed",
                                      static_cast<std::int64_t>(file_bytes_rows_completed));
            file_bytes_span.result("completed");
        }

        {
            telemetry::Span stage_span{"migration.ghidra.gzf.memory_entities", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
            const auto emitted_memory = stream_memory_byte_entities(
                database_path, source_index, *address_decoder, accept, progress);
            if (!emitted_memory) {
                stage_span.fail(emitted_memory.error(), "emit_memory_bytes");
                extraction_span.fail(emitted_memory.error(), "emit_memory_bytes");
                return std::unexpected(emitted_memory.error());
            }
            stage_span.result("completed");
        }

        // Imported source grouping mirrors Ghidra's category headers while descriptors still stream directly to
        // the snapshot sink. Only generic file identity/path and role membership metadata is retained.
        struct ImportedGeneratedSourceFile final {
            /// Stable generic file identity assigned to one Ghidra namespace header or shard.
            std::string id;
            /// Safe project-relative header path shared by the namespace's canonical datatypes.
            std::string relative_path;
            /// Canonical entity roles owned by this generic physical file.
            std::vector<core::GeneratedSourceFileMember> members;
        /// Type-owned uses of function-definition types, in field and source discovery order.
            std::vector<core::GeneratedTypeFunctionOwner> function_signature_owners;
        };
        std::vector<ImportedGeneratedSourceFile> imported_generated_source_files;
        std::unordered_map<std::string, std::size_t> imported_source_file_group_index;
        std::unordered_map<std::string, std::vector<std::uint16_t>> type_shard_occupancy;
        std::set<std::string> emitted_dynamic_helper_type_ids;
        std::set<std::string> occupied_type_source_paths;
        static constexpr std::size_t maximum_function_signature_owner_relations{1'000'000U};
        std::size_t function_signature_owner_relation_count{};
        bool function_signature_owner_tracking_complete{true};
        std::vector<core::GeneratedTypeFunctionOwner> external_function_signature_owners;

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
        /// Converts one untrusted archive namespace component into a stable portable path component.
        const auto safe_path_component = [&](std::string_view value) {
            return core::generated_source_path_component(value);
        };
        /// Makes a case-insensitive comparison key because generated projects are commonly opened on Windows.
        const auto type_path_key = [](std::string value) {
            for (auto& character : value)
                if (character >= 'A' && character <= 'Z')
                    character = static_cast<char>(character - 'A' + 'a');
            return value;
        };
        /// Builds a namespace-aligned header path or a bounded shard below that namespace.
        const auto make_generated_source_file = [&](const GzfSourceFileGroup& group) {
            std::vector<std::string> category_components;
            std::size_t begin{};
            while (begin < group.category_path.size()) {
                const auto separator = group.category_path.find("::", begin);
                const auto end = separator == std::string::npos ? group.category_path.size() : separator;
                category_components.push_back(safe_path_component(
                    std::string_view{group.category_path}.substr(begin, end - begin)));
                if (separator == std::string_view::npos)
                    break;
                begin = separator + 2U;
            }
            std::string file_stem;
            if (category_components.empty()) {
                // Global-scope types live together below one explicit namespace folder.
                category_components.emplace_back("_global");
                file_stem = safe_path_component(group.file_stem.empty() ? "_global" : group.file_stem);
            } else {
                for (auto& component : category_components) {
                    if (component.ends_with(".h"))
                        component.resize(component.size() - 2U);
                    if (component.empty())
                        component = "unnamed";
                }
                file_stem = safe_path_component(group.file_stem.empty() ? category_components.back()
                                                                         : group.file_stem);
            }
            auto filename = file_stem + ".h";
            auto relative_path = core::generated_source_type_header_relative_path(
                "types/ghidra", category_components, filename, group.key);
            if (!occupied_type_source_paths.emplace(type_path_key(relative_path.generic_string())).second) {
                // Distinct source categories may collapse to the same safe path on a case-insensitive filesystem.
                filename = file_stem.substr(0U, 38U) + "__" + stable_path_suffix(group.key) + ".h";
                relative_path.replace_filename(filename);
                auto candidate = relative_path.generic_string();
                for (std::uint32_t collision{};
                     !occupied_type_source_paths.emplace(type_path_key(candidate)).second; ++collision) {
                    relative_path.replace_filename(file_stem + "__" + stable_path_suffix(group.key) + "_" +
                                                   std::to_string(collision + 1U) + ".h");
                    candidate = relative_path.generic_string();
                }
            }
            const auto file_id = "generated-source:" + relative_path.generic_string();
            return ImportedGeneratedSourceFile{file_id, relative_path.generic_string(), {}};
        };

        std::atomic<std::uint64_t> function_type_lookup_hits{};
        std::atomic<std::uint64_t> function_type_lookup_catalog_misses{};
        std::atomic<std::uint64_t> function_type_lookup_fallbacks{};
        std::atomic<std::uint64_t> function_field_dom_fallbacks{};
        std::atomic<std::uint64_t> function_convention_lookup_hits{};
        std::atomic<std::uint64_t> function_convention_lookup_catalog_misses{};
        std::atomic<std::uint64_t> function_convention_lookup_fallbacks{};
        std::vector<const GzfTableDescriptor*> extraction_tables;
        extraction_tables.reserve(catalog->size());
        for (const auto& table : *catalog)
            extraction_tables.push_back(&table);
        // Data supplies typed globals; FROM REFS links IAT data slots to external targets; Function Data follows so
        // imported FunctionSnapshots can use those saved Ghidra IAT addresses.
        const auto extraction_rank = [](const GzfTableDescriptor* table) {
            return table->name == "Data" ? 0U : table->name == "Symbols" ? 2U :
                   table->name == "FROM REFS" ? 3U : table->name == "Function Data" ? 4U : 1U;
        };
        std::ranges::stable_sort(extraction_tables, {}, extraction_rank);
        std::unique_ptr<SourceRecordTransformWorkers<Json>> data_type_workers;
        std::atomic<const GzfTableDescriptor*> active_data_type_table{};
        bool data_type_worker_setup_attempted{};
        std::size_t data_type_worker_count{};
        std::uint64_t data_type_parallel_rows{};
        std::uint64_t data_type_parallel_batch_count{};
        std::uint64_t data_type_parallel_peak_batch_bytes{};
        std::uint64_t data_type_parallel_transform_wall_ms{};
        std::uint64_t data_type_parallel_ordered_materialization_ms{};
        const auto transform_data_type = [&](const GzfDatabaseRecord& row,
                                             SourceRecordIndex& worker_index) -> core::Result<Json> {
            const auto* table = active_data_type_table.load(std::memory_order_acquire);
            if (table == nullptr)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "The GZF datatype worker has no active source table"));
            return build_record_payload(*table, row, *address_decoder, worker_index, instruction_decoder,
                                        builtin_type_widths, instruction_prototypes, &data_type_lookup, nullptr,
                                        &generated_source_grouping_plan.entity_namespace_plan,
                                        &generated_source_grouping_plan.nested_composite_type_category_ids);
        };
        for (const auto* table_pointer : extraction_tables) {
            const auto& table = *table_pointer;
            if (table.indexed_column != -1 || table.name == "Program" || table.name == "Metadata" ||
                table.name == "File Bytes")
                continue;
            const auto table_kind = entity_kind(table.name);
            if ((table_kind == "database_record" || table_kind == "reference_storage") &&
                table.name != "FROM REFS" && !table.name.starts_with("FromBigRefList_"))
                continue;
            // The extraction scan covers database tables in a stable source order; this aggregate record shows which
            // large table is active even when its rows map into several shared entity families.
            GzfScanProgress table_progress{"entity_table", table.name, table.record_count};
            std::uint64_t table_rows_scanned{};

            if (table.name == "Function Data") {
                const auto requested_workers = recommended_function_worker_count(table.record_count);
                std::unique_ptr<SourceRecordTransformWorkers<MigrationEntity>> workers;
                if (requested_workers >= 2U) {
                    std::vector<SourceRecordIndex> readers;
                    readers.reserve(requested_workers);
                    for (std::size_t index{}; index < requested_workers; ++index) {
                        auto reader = source_index.create_reader();
                        if (!reader) {
                            telemetry::log_required(
                                telemetry::Severity::warning, "project",
                                "GZF parallel function import unavailable; using serial source joins",
                                std::array{telemetry::Field{"recode.migration.worker_readers_created",
                                                            static_cast<std::int64_t>(readers.size())},
                                           telemetry::Field{"recode.migration.worker_reader_failure",
                                                            reader.error().message}});
                            readers.clear();
                            break;
                        }
                        readers.push_back(std::move(*reader));
                    }
                    if (readers.size() >= 2U) {
                        const auto transform = [&](const GzfDatabaseRecord& function,
                                                   SourceRecordIndex& worker_index)
                            -> core::Result<MigrationEntity> {
                            try {
                                if (const auto* cached_symbol =
                                        worker_index.cached_function_symbol_fields(function.key)) {
                                    return build_function_entity(function, *cached_symbol, *address_decoder,
                                                                 worker_index, data_type_lookup,
                                                                 function_type_lookup_hits,
                                                                 function_type_lookup_catalog_misses,
                                                                 function_type_lookup_fallbacks,
                                                                 function_field_dom_fallbacks,
                                                                 calling_convention_lookup,
                                                                 function_convention_lookup_hits,
                                                                 function_convention_lookup_catalog_misses,
                                                                  function_convention_lookup_fallbacks,
                                                                  generated_source_grouping_plan.entity_namespace_plan);
                                }
                                const auto symbol = worker_index.find_record("Symbols", function.key);
                                if (!symbol)
                                    return std::unexpected(symbol.error());
                                if (!*symbol)
                                    return std::unexpected(record_error(
                                        "A GZF Function Data row has no matching Symbols record",
                                        table.name, function.key));
                                return build_function_entity(
                                    function, (**symbol).fields_json, *address_decoder, worker_index,
                                    data_type_lookup, function_type_lookup_hits,
                                    function_type_lookup_catalog_misses, function_type_lookup_fallbacks,
                                    function_field_dom_fallbacks,
                                    calling_convention_lookup, function_convention_lookup_hits,
                                    function_convention_lookup_catalog_misses,
                                    function_convention_lookup_fallbacks,
                                    generated_source_grouping_plan.entity_namespace_plan);
                            } catch (const std::exception& error) {
                                return std::unexpected(record_error(
                                    "Unexpected function-row decoding error: " + std::string{error.what()},
                                    table.name, function.key));
                            }
                        };
                        workers = std::make_unique<SourceRecordTransformWorkers<MigrationEntity>>(
                            std::move(readers), transform);
                    }
                }
                if (workers && workers->worker_count() >= 2U) {
                    telemetry::Span function_span{"migration.ghidra.gzf.function_import",
                                                  telemetry::current_operation_id(),
                                                  telemetry::SpanKind::internal, "project"};
                    const auto function_import_started = std::chrono::steady_clock::now();
                    function_span.attribute("recode.migration.function_worker_count",
                                            static_cast<std::int64_t>(workers->worker_count()));
                    function_span.attribute("recode.migration.function_type_lookup_complete",
                                            data_type_lookup.complete);
                    function_span.attribute("recode.migration.function_convention_lookup_complete",
                                            calling_convention_lookup.complete);
                    constexpr std::size_t function_batch_size{4'096U};
                    // Separate the barriered worker wait from ordered persistence so profiling exposes the serial tail.
                    double function_transform_duration_ms{};
                    double function_emit_duration_ms{};
                    std::vector<GzfDatabaseRecord> batch;
                    batch.reserve(function_batch_size);
                    const auto flush_batch = [&]() -> core::Result<void> {
                        const auto transform_started = std::chrono::steady_clock::now();
                        const auto entities = workers->transform_batch(batch);
                        function_transform_duration_ms += std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - transform_started).count();
                        if (!entities)
                            return std::unexpected(entities.error());
                        const auto emission_started = std::chrono::steady_clock::now();
                        for (auto& entity : *entities) {
                            const auto result = emit(std::move(entity), accept, progress);
                            if (!result)
                                return result;
                            table_progress.advance(++table_rows_scanned);
                        }
                        function_emit_duration_ms += std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - emission_started).count();
                        // About twelve bounded records cover 200k functions without adding per-function telemetry.
                        constexpr std::uint64_t function_progress_interval{16'384U};
                        if (table_rows_scanned != 0U && table_rows_scanned % function_progress_interval == 0U) {
                            const auto elapsed_ms = std::chrono::duration<double, std::milli>(
                                std::chrono::steady_clock::now() - function_import_started).count();
                            telemetry::log_required(
                                telemetry::Severity::info, "project", "GZF function import progress",
                                std::array{telemetry::Field{"recode.migration.worker_count",
                                                           static_cast<std::int64_t>(workers->worker_count())},
                                           telemetry::Field{"recode.migration.function_rows_completed",
                                                            static_cast<std::int64_t>(table_rows_scanned)},
                                           telemetry::Field{"recode.migration.function_rows_total",
                                                            static_cast<std::int64_t>(table.record_count)},
                                           telemetry::Field{"recode.migration.function_elapsed_ms", elapsed_ms},
                                           telemetry::Field{"recode.migration.function_transform_duration_ms",
                                                            function_transform_duration_ms},
                                           telemetry::Field{"recode.migration.function_emit_duration_ms",
                                                            function_emit_duration_ms},
                                           telemetry::Field{"recode.migration.function_type_lookup_hits",
                                                            static_cast<std::int64_t>(
                                                                function_type_lookup_hits.load(
                                                                    std::memory_order_relaxed))},
                                           telemetry::Field{"recode.migration.function_type_lookup_catalog_misses",
                                                            static_cast<std::int64_t>(
                                                                function_type_lookup_catalog_misses.load(
                                                                    std::memory_order_relaxed))},
                                           telemetry::Field{"recode.migration.function_type_lookup_fallbacks",
                                                            static_cast<std::int64_t>(
                                                                function_type_lookup_fallbacks.load(
                                                                    std::memory_order_relaxed))},
                                           telemetry::Field{"recode.migration.function_convention_lookup_hits",
                                                            static_cast<std::int64_t>(
                                                                function_convention_lookup_hits.load(
                                                                    std::memory_order_relaxed))},
                                           telemetry::Field{"recode.migration.function_convention_lookup_catalog_misses",
                                                            static_cast<std::int64_t>(
                                                                function_convention_lookup_catalog_misses.load(
                                                                    std::memory_order_relaxed))},
                                           telemetry::Field{"recode.migration.function_convention_lookup_fallbacks",
                                                            static_cast<std::int64_t>(
                                                                function_convention_lookup_fallbacks.load(
                                                                    std::memory_order_relaxed))}});
                        }
                        batch.clear();
                        return {};
                    };
                    const auto scanned = source_index.for_each_record(
                        table.name, [&](const GzfDatabaseRecord& function) -> core::Result<void> {
                            batch.push_back(function);
                            return batch.size() == function_batch_size ? flush_batch() : core::Result<void>{};
                        });
                    if (!scanned) {
                        function_span.fail(scanned.error(), "scan_function_rows");
                        extraction_span.fail(scanned.error(), "scan_function_rows");
                        return std::unexpected(scanned.error());
                    }
                    const auto flushed = flush_batch();
                    if (!flushed) {
                        function_span.fail(flushed.error(), "transform_function_rows");
                        extraction_span.fail(flushed.error(), "transform_function_rows");
                        return std::unexpected(flushed.error());
                    }
                    table_progress.finish(table_rows_scanned);
                    function_span.attribute("recode.migration.function_rows_completed",
                                            static_cast<std::int64_t>(table_rows_scanned));
                    function_span.attribute("recode.migration.function_transform_duration_ms",
                                            function_transform_duration_ms);
                    function_span.attribute("recode.migration.function_emit_duration_ms",
                                            function_emit_duration_ms);
                    function_span.attribute("recode.migration.function_type_lookup_hits",
                                            static_cast<std::int64_t>(function_type_lookup_hits.load(
                                                std::memory_order_relaxed)));
                    function_span.attribute("recode.migration.function_type_lookup_catalog_misses",
                                            static_cast<std::int64_t>(function_type_lookup_catalog_misses.load(
                                                std::memory_order_relaxed)));
                    function_span.attribute("recode.migration.function_type_lookup_fallbacks",
                                            static_cast<std::int64_t>(function_type_lookup_fallbacks.load(
                                                std::memory_order_relaxed)));
                    function_span.attribute("recode.migration.function_field_dom_fallbacks",
                                            static_cast<std::int64_t>(function_field_dom_fallbacks.load(
                                                std::memory_order_relaxed)));
                    function_span.attribute("recode.migration.function_convention_lookup_hits",
                                            static_cast<std::int64_t>(function_convention_lookup_hits.load(
                                                std::memory_order_relaxed)));
                    function_span.attribute("recode.migration.function_convention_lookup_catalog_misses",
                                            static_cast<std::int64_t>(
                                                function_convention_lookup_catalog_misses.load(
                                                    std::memory_order_relaxed)));
                    function_span.attribute("recode.migration.function_convention_lookup_fallbacks",
                                            static_cast<std::int64_t>(function_convention_lookup_fallbacks.load(
                                                std::memory_order_relaxed)));
                    const auto metadata_cache = source_index.function_metadata_cache_stats();
                    function_span.attribute("recode.migration.function_symbol_cache_entries",
                                            static_cast<std::int64_t>(metadata_cache.function_symbol_entries));
                    function_span.attribute("recode.migration.function_symbol_cache_bytes",
                                            static_cast<std::int64_t>(metadata_cache.function_symbol_bytes));
                    function_span.attribute("recode.migration.function_symbol_cache_hits",
                                            static_cast<std::int64_t>(metadata_cache.function_symbol_hits));
                    function_span.attribute("recode.migration.function_symbol_cache_misses",
                                            static_cast<std::int64_t>(metadata_cache.function_symbol_misses));
                    function_span.attribute("recode.migration.function_range_cache_entries",
                                            static_cast<std::int64_t>(metadata_cache.function_range_entries));
                    function_span.attribute("recode.migration.function_range_cache_bytes",
                                            static_cast<std::int64_t>(metadata_cache.function_range_bytes));
                    function_span.attribute("recode.migration.function_range_cache_lookups",
                                            static_cast<std::int64_t>(metadata_cache.function_range_lookups));
                    function_span.attribute("recode.migration.function_range_cache_complete",
                                            static_cast<std::int64_t>(metadata_cache.function_ranges_complete));
                    function_span.attribute("recode.migration.function_parameter_owner_index_entries",
                                            static_cast<std::int64_t>(metadata_cache.function_parameter_owner_entries));
                    function_span.attribute("recode.migration.function_parameter_owner_index_bytes",
                                            static_cast<std::int64_t>(metadata_cache.function_parameter_owner_bytes));
                    function_span.attribute("recode.migration.function_parameter_owner_index_complete",
                                            static_cast<std::int64_t>(
                                                metadata_cache.function_parameter_owner_index_complete));
                    function_span.attribute("recode.migration.function_parameter_empty_owner_skips",
                                            static_cast<std::int64_t>(
                                                metadata_cache.function_parameter_empty_owner_skips));
                    function_span.result("completed");
                    telemetry::log_required(
                        telemetry::Severity::info, "project", "GZF function import completed",
                        std::array{telemetry::Field{"recode.migration.function_worker_count",
                                                   static_cast<std::int64_t>(workers->worker_count())},
                                   telemetry::Field{"recode.migration.function_rows_completed",
                                                   static_cast<std::int64_t>(table_rows_scanned)},
                                   telemetry::Field{"recode.migration.function_type_lookup_complete",
                                                    data_type_lookup.complete},
                                   telemetry::Field{"recode.migration.function_convention_lookup_complete",
                                                    calling_convention_lookup.complete},
                                   telemetry::Field{"recode.migration.function_transform_duration_ms",
                                                   function_transform_duration_ms},
                                   telemetry::Field{"recode.migration.function_emit_duration_ms",
                                                   function_emit_duration_ms},
                                   telemetry::Field{"recode.migration.function_type_lookup_hits",
                                                   static_cast<std::int64_t>(function_type_lookup_hits.load(
                                                       std::memory_order_relaxed))},
                                   telemetry::Field{"recode.migration.function_type_lookup_catalog_misses",
                                                   static_cast<std::int64_t>(
                                                       function_type_lookup_catalog_misses.load(
                                                           std::memory_order_relaxed))},
                                   telemetry::Field{"recode.migration.function_type_lookup_fallbacks",
                                                   static_cast<std::int64_t>(function_type_lookup_fallbacks.load(
                                                       std::memory_order_relaxed))},
                                   telemetry::Field{"recode.migration.function_field_dom_fallbacks",
                                                   static_cast<std::int64_t>(function_field_dom_fallbacks.load(
                                                       std::memory_order_relaxed))},
                                   telemetry::Field{"recode.migration.function_convention_lookup_hits",
                                                   static_cast<std::int64_t>(function_convention_lookup_hits.load(
                                                       std::memory_order_relaxed))},
                                   telemetry::Field{"recode.migration.function_convention_lookup_catalog_misses",
                                                   static_cast<std::int64_t>(
                                                       function_convention_lookup_catalog_misses.load(
                                                           std::memory_order_relaxed))},
                                   telemetry::Field{"recode.migration.function_convention_lookup_fallbacks",
                                                   static_cast<std::int64_t>(function_convention_lookup_fallbacks.load(
                                                       std::memory_order_relaxed))},
                                   telemetry::Field{"recode.migration.function_symbol_cache_entries",
                                                   static_cast<std::int64_t>(metadata_cache.function_symbol_entries)},
                                   telemetry::Field{"recode.migration.function_symbol_cache_bytes",
                                                   static_cast<std::int64_t>(metadata_cache.function_symbol_bytes)},
                                   telemetry::Field{"recode.migration.function_symbol_cache_hits",
                                                   static_cast<std::int64_t>(metadata_cache.function_symbol_hits)},
                                   telemetry::Field{"recode.migration.function_symbol_cache_misses",
                                                   static_cast<std::int64_t>(metadata_cache.function_symbol_misses)},
                                   telemetry::Field{"recode.migration.function_range_cache_entries",
                                                   static_cast<std::int64_t>(metadata_cache.function_range_entries)},
                                   telemetry::Field{"recode.migration.function_range_cache_bytes",
                                                   static_cast<std::int64_t>(metadata_cache.function_range_bytes)},
                                   telemetry::Field{"recode.migration.function_range_cache_lookups",
                                                   static_cast<std::int64_t>(metadata_cache.function_range_lookups)},
                                   telemetry::Field{"recode.migration.function_range_cache_complete",
                                                    static_cast<std::int64_t>(metadata_cache.function_ranges_complete)},
                                    telemetry::Field{"recode.migration.function_parameter_owner_index_entries",
                                                    static_cast<std::int64_t>(
                                                        metadata_cache.function_parameter_owner_entries)},
                                    telemetry::Field{"recode.migration.function_parameter_owner_index_bytes",
                                                    static_cast<std::int64_t>(
                                                        metadata_cache.function_parameter_owner_bytes)},
                                    telemetry::Field{"recode.migration.function_parameter_owner_index_complete",
                                                    static_cast<std::int64_t>(
                                                        metadata_cache.function_parameter_owner_index_complete)},
                                    telemetry::Field{"recode.migration.function_parameter_empty_owner_skips",
                                                    static_cast<std::int64_t>(
                                                        metadata_cache.function_parameter_empty_owner_skips)}});
                    continue;
                }
                const auto functions = source_index.for_each_record(
                    table.name, [&](const GzfDatabaseRecord& function) -> core::Result<void> {
                    try {
                        if (const auto* cached_symbol = source_index.cached_function_symbol_fields(function.key)) {
                            const auto entity = build_function_entity(
                                function, *cached_symbol, *address_decoder, source_index, data_type_lookup,
                                function_type_lookup_hits, function_type_lookup_catalog_misses,
                                function_type_lookup_fallbacks,
                                function_field_dom_fallbacks,
                                calling_convention_lookup,
                                function_convention_lookup_hits, function_convention_lookup_catalog_misses,
                                function_convention_lookup_fallbacks,
                                generated_source_grouping_plan.entity_namespace_plan);
                            if (!entity)
                                return std::unexpected(entity.error());
                            const auto result = emit(std::move(*entity), accept, progress);
                            if (!result)
                                return result;
                            table_progress.advance(++table_rows_scanned);
                            return {};
                        }
                        const auto symbol = source_index.find_record("Symbols", function.key);
                        if (!symbol)
                            return std::unexpected(symbol.error());
                        if (!*symbol)
                            return std::unexpected(record_error(
                                "A GZF Function Data row has no matching Symbols record", table.name, function.key));
                        const auto entity = build_function_entity(
                            function, (**symbol).fields_json, *address_decoder, source_index, data_type_lookup,
                            function_type_lookup_hits, function_type_lookup_catalog_misses,
                            function_type_lookup_fallbacks,
                            function_field_dom_fallbacks,
                            calling_convention_lookup,
                            function_convention_lookup_hits, function_convention_lookup_catalog_misses,
                            function_convention_lookup_fallbacks,
                            generated_source_grouping_plan.entity_namespace_plan);
                        if (!entity)
                            return std::unexpected(entity.error());
                        const auto result = emit(std::move(*entity), accept, progress);
                        if (!result)
                            return result;
                        table_progress.advance(++table_rows_scanned);
                        return {};
                    } catch (const std::exception& error) {
                        // A malformed function row must identify its owning table and key before the archive boundary
                        // converts an unexpected JSON accessor exception into a user-facing migration failure.
                        return std::unexpected(record_error(
                            "Unexpected function-row decoding error: " + std::string{error.what()},
                            table.name, function.key));
                    }
                });
                if (!functions)
                    return std::unexpected(functions.error());
                table_progress.finish(table_rows_scanned);
                continue;
            }

            if (table.name == "Instructions" && parallel_instruction_decode) {
                telemetry::Span instruction_span{
                    "migration.ghidra.gzf.instruction_decode", telemetry::current_operation_id(),
                    telemetry::SpanKind::internal, "project"};
                const auto instruction_started = std::chrono::steady_clock::now();
                constexpr std::size_t instruction_batch_size{
                    core::contracts::maximum_migration_instruction_batch_rows};
                constexpr std::size_t instruction_field_decode_workers{8U};
                double instruction_byte_sampling_duration_ms{};
                double instruction_transform_duration_ms{};
                double instruction_emit_duration_ms{};
                double instruction_source_field_decode_duration_ms{};
                std::size_t instruction_source_peak_batch_bytes{};
                std::uint64_t instruction_batch_count{};
                const auto transform = [&](const GzfDatabaseRecord& instruction,
                                           const GzfInstructionDecoder& decoder,
                                           const GzfInstructionInput& input)
                    -> core::Result<core::Instruction> {
                    return build_instruction_snapshot(
                        instruction, input, decoder, instruction_prototypes, source_index);
                };
                InstructionDecodeWorkers workers{instruction_language_id, instruction_workers, transform};
                instruction_span.attribute("recode.migration.instruction_worker_count",
                                           static_cast<std::int64_t>(workers.worker_count()));
                if (workers.worker_count() >= 2U) {
                    std::vector<GzfDatabaseRecord> batch;
                    batch.reserve(instruction_batch_size);
                    std::vector<GzfInstructionInput> instruction_inputs;
                    instruction_inputs.reserve(instruction_batch_size);
                    const auto flush_batch = [&]() -> core::Result<void> {
                        if (batch.empty())
                            return {};
                        instruction_inputs.clear();
                        const auto byte_sampling_started = std::chrono::steady_clock::now();
                        for (const auto& row : batch) {
                            const auto encoded_address = parse_signed_key(row.key);
                            if (!encoded_address)
                                return std::unexpected(record_error(
                                    "A saved Ghidra instruction has a nonnumeric address key", table.name, row.key));
                            GzfInstructionInput input;
                            input.address = address_decoder->decode_address(
                                static_cast<std::uint64_t>(*encoded_address));
                            if (input.address.space == "ram") {
                                auto sample = source_index.instruction_bytes_at(input.address.offset);
                                if (!sample)
                                    return std::unexpected(sample.error());
                                input.memory_bytes = std::move(*sample);
                            }
                            instruction_inputs.push_back(std::move(input));
                        }
                        instruction_byte_sampling_duration_ms += std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - byte_sampling_started).count();
                        const auto transform_started = std::chrono::steady_clock::now();
                        auto instructions = workers.transform_batch(batch, instruction_inputs);
                        instruction_transform_duration_ms += std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - transform_started).count();
                        if (!instructions)
                            return std::unexpected(instructions.error());
                        const auto rows_in_batch = static_cast<std::uint64_t>(batch.size());
                        MigrationEntity entity;
                        entity.kind = "instruction";
                        entity.instruction_batch = std::move(*instructions);
                        const auto emit_started = std::chrono::steady_clock::now();
                        const auto emitted = emit(std::move(entity), accept, progress);
                        instruction_emit_duration_ms += std::chrono::duration<double, std::milli>(
                            std::chrono::steady_clock::now() - emit_started).count();
                        if (!emitted)
                            return std::unexpected(emitted.error());
                        ++instruction_batch_count;
                        table_rows_scanned += rows_in_batch;
                        table_progress.advance(table_rows_scanned);
                        batch.clear();
                        return {};
                    };
                    const auto scanned = GzfDatabaseReader::for_each_table_record_parallel(
                        database_path, table, instruction_field_decode_workers,
                        [&](GzfDatabaseRecord row) -> core::Result<void> {
                            batch.push_back(std::move(row));
                            return batch.size() == instruction_batch_size ? flush_batch() : core::Result<void>{};
                        });
                    if (!scanned) {
                        instruction_span.fail(scanned.error(), "scan_instruction_rows");
                        extraction_span.fail(scanned.error(), "scan_instruction_rows");
                        return std::unexpected(scanned.error());
                    }
                    instruction_source_field_decode_duration_ms = scanned->decode_duration_ms;
                    instruction_source_peak_batch_bytes = scanned->peak_batch_accounted_bytes;
                    const auto flushed = flush_batch();
                    if (!flushed) {
                        instruction_span.fail(flushed.error(), "transform_instruction_rows");
                        extraction_span.fail(flushed.error(), "transform_instruction_rows");
                        return std::unexpected(flushed.error());
                    }
                    table_progress.finish(table_rows_scanned);
                    instruction_span.attribute("recode.migration.instruction_rows_completed",
                                               static_cast<std::int64_t>(table_rows_scanned));
                    instruction_span.attribute("recode.migration.instruction_batch_count",
                                               static_cast<std::int64_t>(instruction_batch_count));
                    instruction_span.attribute("recode.migration.instruction_source_decode_worker_count",
                                               static_cast<std::int64_t>(scanned->worker_count));
                    instruction_span.attribute("recode.migration.instruction_source_field_decode_duration_ms",
                                               instruction_source_field_decode_duration_ms);
                    instruction_span.attribute("recode.migration.instruction_source_peak_batch_bytes",
                                               static_cast<std::int64_t>(instruction_source_peak_batch_bytes));
                    instruction_span.attribute("recode.migration.instruction_byte_sampling_duration_ms",
                                               instruction_byte_sampling_duration_ms);
                    instruction_span.attribute("recode.migration.instruction_transform_duration_ms",
                                               instruction_transform_duration_ms);
                    instruction_span.attribute("recode.migration.instruction_emit_duration_ms",
                                               instruction_emit_duration_ms);
                    instruction_span.attribute("recode.migration.instruction_total_elapsed_ms",
                                               std::chrono::duration<double, std::milli>(
                                                   std::chrono::steady_clock::now() - instruction_started).count());
                    instruction_span.result("completed");
                    telemetry::log_required(
                        telemetry::Severity::info, "project", "GZF instruction decoding completed",
                        std::array{telemetry::Field{"recode.migration.instruction_worker_count",
                                                   static_cast<std::int64_t>(workers.worker_count())},
                                   telemetry::Field{"recode.migration.instruction_rows_completed",
                                                   static_cast<std::int64_t>(table_rows_scanned)},
                                   telemetry::Field{"recode.migration.instruction_batch_count",
                                                   static_cast<std::int64_t>(instruction_batch_count)},
                                   telemetry::Field{"recode.migration.instruction_source_decode_worker_count",
                                                   static_cast<std::int64_t>(scanned->worker_count)},
                                   telemetry::Field{
                                       "recode.migration.instruction_source_field_decode_duration_ms",
                                       instruction_source_field_decode_duration_ms},
                                   telemetry::Field{"recode.migration.instruction_source_peak_batch_bytes",
                                                   static_cast<std::int64_t>(instruction_source_peak_batch_bytes)},
                                   telemetry::Field{"recode.migration.instruction_byte_sampling_duration_ms",
                                                   instruction_byte_sampling_duration_ms},
                                   telemetry::Field{"recode.migration.instruction_transform_duration_ms",
                                                   instruction_transform_duration_ms},
                                   telemetry::Field{"recode.migration.instruction_emit_duration_ms",
                                                   instruction_emit_duration_ms},
                                   telemetry::Field{"recode.migration.instruction_total_elapsed_ms",
                                                   std::chrono::duration<double, std::milli>(
                                                       std::chrono::steady_clock::now() - instruction_started)
                                                       .count()}});
                    continue;
                }
                // Thread scarcity falls back to the existing shared runtime so valid rows still receive full decoding.
                instruction_span.result("serial_fallback");
                instruction_decoder = create_instruction_decoder(instruction_language_id);
            }

            if (table.name == "FROM REFS") {
                // Packed reference lists expand into millions of rows. Keep the archive reader and snapshot sink on
                // this owner thread, but move bounded typed batches through the queue to avoid per-row JSON encoding,
                // source-ID allocation, and producer/consumer synchronization.
                telemetry::Span reference_span{
                    "migration.ghidra.gzf.reference_import", telemetry::current_operation_id(),
                    telemetry::SpanKind::internal, "project"};
                const auto reference_started = std::chrono::steady_clock::now();
                if (const auto begun = source_index.begin_external_iat_mapping_writes(); !begun) {
                    reference_span.fail(begun.error(), "begin_external_iat_mapping_index");
                    extraction_span.fail(begun.error(), "begin_external_iat_mapping_index");
                    return std::unexpected(begun.error());
                }
                const auto requested_workers = recommended_reference_worker_count(saved_reference_count);
                const auto requested_record_decode_workers = recommended_reference_worker_count(saved_reference_count);
                const auto* address_decoder_ptr = &*address_decoder;
                std::unique_ptr<ReferenceTransformWorkers> workers;
                if (requested_workers >= 2U) {
                    workers = std::make_unique<ReferenceTransformWorkers>(
                        requested_workers, [address_decoder_ptr](const GzfReferenceFact& fact) {
                            return build_reference(
                                address_decoder_ptr->decode(fact.source_key), fact.target_key, fact.flags, fact.type_id,
                                fact.operand_index, fact.ordinal, fact.symbol_id, fact.offset_or_shift,
                                *address_decoder_ptr);
                        });
                }
                const auto worker_count = workers ? workers->worker_count() : 0U;
                const bool parallel = worker_count >= 2U;
                reference_span.attribute("recode.migration.reference_worker_count",
                                         static_cast<std::int64_t>(parallel ? worker_count : 1U));
                reference_span.attribute("recode.migration.reference_record_decode_workers_requested",
                                         static_cast<std::int64_t>(requested_record_decode_workers));
                reference_span.attribute("recode.migration.reference_rows_total",
                                         static_cast<std::int64_t>(table.record_count));
                reference_span.attribute("recode.migration.reference_entities_total",
                                         static_cast<std::int64_t>(std::min<std::uint64_t>(
                                             saved_reference_count,
                                             static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));

                constexpr std::size_t reference_batch_capacity{
                    core::contracts::maximum_migration_reference_batch_rows};
                std::vector<GzfReferenceFact> reference_batch;
                reference_batch.reserve(reference_batch_capacity);
                double transform_duration_ms{};
                double emit_duration_ms{};
                std::uint64_t reference_entities_completed{};
                std::uint64_t reference_batch_sequence{};
                std::size_t peak_batch_accounted_bytes{};
                const auto flush_reference_batch = [&]() -> core::Result<void> {
                    if (reference_batch.empty())
                        return {};
                    const auto transform_started = std::chrono::steady_clock::now();
                    core::Result<std::vector<core::Reference>> transformed = [&]() {
                        if (workers)
                            return workers->transform_batch(reference_batch);
                        std::vector<core::Reference> references;
                        references.reserve(reference_batch.size());
                        for (const auto& fact : reference_batch) {
                            auto reference = build_reference(
                                address_decoder->decode(fact.source_key), fact.target_key, fact.flags, fact.type_id,
                                fact.operand_index, fact.ordinal, fact.symbol_id, fact.offset_or_shift,
                                *address_decoder);
                            if (!reference)
                                return core::Result<std::vector<core::Reference>>{
                                    std::unexpected(reference.error())};
                            references.push_back(std::move(*reference));
                        }
                        return core::Result<std::vector<core::Reference>>{std::move(references)};
                    }();
                    transform_duration_ms += std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - transform_started).count();
                    if (!transformed)
                        return std::unexpected(transformed.error());
                    // Use the already-decoded reference result to identify external targets, avoiding a second
                    // address-map decode for every fact. Only external references proceed to the indexed IAT test.
                    for (std::size_t index{}; index < reference_batch.size(); ++index) {
                        const auto& fact = reference_batch[index];
                        // Ghidra stores an IAT slot to an imported function as an external RefType.DATA (100).
                        // The saved reference is authoritative even when an archive omits the `__imp_*` label.
                        if (!(*transformed)[index].external || fact.type_id != ghidra_data_reference_type_id)
                            continue;
                        const auto inserted = source_index.insert_external_iat_mapping(
                            std::to_string(fact.target_key), std::to_string(fact.source_key));
                        if (!inserted)
                            return inserted;
                    }
                    MigrationEntity entity{
                        "reference", "ghidra-reference-batch:" + std::to_string(reference_batch_sequence++), {},
                        std::move(*transformed)};
                    const auto transient_result_bytes = reference_batch.size() *
                        (sizeof(std::optional<core::Result<core::Reference>>) + sizeof(core::Reference));
                    const auto batch_accounted_bytes = reference_batch.capacity() * sizeof(GzfReferenceFact) +
                                                       entity.accounted_bytes() + transient_result_bytes;
                    peak_batch_accounted_bytes = std::max(peak_batch_accounted_bytes, batch_accounted_bytes);
                    const auto emit_started = std::chrono::steady_clock::now();
                    const auto emitted = emit(std::move(entity), accept, progress);
                    if (!emitted)
                        return std::unexpected(emitted.error());
                    reference_entities_completed += static_cast<std::uint64_t>(reference_batch.size());
                    emit_duration_ms += std::chrono::duration<double, std::milli>(
                        std::chrono::steady_clock::now() - emit_started).count();
                    reference_batch.clear();
                    return {};
                };

                const auto scanned = GzfDatabaseReader::for_each_table_record_parallel(
                    database_path, table, requested_record_decode_workers,
                    [&](GzfDatabaseRecord row) -> core::Result<void> {
                        try {
                            // FROM REFS is an index representation, not a project entity. Emit its normalized
                            // reference facts below, without adding a duplicate raw row to history/projection.
                            const auto source_key = parse_signed_key(row.key);
                            if (!source_key)
                                return std::unexpected(record_error(
                                    "A GZF source-reference list has a nonnumeric address key", table.name, row.key));
                            const auto append_fact = [&](GzfReferenceFact fact) -> core::Result<void> {
                                reference_batch.push_back(std::move(fact));
                                return reference_batch.size() >= reference_batch_capacity
                                           ? flush_reference_batch()
                                           : core::Result<void>{};
                            };
                            const auto references = for_each_inline_reference_fact(
                                row, static_cast<std::uint64_t>(*source_key), append_fact);
                            if (!references)
                                return std::unexpected(references.error());
                            table_progress.advance(++table_rows_scanned);
                            return {};
                        } catch (const std::exception& error) {
                            return std::unexpected(record_error(
                                "Unexpected GZF reference-row decoding error: " + std::string{error.what()},
                                table.name, row.key));
                        }
                    });
                if (!scanned) {
                    reference_span.fail(scanned.error(), "scan_source_references");
                    extraction_span.fail(scanned.error(), "scan_source_references");
                    return std::unexpected(scanned.error());
                }
                const auto flushed = flush_reference_batch();
                if (!flushed) {
                    reference_span.fail(flushed.error(), "transform_source_references");
                    extraction_span.fail(flushed.error(), "transform_source_references");
                    return std::unexpected(flushed.error());
                }
                if (const auto committed = source_index.finish_external_iat_mapping_writes(); !committed) {
                    reference_span.fail(committed.error(), "commit_external_iat_mapping_index");
                    extraction_span.fail(committed.error(), "commit_external_iat_mapping_index");
                    return std::unexpected(committed.error());
                }
                table_progress.finish(table_rows_scanned);
                reference_span.attribute("recode.migration.reference_rows_completed",
                                         static_cast<std::int64_t>(table_rows_scanned));
                reference_span.attribute("recode.migration.reference_entities_completed",
                                         static_cast<std::int64_t>(reference_entities_completed));
                reference_span.attribute("recode.migration.reference_transform_duration_ms", transform_duration_ms);
                reference_span.attribute("recode.migration.reference_emit_duration_ms", emit_duration_ms);
                reference_span.attribute("recode.migration.reference_peak_batch_accounted_bytes",
                                         static_cast<std::int64_t>(peak_batch_accounted_bytes));
                reference_span.attribute("recode.migration.reference_record_decode_worker_count",
                                         static_cast<std::int64_t>(scanned->worker_count));
                reference_span.attribute("recode.migration.reference_record_decode_duration_ms",
                                         scanned->decode_duration_ms);
                reference_span.attribute("recode.migration.reference_record_decode_peak_batch_accounted_bytes",
                                         static_cast<std::int64_t>(scanned->peak_batch_accounted_bytes));
                reference_span.result(parallel ? "completed" : "serial_fallback");
                telemetry::log_required(
                    telemetry::Severity::info, "project", "GZF reference import completed",
                    std::array{telemetry::Field{"recode.migration.reference_worker_count",
                                                static_cast<std::int64_t>(parallel ? worker_count : 1U)},
                               telemetry::Field{"recode.migration.reference_rows_completed",
                                                static_cast<std::int64_t>(table_rows_scanned)},
                               telemetry::Field{"recode.migration.reference_entities_completed",
                                                static_cast<std::int64_t>(reference_entities_completed)},
                               telemetry::Field{"recode.migration.reference_transform_duration_ms",
                                                transform_duration_ms},
                               telemetry::Field{"recode.migration.reference_emit_duration_ms", emit_duration_ms},
                               telemetry::Field{"recode.migration.reference_peak_batch_accounted_bytes",
                                                static_cast<std::int64_t>(peak_batch_accounted_bytes)},
                               telemetry::Field{"recode.migration.reference_record_decode_worker_count",
                                                static_cast<std::int64_t>(scanned->worker_count)},
                               telemetry::Field{"recode.migration.reference_record_decode_duration_ms",
                                                scanned->decode_duration_ms},
                               telemetry::Field{"recode.migration.reference_record_decode_peak_batch_accounted_bytes",
                                                static_cast<std::int64_t>(scanned->peak_batch_accounted_bytes)},
                               telemetry::Field{"recode.migration.reference_elapsed_ms",
                                                std::chrono::duration<double, std::milli>(
                                                    std::chrono::steady_clock::now() - reference_started).count()}});
                continue;
            }

            const auto row_kind = entity_kind(table.name);
            if (row_kind == "database_record" || row_kind == "reference_storage") {
                // These are Ghidra's persistence/index rows, not canonical project entities. FROM REFS was
                // normalized above; TO REFS, reverse BigRefList indexes, and unknown records have no independent
                // projection representation. Only FromBigRefList_* carries additional logical references.
                if (!table.name.starts_with("FromBigRefList_"))
                    continue;

                telemetry::Span reference_side_table_span{"migration.ghidra.gzf.reference_side_table_import",
                                                          telemetry::current_operation_id(),
                                                          telemetry::SpanKind::internal, "project"};
                reference_side_table_span.attribute("recode.migration.source_table", table.name);
                const auto requested_decode_workers = recommended_raw_record_worker_count(table.record_count);
                std::uint64_t rows_completed{};
                const auto scanned = GzfDatabaseReader::for_each_table_record_parallel(
                    database_path, table, requested_decode_workers,
                    [&](GzfDatabaseRecord row) -> core::Result<void> {
                        const auto suffix = std::string_view{table.name}.substr(
                            std::string_view{"FromBigRefList_"}.size());
                        std::uint64_t source_key{};
                        const auto [end, error] = std::from_chars(
                            suffix.data(), suffix.data() + suffix.size(), source_key, 16);
                        if (error != std::errc{} || end != suffix.data() + suffix.size())
                            return std::unexpected(record_error(
                                "A GZF large source-reference table has an invalid address suffix",
                                table.name, row.key));
                        const auto emitted = emit_big_reference(
                            row, address_decoder->decode(source_key), row.key,
                            *address_decoder, accept, progress);
                        if (!emitted)
                            return std::unexpected(emitted.error());
                        table_progress.advance(++rows_completed);
                        return {};
                    });
                if (!scanned) {
                    reference_side_table_span.fail(scanned.error(), "scan_source_rows");
                    extraction_span.fail(scanned.error(), "scan_source_rows");
                    return std::unexpected(scanned.error());
                }
                table_progress.finish(rows_completed);
                reference_side_table_span.attribute("recode.migration.reference_side_rows_completed",
                                                     static_cast<std::int64_t>(rows_completed));
                reference_side_table_span.attribute("recode.migration.reference_side_decode_worker_count",
                                                     static_cast<std::int64_t>(scanned->worker_count));
                reference_side_table_span.attribute("recode.migration.reference_side_decode_duration_ms",
                                                     scanned->decode_duration_ms);
                reference_side_table_span.result("completed");
                telemetry::log_required(
                    telemetry::Severity::info, "project", "GZF reference side-table import completed",
                    std::array{telemetry::Field{"recode.migration.source_table", table.name},
                               telemetry::Field{"recode.migration.reference_side_rows_completed",
                                                static_cast<std::int64_t>(rows_completed)},
                               telemetry::Field{"recode.migration.reference_side_decode_worker_count",
                                                static_cast<std::int64_t>(scanned->worker_count)},
                               telemetry::Field{"recode.migration.reference_side_decode_duration_ms",
                                                scanned->decode_duration_ms},
                               telemetry::Field{"recode.migration.reference_entities_completed",
                                                static_cast<std::int64_t>(rows_completed)}});
                continue;
            }

            const auto process_row = [&](const GzfDatabaseRecord& row,
                                         Json* normalized_payload) -> core::Result<void> {
                try {
                    const auto kind = entity_kind(table.name);
                    auto payload = normalized_payload != nullptr
                                       ? core::Result<Json>{std::move(*normalized_payload)}
                                       : build_record_payload(
                                             table, row, *address_decoder, source_index, instruction_decoder,
                                             builtin_type_widths, instruction_prototypes, &data_type_lookup, nullptr,
                                             &generated_source_grouping_plan.entity_namespace_plan,
                                             &generated_source_grouping_plan.nested_composite_type_category_ids);
                    if (!payload)
                        return std::unexpected(payload.error());
                    auto record_payload = std::move(*payload);
                    std::vector<Json> dynamic_helper_types_to_emit;
                    if (kind == "symbol") {
                        const auto symbol_type = unsigned_value(field_value(row.fields_json, "Symbol Type"));
                        if (symbol_type && *symbol_type != 6U && *symbol_type != 7U) {
                            const auto name = record_payload.value("name", std::string{});
                            const auto namespace_name = record_payload.value("namespace", std::string{});
                            // Only SymbolType.NAMESPACE is a namespace entity; class and library symbols have their
                            // own source meaning even though Ghidra also permits them to own child symbols.
                            const bool namespace_entity = *symbol_type == ghidra_namespace_symbol_type;
                            // Ghidra's default FUN_/DAT_ labels are placeholders, not useful prefix evidence.
                            // Their containing namespace still contributes through the path-only candidate set.
                            const bool infer_name = namespace_entity ||
                                                    (record_payload.value("source", std::string{}) != "DEFAULT" &&
                                                     !name.empty());
                            const auto inferred = generated_source_grouping_plan.entity_namespace_plan.apply(
                                infer_name ? std::string_view{name} : std::string_view{}, namespace_name,
                                namespace_entity);
                            if (infer_name)
                                record_payload["name"] = inferred.name;
                            record_payload["namespace"] = inferred.namespace_name;
                        }
                    }
                    const auto add_function_type_use = [&](std::string owner_id, const Json& reference,
                                                           std::vector<core::GeneratedTypeFunctionOwner>& destination) {
                        if (!function_signature_owner_tracking_complete || !reference.is_string())
                            return;
                        constexpr std::string_view type_prefix{"ghidra.type."};
                        const auto reference_id = reference.get_ref<const std::string&>();
                        if (!reference_id.starts_with(type_prefix))
                            return;
                        std::uint64_t source_type_id{};
                        const auto numeric = std::string_view{reference_id}.substr(type_prefix.size());
                        const auto [type_end, type_error] =
                            std::from_chars(numeric.data(), numeric.data() + numeric.size(), source_type_id);
                        if (type_error != std::errc{} || type_end != numeric.data() + numeric.size())
                            return;
                        const auto function_type_id = GzfSourceFileGrouping::resolve_function_signature_type(
                            source_type_id, generated_source_grouping_plan.function_signature_type_ids,
                            generated_source_grouping_plan.function_signature_wrapper_targets);
                        if (!function_type_id)
                            return;
                        if (function_signature_owner_relation_count >= maximum_function_signature_owner_relations) {
                            // Disable localization entirely when its bounded relationship catalog is incomplete; a
                            // truncated graph must never make a shared signature look private.
                            function_signature_owner_tracking_complete = false;
                            external_function_signature_owners.clear();
                            for (auto& source_file : imported_generated_source_files)
                                source_file.function_signature_owners.clear();
                            return;
                        }
                        destination.push_back(
                            {std::move(owner_id), "ghidra.type." + std::to_string(*function_type_id)});
                        ++function_signature_owner_relation_count;
                    };
                    if (kind == "data_type") {
                        // Share one generated header across a source category instead of creating one file per type.
                        // Canonical scalar aliases still consume their planned source group, but remain owned by the
                        // ReCode built-ins header and are omitted from imported-file membership.
                        const auto model = record_payload.find("model");
                        if (model == record_payload.end() || !model->is_object() ||
                            !model->contains("id") || !model->at("id").is_string())
                            return std::unexpected(record_error(
                                "A normalized GZF datatype has no stable model identity", table.name, row.key));
                        auto& model_value = *model;
                        if (auto helpers = model_value.find("_migration_dynamic_helper_types");
                            helpers != model_value.end()) {
                            if (helpers->is_array())
                                for (auto& helper : *helpers)
                                    if (helper.is_object() && helper.contains("id") && helper["id"].is_string() &&
                                        emitted_dynamic_helper_type_ids.emplace(
                                            helper["id"].get<std::string>()).second)
                                        dynamic_helper_types_to_emit.push_back(std::move(helper));
                            model_value.erase("_migration_dynamic_helper_types");
                        }
                        const auto type_id = model_value["id"].get<std::string>();
                        const auto namespace_name = model_value.value("namespace_name", std::string{});
                        const auto root_key = GzfSourceFileGrouping::root_key(namespace_name, table.name);
                        const auto shard_count = generated_source_grouping_plan.shard_count_by_root.find(root_key);
                        const auto planned_shard_count =
                            shard_count == generated_source_grouping_plan.shard_count_by_root.end() ? 1U
                                                                                            : shard_count->second;
                        std::span<std::uint16_t> shard_type_counts;
                        if (planned_shard_count > 1U) {
                            auto [occupancy, inserted] = type_shard_occupancy.try_emplace(
                                root_key, planned_shard_count, std::uint16_t{});
                            (void)inserted;
                            shard_type_counts = std::span<std::uint16_t>{occupancy->second};
                        }
                        const auto generated_source_group = GzfSourceFileGrouping::assign(
                            namespace_name, table.name, row.key, planned_shard_count, shard_type_counts);
                        auto group = imported_source_file_group_index.find(generated_source_group.key);
                        if (group == imported_source_file_group_index.end()) {
                            const auto index = imported_generated_source_files.size();
                            imported_generated_source_files.push_back(make_generated_source_file(generated_source_group));
                            group = imported_source_file_group_index.emplace(generated_source_group.key, index).first;
                        }
                        if (!type_id.starts_with("type.")) {
                            auto& generated_file = imported_generated_source_files[group->second];
                            generated_file.members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                                              core::GeneratedSourceEntityRole::declaration});
                            const auto model_kind = model_value.value("kind", std::string{});
                            if (model_kind == "structure" && model_value.contains("fields") &&
                                model_value["fields"].is_array()) {
                                for (const auto& field : model_value["fields"])
                                    if (field.is_object() && field.contains("type_id"))
                                        add_function_type_use(type_id, field["type_id"],
                                                              generated_file.function_signature_owners);
                            } else if (model_kind == "function_definition" &&
                                       model_value.contains("function_signature") &&
                                       model_value["function_signature"].is_object()) {
                                const auto& signature = model_value["function_signature"];
                                if (signature.contains("return_type"))
                                    add_function_type_use(type_id, signature["return_type"],
                                                          generated_file.function_signature_owners);
                                if (signature.contains("parameters") && signature["parameters"].is_array())
                                    for (const auto& parameter : signature["parameters"])
                                        if (parameter.is_object() && parameter.contains("type_id"))
                                            add_function_type_use(type_id, parameter["type_id"],
                                                                  generated_file.function_signature_owners);
                            }
                        }
                        for (const auto& helper_model : dynamic_helper_types_to_emit) {
                            const auto helper_id = helper_model["id"].get<std::string>();
                            const auto helper_namespace = helper_model.value("namespace_name", std::string{});
                            constexpr std::string_view helper_table{"Composite Data Types"};
                            const auto helper_root_key = GzfSourceFileGrouping::root_key(helper_namespace, helper_table);
                            const auto helper_shard_count = generated_source_grouping_plan.shard_count_by_root.find(
                                helper_root_key);
                            const auto planned_helper_shard_count =
                                helper_shard_count == generated_source_grouping_plan.shard_count_by_root.end()
                                    ? 1U
                                    : helper_shard_count->second;
                            std::span<std::uint16_t> helper_shard_type_counts;
                            if (planned_helper_shard_count > 1U) {
                                auto [occupancy, inserted] = type_shard_occupancy.try_emplace(
                                    helper_root_key, planned_helper_shard_count, std::uint16_t{});
                                (void)inserted;
                                helper_shard_type_counts = std::span<std::uint16_t>{occupancy->second};
                            }
                            const auto helper_group = GzfSourceFileGrouping::assign(
                                helper_namespace, helper_table, helper_id, planned_helper_shard_count,
                                helper_shard_type_counts);
                            auto helper_file = imported_source_file_group_index.find(helper_group.key);
                            if (helper_file == imported_source_file_group_index.end()) {
                                const auto index = imported_generated_source_files.size();
                                imported_generated_source_files.push_back(make_generated_source_file(helper_group));
                                helper_file = imported_source_file_group_index.emplace(helper_group.key, index).first;
                            }
                            imported_generated_source_files[helper_file->second].members.push_back(
                                {core::GeneratedSourceEntityKind::data_type, helper_id,
                                 core::GeneratedSourceEntityRole::declaration});
                        }
                    }
                    if (table.name == "Data" && record_payload.contains("data_type_id") &&
                        record_payload.at("data_type_id").is_string()) {
                        const auto named_symbol_address = source_index.has_named_data_symbol(row.key);
                        if (!named_symbol_address)
                            return std::unexpected(named_symbol_address.error());
                        if (*named_symbol_address) {
                            const auto associated = source_index.insert_symbol_data_type(
                                row.key, record_payload.at("data_type_id").get<std::string>());
                            if (!associated)
                                return std::unexpected(associated.error());
                        }
                    }
                    const auto is_string = table.name == "Data"
                                               ? is_string_data(row, string_types)
                                               : core::Result<bool>{false};
                    if (!is_string)
                        return std::unexpected(is_string.error());
                    if (table.name == "Data")
                        record_payload["is_string_data"] = *is_string;
                    if (kind == "symbol" && function_signature_owner_tracking_complete &&
                        record_payload.contains("data_type_id"))
                        add_function_type_use("source.symbol." + row.key, record_payload["data_type_id"],
                                              external_function_signature_owners);
                    const auto result = emit(MigrationEntity{kind, source_id(table.name, row.key),
                                                             record_payload.dump()}, accept, progress);
                    if (!result)
                        return std::unexpected(result.error());
                    if (!dynamic_helper_types_to_emit.empty()) {
                        progress.extend_total("data_type", dynamic_helper_types_to_emit.size());
                        for (const auto& helper_model : dynamic_helper_types_to_emit) {
                            const auto helper_id = helper_model["id"].get<std::string>();
                            const auto helper_result = emit(
                                MigrationEntity{"data_type", "ghidra-dynamic-type:" + helper_id,
                                                Json{{"schema_version", 1U}, {"model", helper_model}}.dump()},
                                accept, progress);
                            if (!helper_result)
                                return std::unexpected(helper_result.error());
                        }
                    }

                    if (*is_string) {
                        auto string_payload = record_payload;
                        string_payload["source_table"] = "Data";
                        const auto literal = read_string_literal(
                            row, *address_decoder, source_index, string_types,
                            program_payload.value("language_id", std::string{}).find(":BE:") == std::string::npos);
                        if (!literal)
                            return std::unexpected(literal.error());
                        if (literal->has_value()) {
                            string_payload["string_value"] = literal->value().first;
                            string_payload["string_length"] = literal->value().second;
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
                    table_progress.advance(++table_rows_scanned);
                    return {};
                } catch (const std::exception& error) {
                    // Preserve table/key provenance for legacy rows whose typed field is not a scalar of its declared
                    // schema type; the bounded diagnostic prevents a silent generic RPC failure.
                    return std::unexpected(record_error(
                        "Unexpected row decoding error: " + std::string{error.what()}, table.name, row.key));
                }
            };

            const auto row_family = entity_kind(table.name);
            if (row_family == "data_type" && table.record_count >= 512U) {
                if (!data_type_worker_setup_attempted) {
                    data_type_worker_setup_attempted = true;
                    const auto requested_workers = recommended_data_type_worker_count(table.record_count);
                    if (requested_workers >= 2U) {
                        std::vector<SourceRecordIndex> readers;
                        readers.reserve(requested_workers);
                        for (std::size_t index{}; index < requested_workers; ++index) {
                            auto reader = source_index.create_reader();
                            if (!reader) {
                                telemetry::log_required(
                                    telemetry::Severity::warning, "project",
                                    "GZF parallel datatype import unavailable; using serial source joins",
                                    std::array{telemetry::Field{"recode.migration.worker_readers_created",
                                                                static_cast<std::int64_t>(readers.size())},
                                               telemetry::Field{"recode.migration.worker_reader_failure",
                                                                reader.error().message}});
                                readers.clear();
                                break;
                            }
                            readers.push_back(std::move(*reader));
                        }
                        if (readers.size() >= 2U) {
                            data_type_workers = std::make_unique<SourceRecordTransformWorkers<Json>>(
                                std::move(readers), transform_data_type);
                            data_type_worker_count = data_type_workers->worker_count();
                            if (data_type_worker_count < 2U)
                                data_type_workers.reset();
                        }
                    }
                }

                if (data_type_workers) {
                    telemetry::Span data_type_span{"migration.ghidra.gzf.data_type_import",
                                                   telemetry::current_operation_id(),
                                                   telemetry::SpanKind::internal, "project"};
                    data_type_span.attribute("recode.migration.source_table", table.name);
                    data_type_span.attribute("recode.migration.data_type_worker_count",
                                             static_cast<std::int64_t>(data_type_worker_count));
                    active_data_type_table.store(&table, std::memory_order_release);
                    constexpr std::size_t data_type_batch_row_limit{512U};
                    constexpr std::size_t data_type_batch_source_byte_limit{2U * 1024U * 1024U};
                    std::vector<GzfDatabaseRecord> batch;
                    batch.reserve(data_type_batch_row_limit);
                    std::size_t batch_source_bytes{};
                    std::uint64_t table_transform_wall_ms{};
                    std::uint64_t table_ordered_materialization_ms{};
                    const auto flush_batch = [&]() -> core::Result<void> {
                        if (batch.empty())
                            return {};
                        const auto transform_started = std::chrono::steady_clock::now();
                        auto payloads = data_type_workers->transform_batch(batch);
                        table_transform_wall_ms += static_cast<std::uint64_t>(
                            std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - transform_started)
                                .count());
                        if (!payloads)
                            return std::unexpected(payloads.error());
                        const auto ordered_started = std::chrono::steady_clock::now();
                        for (std::size_t index{}; index < batch.size(); ++index) {
                            auto row_payload = std::move((*payloads)[index]);
                            const auto processed = process_row(batch[index], &row_payload);
                            if (!processed)
                                return processed;
                        }
                        table_ordered_materialization_ms += static_cast<std::uint64_t>(
                            std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - ordered_started)
                                .count());
                        ++data_type_parallel_batch_count;
                        data_type_parallel_rows += batch.size();
                        data_type_parallel_peak_batch_bytes = std::max(
                            data_type_parallel_peak_batch_bytes, static_cast<std::uint64_t>(batch_source_bytes));
                        batch.clear();
                        batch_source_bytes = 0U;
                        return {};
                    };
                    const auto scanned = source_index.for_each_record(
                        table.name, [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                            const auto row_bytes = row.key.size() + row.fields_json.size();
                            if (!batch.empty() &&
                                (batch.size() >= data_type_batch_row_limit ||
                                 row_bytes > data_type_batch_source_byte_limit -
                                                 std::min(batch_source_bytes, data_type_batch_source_byte_limit))) {
                                const auto flushed = flush_batch();
                                if (!flushed)
                                    return flushed;
                            }
                            batch.push_back(row);
                            batch_source_bytes += row_bytes;
                            return batch.size() >= data_type_batch_row_limit ||
                                           batch_source_bytes >= data_type_batch_source_byte_limit
                                       ? flush_batch()
                                       : core::Result<void>{};
                        });
                    if (!scanned) {
                        data_type_span.fail(scanned.error(), "scan_datatype_rows");
                        extraction_span.fail(scanned.error(), "scan_datatype_rows");
                        return std::unexpected(scanned.error());
                    }
                    const auto flushed = flush_batch();
                    if (!flushed) {
                        data_type_span.fail(flushed.error(), "transform_datatype_rows");
                        extraction_span.fail(flushed.error(), "transform_datatype_rows");
                        return std::unexpected(flushed.error());
                    }
                    table_progress.finish(table_rows_scanned);
                    data_type_parallel_transform_wall_ms += table_transform_wall_ms;
                    data_type_parallel_ordered_materialization_ms += table_ordered_materialization_ms;
                    data_type_span.attribute("recode.migration.data_type_rows_completed",
                                             static_cast<std::int64_t>(table_rows_scanned));
                    data_type_span.attribute("recode.migration.data_type_transform_wall_ms",
                                             static_cast<std::int64_t>(table_transform_wall_ms));
                    data_type_span.attribute("recode.migration.data_type_ordered_materialization_ms",
                                             static_cast<std::int64_t>(table_ordered_materialization_ms));
                    data_type_span.attribute("recode.migration.data_type_batch_row_limit",
                                             static_cast<std::int64_t>(data_type_batch_row_limit));
                    data_type_span.attribute("recode.migration.data_type_batch_source_byte_limit",
                                             static_cast<std::int64_t>(data_type_batch_source_byte_limit));
                    data_type_span.result("parallel_completed");
                    continue;
                }
            }

            if (table.name == "Data") {
                const auto requested_workers = recommended_data_worker_count(table.record_count);
                std::unique_ptr<SourceRecordTransformWorkers<Json>> workers;
                if (requested_workers >= 2U) {
                    std::vector<SourceRecordIndex> readers;
                    readers.reserve(requested_workers);
                    for (std::size_t index{}; index < requested_workers; ++index) {
                        auto reader = source_index.create_reader();
                        if (!reader) {
                            telemetry::log_required(
                                telemetry::Severity::warning, "project",
                                "GZF parallel Data import unavailable; using serial source joins",
                                std::array{telemetry::Field{"recode.migration.worker_readers_created",
                                                            static_cast<std::int64_t>(readers.size())},
                                           telemetry::Field{"recode.migration.worker_reader_failure",
                                                            reader.error().message}});
                            readers.clear();
                            break;
                        }
                        readers.push_back(std::move(*reader));
                    }
                    if (readers.size() >= 2U) {
                        const auto transform = [&](const GzfDatabaseRecord& row,
                                                   SourceRecordIndex& worker_index) {
                            return build_record_payload(
                                table, row, *address_decoder, worker_index, instruction_decoder,
                                builtin_type_widths, instruction_prototypes, &data_type_lookup);
                        };
                        workers = std::make_unique<SourceRecordTransformWorkers<Json>>(
                            std::move(readers), transform);
                    }
                }
                telemetry::log_required(
                    telemetry::Severity::info, "project", "GZF Data worker pool initialized",
                    std::array{telemetry::Field{"recode.migration.data_worker_count_requested",
                                               static_cast<std::int64_t>(requested_workers)},
                               telemetry::Field{"recode.migration.data_worker_count_created",
                                               static_cast<std::int64_t>(workers ? workers->worker_count() : 0U)},
                               telemetry::Field{"recode.migration.data_rows_total",
                                               static_cast<std::int64_t>(table.record_count)}});
                const auto symbol_type_writes_started = source_index.begin_symbol_data_type_writes();
                if (!symbol_type_writes_started)
                    return std::unexpected(symbol_type_writes_started.error());
                if (workers && workers->worker_count() >= 2U) {
                    telemetry::Span data_span{"migration.ghidra.gzf.data_import",
                                              telemetry::current_operation_id(),
                                              telemetry::SpanKind::internal, "project"};
                    data_span.attribute("recode.migration.data_worker_count",
                                        static_cast<std::int64_t>(workers->worker_count()));
                    constexpr std::size_t data_batch_size{4'096U};
                    std::vector<GzfDatabaseRecord> batch;
                    batch.reserve(data_batch_size);
                    const auto flush_batch = [&]() -> core::Result<void> {
                        const auto payloads = workers->transform_batch(batch);
                        if (!payloads)
                            return std::unexpected(payloads.error());
                        for (std::size_t index{}; index < batch.size(); ++index) {
                            auto row_payload = std::move((*payloads)[index]);
                            const auto processed = process_row(batch[index], &row_payload);
                            if (!processed)
                                return processed;
                        }
                        batch.clear();
                        return {};
                    };
                    const auto scanned = GzfDatabaseReader::for_each_table_record(
                        database_path, table, [&](GzfDatabaseRecord row) -> core::Result<void> {
                            batch.push_back(std::move(row));
                            return batch.size() == data_batch_size ? flush_batch() : core::Result<void>{};
                        });
                    if (!scanned) {
                        data_span.fail(scanned.error(), "scan_data_rows");
                        extraction_span.fail(scanned.error(), "scan_data_rows");
                        return std::unexpected(scanned.error());
                    }
                    const auto flushed = flush_batch();
                    if (!flushed) {
                        data_span.fail(flushed.error(), "transform_data_rows");
                        extraction_span.fail(flushed.error(), "transform_data_rows");
                        return std::unexpected(flushed.error());
                    }
                    table_progress.finish(table_rows_scanned);
                    data_span.attribute("recode.migration.data_rows_completed",
                                        static_cast<std::int64_t>(table_rows_scanned));
                    data_span.result("completed");
                    telemetry::log_required(
                        telemetry::Severity::info, "project", "GZF Data import completed",
                        std::array{telemetry::Field{"recode.migration.data_worker_count",
                                                   static_cast<std::int64_t>(workers->worker_count())},
                                   telemetry::Field{"recode.migration.data_rows_completed",
                                                   static_cast<std::int64_t>(table_rows_scanned)}});
                    const auto symbol_types_committed = source_index.finish_symbol_data_type_writes();
                    if (!symbol_types_committed)
                        return std::unexpected(symbol_types_committed.error());
                    continue;
                }
            }

            if (dependency_tables.contains(table.name)) {
                const auto streamed = source_index.for_each_record(
                    table.name, [&](const GzfDatabaseRecord& row) { return process_row(row, nullptr); });
                if (!streamed)
                    return std::unexpected(streamed.error());
            } else {
                const auto streamed = GzfDatabaseReader::for_each_table_record(
                    database_path, table,
                    [&](GzfDatabaseRecord row) { return process_row(row, nullptr); });
                if (!streamed)
                    return std::unexpected(streamed.error());
            }
            if (table.name == "Data") {
                const auto symbol_types_committed = source_index.finish_symbol_data_type_writes();
                if (!symbol_types_committed)
                    return std::unexpected(symbol_types_committed.error());
            }
            table_progress.finish(table_rows_scanned);
        }

        // External FUNCTION and LABEL symbols are not guaranteed to have a Function Data row. Bind imports to their
        // saved IAT addresses and materialize the matching `__imp_*` global. If the IAT reference is missing, fail
        // instead of persisting a synthetic `ghidra-external` address as a DLL function entry.
        const auto synthesized_imports = source_index.for_each_record(
            "Symbols", [&](const GzfDatabaseRecord& symbol) -> core::Result<void> {
                const auto symbol_type = unsigned_value(field_value(symbol.fields_json, "Symbol Type"));
                // Ghidra represents function imports either as FUNCTION symbols (5) or external LABEL symbols (0).
                // Only external FUNCTION and LABEL symbols can represent callable imports here.
                if (!symbol_type || (*symbol_type != ghidra_function_symbol_type && *symbol_type != 0U))
                    return {};
                const auto address = unsigned_value(field_value(symbol.fields_json, "Address"));
                if (!address || address_decoder->decode(*address).starts_with("0x"))
                    return {};
                const auto name_value = field_value(symbol.fields_json, "Name");
                const auto name = name_value.is_string() ? name_value.get<std::string>() : std::string{};
                if (name.empty())
                    return {};
                const auto saved_function = source_index.find_record("Function Data", symbol.key);
                if (!saved_function)
                    return std::unexpected(saved_function.error());
                const bool has_function_data = saved_function->has_value();
                const auto symbol_flags = unsigned_value(field_value(symbol.fields_json, "Flags")).value_or(0U);
                const bool imported_function = ghidra_symbol_source_name(symbol_flags) == "IMPORTED";
                const auto namespace_id = unsigned_value(field_value(symbol.fields_json, "Namespace"));
                const auto namespace_key = namespace_id ? std::to_string(*namespace_id) : std::string{};
                const auto iat_key = source_index.external_iat_address(
                    std::to_string(*address), name, namespace_key);
                if (!iat_key)
                    return std::unexpected(iat_key.error());
                if (!*iat_key && imported_function && (*symbol_type == ghidra_function_symbol_type || has_function_data))
                    return std::unexpected(record_error(
                        "Ghidra provided no IAT address for the imported function", "Symbols", symbol.key));
                if (!*iat_key)
                    return {};
                std::uint64_t iat_address{};
                const auto& key_text = **iat_key;
                const auto [end, error] =
                    std::from_chars(key_text.data(), key_text.data() + key_text.size(), iat_address);
                if (error != std::errc{} || end != key_text.data() + key_text.size())
                    return std::unexpected(record_error(
                        "A GZF external function maps to an invalid IAT address", "Symbols", symbol.key));

                const auto function_namespace = namespace_id
                                                    ? resolve_namespace_path(source_index, *namespace_id)
                                                    : core::Result<std::string>{std::string{}};
                if (!function_namespace)
                    return std::unexpected(function_namespace.error());
                if (function_namespace->empty())
                    return {};

                const auto has_saved_iat_symbol = source_index.has_import_iat_slot(std::to_string(iat_address));
                if (!has_saved_iat_symbol)
                    return std::unexpected(has_saved_iat_symbol.error());
                if (!*has_saved_iat_symbol) {
                    const auto import_name = "__imp_" + name;
                    const auto symbol_payload = Json{{"schema_version", 1U},
                                                     {"name", import_name},
                                                     {"address", address_decoder->decode(iat_address)},
                                                     // The import pointer is a RAM global owned by the executable;
                                                     // only the external function belongs to the DLL namespace.
                                                     {"namespace", ""},
                                                     {"symbol_type", "GLOBAL_VAR"},
                                                     {"source", "IMPORTED"},
                                                     {"primary", true},
                                                     {"external", false}};
                    progress.extend_total("symbol");
                    const auto emitted_symbol = emit(MigrationEntity{
                        "symbol", "ghidra-import-iat:" + std::to_string(iat_address), symbol_payload.dump()},
                        accept, progress);
                    if (!emitted_symbol)
                        return emitted_symbol;
                }

                if (has_function_data)
                    return {};

                const bool infer_import_name = ghidra_symbol_source_name(symbol_flags) != "DEFAULT";
                const auto inferred_import = generated_source_grouping_plan.entity_namespace_plan.apply(
                    infer_import_name ? std::string_view{name} : std::string_view{}, *function_namespace);

                Json payload{{"schema_version", 1},
                             {"name", infer_import_name ? inferred_import.name : name},
                             {"entry", address_decoder->decode(iat_address)},
                             {"namespace", inferred_import.namespace_name},
                             {"body_ranges", Json::array()},
                             {"external", true},
                             {"no_return", false},
                             {"this_call", false},
                             {"variadic", false},
                             {"inline_hint", false},
                             {"parameters", Json::array()},
                             {"source_function_id", "ghidra.symbol." + symbol.key},
                             {"source", "ghidra-import-symbol-without-prototype"}};
                progress.extend_total("function");
                const auto entity = emit(MigrationEntity{
                    "function", "function:" + address_decoder->decode(iat_address) + ":symbol:" + symbol.key,
                    payload.dump()}, accept, progress);
                return entity;
            });
        if (!synthesized_imports)
            return std::unexpected(synthesized_imports.error());

        std::vector<core::GeneratedSourceFile> generated_source_files;
        generated_source_files.reserve(imported_generated_source_files.size());
        std::vector<core::GeneratedTypeFunctionOwner> function_signature_owners;
        if (function_signature_owner_tracking_complete)
            function_signature_owners.reserve(function_signature_owner_relation_count);
        for (auto& source_file : imported_generated_source_files) {
            core::GeneratedSourceFile generated_file;
            generated_file.id = std::move(source_file.id);
            generated_file.relative_path = std::move(source_file.relative_path);
            generated_file.kind = core::GeneratedSourceFileKind::header;
            generated_file.order_mode = core::GeneratedSourceOrderMode::manual;
            generated_file.members = std::move(source_file.members);
            if (function_signature_owner_tracking_complete)
                function_signature_owners.insert(function_signature_owners.end(),
                                                 std::make_move_iterator(source_file.function_signature_owners.begin()),
                                                 std::make_move_iterator(source_file.function_signature_owners.end()));
            generated_source_files.push_back(std::move(generated_file));
        }
        if (function_signature_owner_tracking_complete) {
            function_signature_owners.insert(
                function_signature_owners.end(),
                std::make_move_iterator(external_function_signature_owners.begin()),
                std::make_move_iterator(external_function_signature_owners.end()));
            std::vector<std::string> function_signature_type_ids(
                generated_source_grouping_plan.function_signature_type_ids.size());
            std::ranges::transform(generated_source_grouping_plan.function_signature_type_ids,
                                   function_signature_type_ids.begin(), [](std::uint64_t type_id) {
                                       return "ghidra.type." + std::to_string(type_id);
                                   });
            core::localize_unique_generated_function_types(generated_source_files, function_signature_type_ids,
                                                           function_signature_owners);
        }
        std::ranges::sort(generated_source_files, {}, &core::GeneratedSourceFile::relative_path);
        for (const auto& source_file : generated_source_files) {
            Json members = Json::array();
            for (const auto& member : source_file.members)
                members.push_back(Json{{"entity_kind", core::generated_source_entity_kind_name(member.entity_kind)},
                                       {"entity_id", member.entity_id},
                                       {"role", core::generated_source_entity_role_name(member.role)}});
            Json file{{"id", source_file.id}, {"relative_path", source_file.relative_path}, {"kind", "header"},
                      {"order_mode", "manual"}, {"sort_key", "name"}, {"group_by_namespace", false},
                      {"namespace_order", Json::array()}, {"members", std::move(members)}, {"revision", 0U}};
            const auto emitted = emit(MigrationEntity{
                "generated_source_file", "ghidra-generated-source-file." + source_file.id,
                Json{{"schema_version", 1}, {"model", std::move(file)}}.dump()},
                accept, progress);
            if (!emitted)
                return std::unexpected(emitted.error());
        }

        const auto totals_match = progress.validate();
        if (!totals_match) {
            extraction_span.fail(totals_match.error(), "validate_entity_totals");
            return std::unexpected(totals_match.error());
        }
        progress.finish();
        MigrationManifest manifest{
            .format_id = inspection.format.id,
            .source_path = inspection.path,
            .source_snapshot_id = source_snapshot_id(inspection),
            .metadata_json = inspection.metadata_json,
            .entities = progress.visible_entities(),
        };
        std::uint64_t emitted_total{};
        for (const auto& family : manifest.entities)
            emitted_total += family.completed;
        extraction_span.attribute("recode.migration.entity_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
            emitted_total, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        extraction_span.attribute("recode.migration.source_rows_staged", static_cast<std::int64_t>(std::min<std::uint64_t>(
            staged_source_rows, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        /// Clamp counters to OTel's signed integer attribute representation without losing small exact totals.
        const auto bounded_cache_count = [](std::uint64_t value) {
            return static_cast<std::int64_t>(std::min<std::uint64_t>(
                value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
        };
        const auto resolver_cache_stats = source_index.resolver_cache_stats();
        extraction_span.attribute("recode.migration.namespace_cache_hits",
                                  bounded_cache_count(resolver_cache_stats.namespace_path_hits));
        extraction_span.attribute("recode.migration.namespace_cache_misses",
                                  bounded_cache_count(resolver_cache_stats.namespace_path_misses));
        extraction_span.attribute("recode.migration.category_cache_hits",
                                  bounded_cache_count(resolver_cache_stats.category_path_hits));
        extraction_span.attribute("recode.migration.category_cache_misses",
                                  bounded_cache_count(resolver_cache_stats.category_path_misses));
        extraction_span.attribute("recode.migration.type_identity_cache_hits",
                                  bounded_cache_count(resolver_cache_stats.type_identity_hits));
        extraction_span.attribute("recode.migration.type_identity_cache_misses",
                                  bounded_cache_count(resolver_cache_stats.type_identity_misses));
        extraction_span.attribute("recode.migration.source_type_name_cache_hits",
                                  bounded_cache_count(resolver_cache_stats.source_type_name_hits));
        extraction_span.attribute("recode.migration.source_type_name_cache_misses",
                                  bounded_cache_count(resolver_cache_stats.source_type_name_misses));
        telemetry::log_required(
            telemetry::Severity::info, "project", "GZF defined-data type-name cache completed",
            std::array{telemetry::Field{"recode.migration.source_type_name_cache_hits",
                                       bounded_cache_count(resolver_cache_stats.source_type_name_hits)},
                       telemetry::Field{"recode.migration.source_type_name_cache_misses",
                                       bounded_cache_count(resolver_cache_stats.source_type_name_misses)}});
        extraction_span.attribute("recode.migration.receiver_type_cache_hits",
                                  bounded_cache_count(resolver_cache_stats.receiver_type_hits));
        extraction_span.attribute("recode.migration.receiver_type_cache_misses",
                                  bounded_cache_count(resolver_cache_stats.receiver_type_misses));
        const auto string_cache_stats = string_types.cache_stats();
        extraction_span.attribute("recode.migration.string_type_cache_hits",
                                  bounded_cache_count(string_cache_stats.string_hits));
        extraction_span.attribute("recode.migration.string_type_cache_misses",
                                  bounded_cache_count(string_cache_stats.string_misses));
        extraction_span.attribute("recode.migration.string_type_negative_cache_hits",
                                  bounded_cache_count(string_cache_stats.string_negative_hits));
        extraction_span.attribute("recode.migration.character_type_cache_hits",
                                  bounded_cache_count(string_cache_stats.character_hits));
        extraction_span.attribute("recode.migration.character_type_cache_misses",
                                  bounded_cache_count(string_cache_stats.character_misses));
        extraction_span.attribute("recode.migration.character_type_negative_cache_hits",
                                  bounded_cache_count(string_cache_stats.character_negative_hits));
        telemetry::log_required(
            telemetry::Severity::info, "project", "GZF string-type resolver cache completed",
            std::array{telemetry::Field{"recode.migration.string_type_cache_hits",
                                       bounded_cache_count(string_cache_stats.string_hits)},
                       telemetry::Field{"recode.migration.string_type_cache_misses",
                                       bounded_cache_count(string_cache_stats.string_misses)},
                       telemetry::Field{"recode.migration.string_type_negative_cache_hits",
                                       bounded_cache_count(string_cache_stats.string_negative_hits)},
                       telemetry::Field{"recode.migration.character_type_cache_hits",
                                       bounded_cache_count(string_cache_stats.character_hits)},
                       telemetry::Field{"recode.migration.character_type_cache_misses",
                                       bounded_cache_count(string_cache_stats.character_misses)},
                       telemetry::Field{"recode.migration.character_type_negative_cache_hits",
                                       bounded_cache_count(string_cache_stats.character_negative_hits)}});
        const auto memory_range_cache_stats = source_index.memory_range_cache_stats();
        extraction_span.attribute("recode.migration.memory_range_cache_hits",
                                  bounded_cache_count(memory_range_cache_stats.hits));
        extraction_span.attribute("recode.migration.memory_range_cache_misses",
                                  bounded_cache_count(memory_range_cache_stats.misses));
        extraction_span.attribute("recode.migration.memory_range_cache_peak_bytes",
                                  bounded_cache_count(memory_range_cache_stats.peak_bytes));
        extraction_span.attribute("recode.migration.instruction_memory_window_hits",
                                  bounded_cache_count(memory_range_cache_stats.instruction_window_hits));
        extraction_span.attribute("recode.migration.instruction_memory_window_misses",
                                  bounded_cache_count(memory_range_cache_stats.instruction_window_misses));
        extraction_span.attribute("recode.migration.instruction_memory_window_peak_bytes",
                                  bounded_cache_count(memory_range_cache_stats.instruction_window_peak_bytes));
        extraction_span.attribute("recode.migration.data_type_worker_count",
                                  static_cast<std::int64_t>(data_type_worker_count));
        extraction_span.attribute("recode.migration.data_type_parallel_rows",
                                  bounded_cache_count(data_type_parallel_rows));
        extraction_span.attribute("recode.migration.data_type_parallel_batch_count",
                                  bounded_cache_count(data_type_parallel_batch_count));
        extraction_span.attribute("recode.migration.data_type_parallel_peak_batch_source_bytes",
                                  bounded_cache_count(data_type_parallel_peak_batch_bytes));
        extraction_span.attribute("recode.migration.data_type_parallel_transform_wall_ms",
                                  bounded_cache_count(data_type_parallel_transform_wall_ms));
        extraction_span.attribute("recode.migration.data_type_parallel_ordered_materialization_ms",
                                  bounded_cache_count(data_type_parallel_ordered_materialization_ms));
        if (data_type_parallel_rows > 0U) {
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF datatype row transforms completed",
                std::array{telemetry::Field{"recode.migration.data_type_worker_count",
                                            static_cast<std::int64_t>(data_type_worker_count)},
                           telemetry::Field{"recode.migration.data_type_parallel_rows",
                                            bounded_cache_count(data_type_parallel_rows)},
                           telemetry::Field{"recode.migration.data_type_parallel_batch_count",
                                            bounded_cache_count(data_type_parallel_batch_count)},
                           telemetry::Field{"recode.migration.data_type_parallel_peak_batch_source_bytes",
                                            bounded_cache_count(data_type_parallel_peak_batch_bytes)},
                           telemetry::Field{"recode.migration.data_type_parallel_transform_wall_ms",
                                            bounded_cache_count(data_type_parallel_transform_wall_ms)},
                           telemetry::Field{"recode.migration.data_type_parallel_ordered_materialization_ms",
                                            bounded_cache_count(data_type_parallel_ordered_materialization_ms)}});
        }
        telemetry::log_required(
            telemetry::Severity::info, "project", "GZF memory-range cache completed",
            std::array{telemetry::Field{"recode.migration.memory_range_cache_hits",
                                        bounded_cache_count(memory_range_cache_stats.hits)},
                       telemetry::Field{"recode.migration.memory_range_cache_misses",
                                        bounded_cache_count(memory_range_cache_stats.misses)},
                       telemetry::Field{"recode.migration.memory_range_cache_peak_bytes",
                                        bounded_cache_count(memory_range_cache_stats.peak_bytes)},
                       telemetry::Field{"recode.migration.memory_range_cache_limit_bytes",
                                        static_cast<std::int64_t>(maximum_cached_memory_range_bytes)},
                       telemetry::Field{"recode.migration.instruction_memory_window_hits",
                                        bounded_cache_count(memory_range_cache_stats.instruction_window_hits)},
                       telemetry::Field{"recode.migration.instruction_memory_window_misses",
                                        bounded_cache_count(memory_range_cache_stats.instruction_window_misses)},
                       telemetry::Field{"recode.migration.instruction_memory_window_peak_bytes",
                                        bounded_cache_count(memory_range_cache_stats.instruction_window_peak_bytes)},
                       telemetry::Field{"recode.migration.instruction_memory_window_limit_bytes",
                                        static_cast<std::int64_t>(instruction_memory_window_capacity_bytes)}});
        extraction_span.result("completed");
        return manifest;
    }

private:
    /// Caps relationship chains whose depth would otherwise let malformed input grow call-local state without bound.
    static constexpr std::size_t maximum_relationship_depth{256U};
    /// Bounds path and receiver lookup acceleration so unusual namespace graphs stay memory-safe.
    static constexpr std::size_t maximum_resolver_cache_entries{65'536U};
    /// Divides the resolver budget across concurrently open SQLite readers instead of multiplying it per worker.
    static constexpr std::size_t maximum_worker_resolver_cache_entries{16'384U};
    /// Limits simultaneous source transforms while leaving a logical processor available for orchestration and RPC.
    static constexpr std::size_t maximum_source_transform_workers{8U};
    /// Limits concurrent reference JSON transforms so the sequential migration sink can drain each bounded batch.
    static constexpr std::size_t maximum_reference_transform_workers{8U};
    /// Leaves one logical processor for the owning scan and migration coordinator while bounding isolated decoders.
    static constexpr std::size_t maximum_instruction_decode_workers{15U};
    /// Caps function transforms at the best measured GTA5 setting while reserving CPU and cache for source scans.
    static constexpr std::size_t maximum_function_transform_workers{12U};
    /// Keeps datatype identity/name hits available even when namespace caches consume their own independent budget.
    /// Each cache holds at most 131,072 IDs; the source-name cache also skips names above 256 bytes, keeping the
    /// conservative combined allocation for these two maps below roughly 80 MiB including hash-table storage.
    static constexpr std::size_t maximum_type_lookup_cache_entries{131'072U};
    /// Caps each isolated worker's datatype cache; shared row maps cover the high-cardinality Data hot path.
    static constexpr std::size_t maximum_worker_type_lookup_cache_entries{16'384U};
    /// Covers the observed 82,201 GTA5 type IDs while keeping both classification maps below a fixed entry cap.
    static constexpr std::size_t maximum_string_resolver_cache_entries{131'072U};
    /// Avoids retaining outlier source names whose per-entry allocations would make an entry-count cap misleading.
    static constexpr std::size_t maximum_cached_type_name_bytes{256U};
    /// Values persisted by Ghidra SymbolType.java for function and parameter symbols in Symbols rows.
    static constexpr std::uint64_t ghidra_function_symbol_type{5U};
    static constexpr std::uint64_t ghidra_parameter_symbol_type{6U};
    /// Ghidra's persisted SymbolType.NAMESPACE ID; class and library scopes must retain their entity kind.
    static constexpr std::uint64_t ghidra_namespace_symbol_type{3U};
    /// RefType.DATA value persisted in Ghidra's FROM REFS records.
    static constexpr std::uint8_t ghidra_data_reference_type_id{100U};
    /// Retains at most 131,072 datatype rows and 32 MiB of display-name bytes for concurrent Data normalization.
    static constexpr std::size_t maximum_data_type_lookup_entries{131'072U};
    static constexpr std::size_t maximum_data_type_name_bytes{32U * 1024U * 1024U};
    /// Bounds the tiny per-program convention map; unretained IDs use the exact indexed lookup path.
    static constexpr std::size_t maximum_calling_convention_lookup_entries{4'096U};
    /// Keeps repeated string reads from copying large memory rows while bounding retained bytes to one 32 MiB range.
    static constexpr std::size_t maximum_cached_memory_range_bytes{32U * 1024U * 1024U};
    /// Bounds exact GZF instruction-byte sampling to one 64 KiB rolling window regardless of memory-block size.
    static constexpr std::size_t instruction_memory_window_capacity_bytes{64U * 1024U};

    /// Retains only hot function joins so large imports avoid hundreds of thousands of random SQLite probes.
    /// Symbol fields and body ranges are immutable after source indexing; worker readers share this bounded cache.
    class FunctionMetadataCache final {
    public:
        /// Reports retained bytes and concurrent lookup outcomes without logging per-function activity.
        struct Stats final {
            /// Number of cached FUNCTION symbol records retained.
            std::uint64_t function_symbol_entries{};
            /// Approximate application bytes retained by cached FUNCTION symbol keys and JSON fields.
            std::uint64_t function_symbol_bytes{};
            /// Number of function body-range rows retained for indexed lookup.
            std::uint64_t function_range_entries{};
            /// Approximate application bytes retained by cached body-range owners and bounds.
            std::uint64_t function_range_bytes{};
            /// Whether body ranges are complete; incomplete caches always fall back to the disk index.
            bool function_ranges_complete{};
            /// FUNCTION symbol lookups served from the shared immutable cache.
            std::uint64_t function_symbol_hits{};
            /// FUNCTION symbol lookups that fell back to the disk index.
            std::uint64_t function_symbol_misses{};
            /// Per-function range reads served by the complete range cache.
            std::uint64_t function_range_lookups{};
            /// Distinct functions represented by the complete bounded parameter-owner index.
            std::uint64_t function_parameter_owner_entries{};
            /// Approximate bytes retained by the parameter-owner index.
            std::uint64_t function_parameter_owner_bytes{};
            /// Whether the owner index is complete; false requires indexed SQLite checks for every function.
            bool function_parameter_owner_index_complete{};
            /// No-parameter lookups answered from the complete owner index without a SQLite cursor seek.
            std::uint64_t function_parameter_empty_owner_skips{};
        };

        /// Retains one FUNCTION symbol while independent entry and byte ceilings remain available.
        /// @param key Decimal primary key used by the matching Function Data row.
        /// @param fields_json Compact saved symbol fields required in the normalized function payload.
        void retain_function_symbol(std::string_view key, std::string_view fields_json) {
            if (function_symbols_.size() >= maximum_function_symbol_cache_entries ||
                key.size() + fields_json.size() + cache_node_overhead_bytes > maximum_function_symbol_cache_bytes -
                    std::min(function_symbol_bytes_, maximum_function_symbol_cache_bytes))
                return;
            const auto [_, inserted] = function_symbols_.try_emplace(std::string{key}, fields_json);
            if (inserted)
                function_symbol_bytes_ += key.size() + fields_json.size() + cache_node_overhead_bytes;
        }

        /// Retains one saved thunk edge so function normalization avoids one SQLite seek per Function Data row.
        /// The complete map is capped independently; overflow clears the partial map and uses exact indexed lookups.
        /// @param key Decimal primary key shared by the Function Data and Thunk Functions tables.
        /// @param linked_function_id Ghidra function/symbol ID referenced by the thunk, or empty for malformed data.
        void retain_function_thunk_target(
            std::string_view key, std::optional<std::uint64_t> linked_function_id) {
            if (!function_thunk_targets_complete_)
                return;
            const auto row_bytes = key.size() + sizeof(std::uint64_t) + cache_node_overhead_bytes;
            if (!linked_function_id || function_thunk_targets_.size() >= maximum_function_thunk_target_entries ||
                row_bytes > maximum_function_thunk_target_bytes -
                                std::min(function_thunk_target_bytes_, maximum_function_thunk_target_bytes)) {
                decltype(function_thunk_targets_){}.swap(function_thunk_targets_);
                function_thunk_target_bytes_ = 0U;
                function_thunk_targets_complete_ = false;
                return;
            }
            const auto [_, inserted] = function_thunk_targets_.try_emplace(std::string{key}, *linked_function_id);
            if (inserted)
                function_thunk_target_bytes_ += row_bytes;
        }

        /// Returns whether every saved thunk relation is available in the bounded in-memory lookup.
        /// @return True when a missing map key proves a function is not a thunk; false requires SQLite fallback.
        [[nodiscard]] bool function_thunk_targets_complete() const noexcept {
            return function_thunk_targets_complete_;
        }

        /// Looks up one immutable function-to-thunk-target edge without allocating a temporary key.
        /// @param function_id Decimal Function Data key.
        /// @return Linked Function Data/Symbols key, or empty when this function is not a saved thunk.
        [[nodiscard]] std::optional<std::uint64_t> cached_function_thunk_target(std::string_view function_id) const {
            const auto found = function_thunk_targets_.find(function_id);
            return found == function_thunk_targets_.end() ? std::nullopt
                                                          : std::optional<std::uint64_t>{found->second};
        }

        /// Retains the parent ID for one saved PARAMETER symbol within the fixed owner-index budget.
        /// @param owner_id Decimal function Symbol ID stored in the parameter's Namespace field.
        /// @return Nothing; an overflow invalidates this optional index so all callers safely fall back to SQLite.
        void retain_function_parameter_owner(std::string_view owner_id) {
            if (!function_parameter_owner_index_complete_ || owner_id.empty())
                return;
            const auto row_bytes = owner_id.size() + cache_node_overhead_bytes;
            if (function_parameter_owners_.size() >= maximum_function_parameter_owner_entries ||
                row_bytes > maximum_function_parameter_owner_bytes -
                    std::min(function_parameter_owner_bytes_, maximum_function_parameter_owner_bytes)) {
                decltype(function_parameter_owners_){}.swap(function_parameter_owners_);
                function_parameter_owner_bytes_ = 0U;
                function_parameter_owner_index_complete_ = false;
                return;
            }
            const auto [_, inserted] = function_parameter_owners_.emplace(owner_id);
            if (inserted)
                function_parameter_owner_bytes_ += row_bytes;
        }

        /// Answers whether a function has any saved parameter rows when the complete bounded index fits.
        /// @param owner_id Decimal function Symbol ID from the Function Data primary key.
        /// @return True/false when the owner index is complete, or empty when SQLite must answer exactly.
        [[nodiscard]] std::optional<bool> cached_function_has_parameters(std::string_view owner_id) const {
            if (!function_parameter_owner_index_complete_)
                return std::nullopt;
            if (function_parameter_owners_.contains(owner_id))
                return true;
            function_parameter_empty_owner_skips_.fetch_add(1U, std::memory_order_relaxed);
            return false;
        }

        /// Returns saved FUNCTION symbol JSON without touching the large all-symbol SQLite index.
        /// @param key Decimal primary key from the current Function Data row.
        /// @return Pointer to immutable compact JSON fields, or null when the capped cache does not contain this key.
        [[nodiscard]] const std::string* find_function_symbol(std::string_view key) const {
            const auto found = function_symbols_.find(key);
            if (found == function_symbols_.end()) {
                function_symbol_misses_.fetch_add(1U, std::memory_order_relaxed);
                return nullptr;
            }
            function_symbol_hits_.fetch_add(1U, std::memory_order_relaxed);
            return &found->second;
        }

        /// Retains one body range until the complete owner-to-range map fits its independent byte and row limits.
        /// @param owner_id Decimal function Symbol ID owning the range.
        /// @param start_key Original signed address key from Ghidra's range table.
        /// @param end_key Original unsigned end address from Ghidra's range table.
        void retain_function_range(std::string_view owner_id, std::string_view start_key,
                                   std::string_view end_key) {
            if (!function_ranges_complete_)
                return;
            const auto row_bytes = owner_id.size() + start_key.size() + end_key.size() + cache_node_overhead_bytes;
            if (function_range_entries_ >= maximum_function_range_cache_entries ||
                row_bytes > maximum_function_range_cache_bytes -
                    std::min(function_range_bytes_, maximum_function_range_cache_bytes)) {
                // Partial ranges are incorrect for a function, so discard the partial cache and use SQLite instead.
                decltype(function_ranges_){}.swap(function_ranges_);
                function_range_entries_ = 0U;
                function_range_bytes_ = 0U;
                function_ranges_complete_ = false;
                return;
            }
            function_ranges_[std::string{owner_id}].push_back(
                FunctionBodyRange{std::string{start_key}, std::string{end_key}});
            ++function_range_entries_;
            function_range_bytes_ += row_bytes;
        }

        /// Reports whether every saved range row fits the cache, allowing an absent owner to mean no ranges.
        /// @return True when lookups can safely bypass SQLite, including functions with no saved body ranges.
        [[nodiscard]] bool function_ranges_complete() const noexcept {
            return function_ranges_complete_;
        }

        /// Visits all cached ranges only after the owner-to-range map is known to be complete.
        /// @param owner_id Decimal function Symbol ID whose saved body is being built.
        /// @param accept Synchronous receiver for each start/end pair.
        /// @return Success after all cached ranges are accepted, or the first receiver diagnostic.
        [[nodiscard]] core::Result<void> for_each_function_range(
            std::string_view owner_id,
            const std::function<core::Result<void>(std::string_view, std::string_view)>& accept) const {
            function_range_lookups_.fetch_add(1U, std::memory_order_relaxed);
            const auto found = function_ranges_.find(owner_id);
            if (found == function_ranges_.end())
                return {};
            for (const auto& range : found->second) {
                const auto accepted = accept(range.start_key, range.end_key);
                if (!accepted)
                    return accepted;
            }
            return {};
        }

        /// Snapshots bounded storage and concurrent hit counters for one aggregate telemetry record.
        /// @return Stable totals for this extraction after worker transformations complete.
        [[nodiscard]] Stats stats() const noexcept {
            return {function_symbols_.size(), function_symbol_bytes_, function_range_entries_, function_range_bytes_,
                    function_ranges_complete_, function_symbol_hits_.load(std::memory_order_relaxed),
                    function_symbol_misses_.load(std::memory_order_relaxed),
                    function_range_lookups_.load(std::memory_order_relaxed), function_parameter_owners_.size(),
                    function_parameter_owner_bytes_, function_parameter_owner_index_complete_,
                    function_parameter_empty_owner_skips_.load(std::memory_order_relaxed)};
        }

    private:
        /// One compact Ghidra address interval held for a function with one or more discontiguous body ranges.
        struct FunctionBodyRange final {
            /// Original start key kept until the shared decoder resolves its address space.
            std::string start_key;
            /// Original exclusive end key used by the normalized function model.
            std::string end_key;
        };

        /// Hashes owned IDs and borrowed source-key views identically for allocation-free worker lookups.
        struct TransparentStringHash final {
            using is_transparent = void;

            /// Computes the stable hash for one owned or borrowed source identifier.
            /// @param value Exact source identifier bytes.
            /// @return Hash used by function-symbol and range maps.
            [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
                return std::hash<std::string_view>{}(value);
            }
        };

        /// Compares source IDs without creating temporary owned strings on worker threads.
        struct TransparentStringEqual final {
            using is_transparent = void;

            /// Compares two source identifiers by exact byte content.
            /// @param left First identifier.
            /// @param right Second identifier.
            /// @return True when both identifiers are identical.
            [[nodiscard]] bool operator()(std::string_view left, std::string_view right) const noexcept {
                return left == right;
            }
        };

        /// Bounds hash-node overhead along with owned strings, not only serialized source payload bytes.
        static constexpr std::size_t cache_node_overhead_bytes{96U};
        /// Caches at most one saved FUNCTION symbol per planned large-binary function.
        static constexpr std::size_t maximum_function_symbol_cache_entries{200'000U};
        /// Caps duplicated function-symbol JSON to 128 MiB; uncached keys use the indexed SQLite fallback.
        static constexpr std::size_t maximum_function_symbol_cache_bytes{128U * 1024U * 1024U};
        /// Allows modestly fragmented functions while bounding all retained range rows.
        static constexpr std::size_t maximum_function_range_cache_entries{250'000U};
        /// Caps the complete owner-to-range lookup map independently at 32 MiB.
        static constexpr std::size_t maximum_function_range_cache_bytes{32U * 1024U * 1024U};
        /// Holds all thunk edges for the 200,000-function planning baseline within a separate 24 MiB budget.
        static constexpr std::size_t maximum_function_thunk_target_entries{200'000U};
        static constexpr std::size_t maximum_function_thunk_target_bytes{24U * 1024U * 1024U};
        /// Holds parameter-bearing function IDs for the planned 200,000-function scale without retaining row payloads.
        static constexpr std::size_t maximum_function_parameter_owner_entries{200'000U};
        /// Bounds the optional owner-only index; overflow disables it and preserves the exact SQLite query path.
        static constexpr std::size_t maximum_function_parameter_owner_bytes{24U * 1024U * 1024U};
        /// Partial symbol rows are safe to use because a cache miss falls back to SQLite.
        std::unordered_map<std::string, std::string, TransparentStringHash, TransparentStringEqual> function_symbols_;
        /// Range rows are usable only while every source row has been retained.
        std::unordered_map<std::string, std::vector<FunctionBodyRange>, TransparentStringHash,
                           TransparentStringEqual> function_ranges_;
        /// Complete bounded function-to-thunk target map; overflow disables it and keeps indexed SQLite fallback.
        std::unordered_map<std::string, std::uint64_t, TransparentStringHash, TransparentStringEqual>
            function_thunk_targets_;
        /// Complete set of functions with at least one saved parameter for skipping empty disk-index scans.
        std::unordered_set<std::string, TransparentStringHash, TransparentStringEqual> function_parameter_owners_;
        /// Approximate bytes owned by the function symbol map.
        std::size_t function_symbol_bytes_{};
        /// Approximate bytes owned by the body-range map.
        std::size_t function_range_bytes_{};
        /// Approximate key, value, and hash-node bytes owned by the thunk target map.
        std::size_t function_thunk_target_bytes_{};
        /// Number of individual body-range rows retained.
        std::size_t function_range_entries_{};
        /// Approximate node/key bytes retained by the owner-only parameter index.
        std::size_t function_parameter_owner_bytes_{};
        /// Becomes false if the complete range map exceeds its explicit budget.
        bool function_ranges_complete_{true};
        /// False after thunk-map overflow or an invalid link so absent IDs cannot be mistaken for non-thunks.
        bool function_thunk_targets_complete_{true};
        /// False after owner-index overflow so an absent ID can never be mistaken for a parameterless function.
        bool function_parameter_owner_index_complete_{true};
        /// Concurrent counters are atomic because isolated worker readers share this immutable cache.
        mutable std::atomic_uint64_t function_symbol_hits_{};
        /// Concurrent fallbacks are aggregated rather than logged from the hot loop.
        mutable std::atomic_uint64_t function_symbol_misses_{};
        /// Concurrent complete range-cache lookups are reported once per function-import stage.
        mutable std::atomic_uint64_t function_range_lookups_{};
        /// Aggregate number of safely skipped SQLite seeks for functions without PARAMETER symbols.
        mutable std::atomic_uint64_t function_parameter_empty_owner_skips_{};
    };

    /// Stages source rows and derived joins in a private disk-backed SQLite index so entity counts do not dictate RAM use.
    /// The index is scoped to one synchronous extraction and removes its unique temporary directory at teardown.
    class SourceRecordIndex final {
    public:
        /// Captures bounded resolver-cache hit counts so migration traces can show whether repeated joins were avoided.
        ///
        /// These counters describe only lookups made by the current extraction and do not include per-row telemetry.
        struct ResolverCacheStats final {
            /// Number of namespace-path lookups served from the in-memory cache.
            std::uint64_t namespace_path_hits{};
            /// Number of namespace-path lookups resolved through the disk-backed source index.
            std::uint64_t namespace_path_misses{};
            /// Number of category-path lookups served from the in-memory cache.
            std::uint64_t category_path_hits{};
            /// Number of category-path lookups resolved through the disk-backed source index.
            std::uint64_t category_path_misses{};
            /// Number of canonical datatype identity lookups served from the in-memory cache.
            std::uint64_t type_identity_hits{};
            /// Number of canonical datatype identity lookups resolved through the disk-backed source index.
            std::uint64_t type_identity_misses{};
            /// Number of defined-data display-name lookups served from the in-memory cache.
            std::uint64_t source_type_name_hits{};
            /// Number of defined-data display-name lookups resolved through datatype tables.
            std::uint64_t source_type_name_misses{};
            /// Number of implicit receiver pointer lookups served from the in-memory cache.
            std::uint64_t receiver_type_hits{};
            /// Number of implicit receiver pointer lookups resolved through datatype table scans.
            std::uint64_t receiver_type_misses{};
        };

        /// Captures the bounded memory-range cache activity used while materializing Ghidra strings.
        struct MemoryRangeCacheStats final {
            /// String lookups served from the currently retained initialized range.
            std::uint64_t hits{};
            /// String lookups that had to load their initialized range from the staged SQLite database.
            std::uint64_t misses{};
            /// Largest range retained in the cache during this extraction, in bytes.
            std::uint64_t peak_bytes{};
            /// Instruction rows served from the fixed-size current-memory window.
            std::uint64_t instruction_window_hits{};
            /// Instruction rows that loaded a new fixed-size memory window from the staged SQLite index.
            std::uint64_t instruction_window_misses{};
            /// Largest instruction-memory window retained by the source index.
            std::uint64_t instruction_window_peak_bytes{};
        };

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

        /// Opens an isolated read-only view so independent function workers never serialize on the index owner's
        /// SQLite connection or reuse its mutable prepared statements and bounded caches.
        /// @return Worker-local indexed reader, or a storage diagnostic if the committed source index cannot reopen.
        [[nodiscard]] core::Result<SourceRecordIndex> create_reader() const {
            if (write_transaction_open_ || !source_indexes_created_ || directory_.empty())
                return std::unexpected(storage_error(
                    "A parallel GZF source reader requires a committed, indexed staging database", database_));
            const auto database_path = directory_ / "source-rows.sqlite";
            sqlite3* database{};
            const auto opened = sqlite3_open_v2(database_path.string().c_str(), &database,
                                                SQLITE_OPEN_READONLY | SQLITE_OPEN_NOMUTEX, nullptr);
            if (opened != SQLITE_OK) {
                const auto error = storage_error("Unable to open a parallel GZF source reader", database);
                if (database != nullptr)
                    static_cast<void>(sqlite3_close_v2(database));
                return std::unexpected(error);
            }
            SourceRecordIndex reader{directory_, database, false, true, function_metadata_cache_};
            const auto configured = reader.execute(
                "PRAGMA query_only=ON; PRAGMA cache_size=-8192; PRAGMA mmap_size=0; PRAGMA temp_store=FILE;");
            if (!configured)
                return std::unexpected(configured.error());
            return reader;
        }

        /// Closes and removes the private staging directory after extraction or failure.
        ~SourceRecordIndex() {
            finalize_statements();
            if (database_ != nullptr)
                static_cast<void>(sqlite3_close_v2(database_));
            if (owns_directory_ && !directory_.empty()) {
                std::error_code ignored;
                std::filesystem::remove_all(directory_, ignored);
            }
        }

        /// Transfers sole ownership of the SQLite handle and its cleanup directory.
        /// @param other Index whose resources are moved into this value.
        SourceRecordIndex(SourceRecordIndex&& other) noexcept
            : directory_(std::move(other.directory_)), database_(std::exchange(other.database_, nullptr)),
              owns_directory_(std::exchange(other.owns_directory_, false)),
              worker_reader_(std::exchange(other.worker_reader_, false)),
              write_transaction_open_(std::exchange(other.write_transaction_open_, false)),
              source_indexes_created_(std::exchange(other.source_indexes_created_, false)),
              source_row_insert_(std::exchange(other.source_row_insert_, nullptr)),
              namespace_inference_candidate_insert_(std::exchange(other.namespace_inference_candidate_insert_, nullptr)),
              namespace_inference_namespace_path_insert_(
                  std::exchange(other.namespace_inference_namespace_path_insert_, nullptr)),
              namespace_inference_candidates_scan_(std::exchange(other.namespace_inference_candidates_scan_, nullptr)),
              nested_composite_owner_insert_(std::exchange(other.nested_composite_owner_insert_, nullptr)),
              nested_composite_owner_scan_(std::exchange(other.nested_composite_owner_scan_, nullptr)),
              namespace_inference_data_address_lookup_(
                  std::exchange(other.namespace_inference_data_address_lookup_, nullptr)),
              named_data_symbol_address_insert_(std::exchange(other.named_data_symbol_address_insert_, nullptr)),
              named_data_symbol_lookup_(std::exchange(other.named_data_symbol_lookup_, nullptr)),
              import_iat_slot_insert_(std::exchange(other.import_iat_slot_insert_, nullptr)),
              import_iat_symbol_insert_(std::exchange(other.import_iat_symbol_insert_, nullptr)),
              external_iat_mapping_insert_(std::exchange(other.external_iat_mapping_insert_, nullptr)),
              external_iat_mapping_lookup_(std::exchange(other.external_iat_mapping_lookup_, nullptr)),
              named_symbol_data_type_insert_(std::exchange(other.named_symbol_data_type_insert_, nullptr)),
              named_symbol_data_type_lookup_(std::exchange(other.named_symbol_data_type_lookup_, nullptr)),
              function_range_insert_(std::exchange(other.function_range_insert_, nullptr)),
              source_scan_(std::exchange(other.source_scan_, nullptr)),
              nested_source_scan_(std::exchange(other.nested_source_scan_, nullptr)),
              receiver_class_insert_(std::exchange(other.receiver_class_insert_, nullptr)),
              receiver_pointer_insert_(std::exchange(other.receiver_pointer_insert_, nullptr)),
              receiver_class_lookup_(std::exchange(other.receiver_class_lookup_, nullptr)),
              receiver_pointer_lookup_(std::exchange(other.receiver_pointer_lookup_, nullptr)),
              source_lookup_(std::exchange(other.source_lookup_, nullptr)),
              distinct_source_key_count_(std::exchange(other.distinct_source_key_count_, nullptr)),
              related_scan_(std::exchange(other.related_scan_, nullptr)),
              function_parameter_scan_(std::exchange(other.function_parameter_scan_, nullptr)),
              function_range_scan_(std::exchange(other.function_range_scan_, nullptr)),
              file_bytes_insert_(std::exchange(other.file_bytes_insert_, nullptr)),
              file_bytes_lookup_(std::exchange(other.file_bytes_lookup_, nullptr)),
              file_bytes_slice_(std::exchange(other.file_bytes_slice_, nullptr)),
              memory_range_insert_(std::exchange(other.memory_range_insert_, nullptr)),
              memory_range_lookup_(std::exchange(other.memory_range_lookup_, nullptr)),
              instruction_memory_range_lookup_(std::exchange(other.instruction_memory_range_lookup_, nullptr)),
              instruction_memory_window_slice_(std::exchange(other.instruction_memory_window_slice_, nullptr)),
              memory_range_cache_bytes_(std::move(other.memory_range_cache_bytes_)),
              memory_range_cache_start_address_(std::exchange(other.memory_range_cache_start_address_, 0U)),
              memory_range_cache_hits_(std::exchange(other.memory_range_cache_hits_, 0U)),
              memory_range_cache_misses_(std::exchange(other.memory_range_cache_misses_, 0U)),
              memory_range_cache_peak_bytes_(std::exchange(other.memory_range_cache_peak_bytes_, 0U)),
              instruction_memory_window_bytes_(std::move(other.instruction_memory_window_bytes_)),
              instruction_memory_window_start_address_(
                  std::exchange(other.instruction_memory_window_start_address_, 0U)),
              instruction_memory_window_hits_(std::exchange(other.instruction_memory_window_hits_, 0U)),
              instruction_memory_window_misses_(std::exchange(other.instruction_memory_window_misses_, 0U)),
              instruction_memory_window_peak_bytes_(
                  std::exchange(other.instruction_memory_window_peak_bytes_, 0U)),
              function_metadata_cache_(std::move(other.function_metadata_cache_)),
              namespace_path_cache_(std::move(other.namespace_path_cache_)),
              category_path_cache_(std::move(other.category_path_cache_)),
              type_identity_cache_(std::move(other.type_identity_cache_)),
              source_type_name_cache_(std::move(other.source_type_name_cache_)),
              receiver_type_cache_(std::move(other.receiver_type_cache_)),
              resolver_cache_stats_(other.resolver_cache_stats_),
              resolver_cache_entries_(std::exchange(other.resolver_cache_entries_, 0U)),
              function_parameter_rows_staged_(std::exchange(other.function_parameter_rows_staged_, 0U)),
              namespace_inference_candidate_observations_(
                  std::exchange(other.namespace_inference_candidate_observations_, 0U)),
              namespace_inference_namespace_nodes_(std::exchange(other.namespace_inference_namespace_nodes_, 0U)) {
            other.directory_.clear();
        }

        /// Prevents copied owners from closing or deleting the same temporary index.
        SourceRecordIndex(const SourceRecordIndex&) = delete;

        /// Prevents copied owners from closing or deleting the same temporary index.
        SourceRecordIndex& operator=(const SourceRecordIndex&) = delete;

        /// Prevents assigning over an open index whose transaction and cleanup ownership must stay explicit.
        SourceRecordIndex& operator=(SourceRecordIndex&&) = delete;

        /// Retrieves one cached namespace path and records whether SQLite resolution was avoided.
        /// @param namespace_id Ghidra Symbol ID naming the namespace; zero is the global namespace.
        /// @return Cached path, including an empty path, or no value when this ID has not been resolved.
        [[nodiscard]] std::optional<std::string> cached_namespace_path(std::uint64_t namespace_id) {
            const auto found = namespace_path_cache_.find(namespace_id);
            if (found == namespace_path_cache_.end()) {
                ++resolver_cache_stats_.namespace_path_misses;
                return std::nullopt;
            }
            ++resolver_cache_stats_.namespace_path_hits;
            return found->second;
        }

        /// Retains one resolved namespace path while the per-extraction cache remains within its memory cap.
        /// @param namespace_id Ghidra Symbol ID naming the namespace.
        /// @param path Fully qualified namespace spelling, empty for global or unusable namespaces.
        void cache_namespace_path(std::uint64_t namespace_id, std::string path) {
            if (resolver_cache_entries_ < resolver_cache_limit() &&
                namespace_path_cache_.try_emplace(namespace_id, std::move(path)).second)
                ++resolver_cache_entries_;
        }

        /// Retrieves one cached category path and records whether SQLite resolution was avoided.
        /// @param category_id Ghidra category ID; zero denotes the global category.
        /// @return Cached path, including an empty path, or no value when this ID has not been resolved.
        [[nodiscard]] std::optional<std::string> cached_category_path(std::uint64_t category_id) {
            const auto found = category_path_cache_.find(category_id);
            if (found == category_path_cache_.end()) {
                ++resolver_cache_stats_.category_path_misses;
                return std::nullopt;
            }
            ++resolver_cache_stats_.category_path_hits;
            return found->second;
        }

        /// Retains one resolved category path while the per-extraction cache remains within its memory cap.
        /// @param category_id Ghidra category ID.
        /// @param path Normalized source category path, empty for the global or unusable category.
        void cache_category_path(std::uint64_t category_id, std::string path) {
            if (resolver_cache_entries_ < resolver_cache_limit() &&
                category_path_cache_.try_emplace(category_id, std::move(path)).second)
                ++resolver_cache_entries_;
        }

        /// Retrieves one canonical datatype identity and records whether source-table probes were avoided.
        /// @param type_id Ghidra datatype ID from a source relationship.
        /// @return Stable canonical identity, or no value when this ID has not been resolved.
        [[nodiscard]] std::optional<std::string> cached_type_identity(std::uint64_t type_id) {
            const auto found = type_identity_cache_.find(type_id);
            if (found == type_identity_cache_.end()) {
                ++resolver_cache_stats_.type_identity_misses;
                return std::nullopt;
            }
            ++resolver_cache_stats_.type_identity_hits;
            return found->second;
        }

        /// Retains one canonical datatype identity in its independent bounded cache.
        /// @param type_id Ghidra datatype ID from a source relationship.
        /// @param identity Stable common identity, including the special ReCode void identity when applicable.
        void cache_type_identity(std::uint64_t type_id, std::string identity) {
            // Data rows repeat type IDs after function extraction; path-cache saturation must not turn each into
            // several disk-backed datatype probes during the high-volume Data table pass.
            if (type_identity_cache_.size() < type_lookup_cache_limit())
                type_identity_cache_.try_emplace(type_id, std::move(identity));
        }

        /// Retrieves a defined-data type name, including a cached absence, without probing datatype tables again.
        /// @param type_id Ghidra datatype ID stored on one defined-data row.
        /// @param result Receives the saved name or an empty optional for an unresolved/unnamed type.
        /// @return True when this ID already has a cache entry; false when table lookup is required.
        [[nodiscard]] bool cached_source_type_name(
            std::uint64_t type_id, std::optional<std::string>& result) {
            const auto found = source_type_name_cache_.find(type_id);
            if (found == source_type_name_cache_.end()) {
                ++resolver_cache_stats_.source_type_name_misses;
                return false;
            }
            ++resolver_cache_stats_.source_type_name_hits;
            result = found->second;
            return true;
        }

        /// Retains a defined-data type name or absence in its independent bounded cache.
        /// @param type_id Ghidra datatype ID stored on one defined-data row.
        /// @param name Saved source display name, or empty when no usable source name exists.
        void cache_source_type_name(std::uint64_t type_id, std::optional<std::string> name) {
            if ((!name || name->size() <= maximum_cached_type_name_bytes) &&
                source_type_name_cache_.size() < type_lookup_cache_limit())
                source_type_name_cache_.try_emplace(type_id, std::move(name));
        }

        /// Retrieves a cached optional implicit receiver pointer, distinguishing a cached miss from an uncached key.
        /// @param namespace_path Qualified function namespace used as the receiver-class lookup key.
        /// @param result Receives a pointer type ID or an empty optional for a cached absence/ambiguity.
        /// @return True when the key was cached; false when the caller must inspect datatype rows.
        [[nodiscard]] bool cached_receiver_type(
            std::string_view namespace_path, std::optional<std::string>& result) {
            const auto found = receiver_type_cache_.find(std::string{namespace_path});
            if (found == receiver_type_cache_.end()) {
                ++resolver_cache_stats_.receiver_type_misses;
                return false;
            }
            ++resolver_cache_stats_.receiver_type_hits;
            result = found->second;
            return true;
        }

        /// Retains a resolved or absent implicit receiver pointer while the cache remains within its memory cap.
        /// @param namespace_path Qualified function namespace used as the receiver-class lookup key.
        /// @param result Pointer datatype ID, or empty when no unique class/pointer pair exists.
        void cache_receiver_type(std::string namespace_path, std::optional<std::string> result) {
            if (resolver_cache_entries_ < resolver_cache_limit() &&
                receiver_type_cache_.try_emplace(std::move(namespace_path), std::move(result)).second)
                ++resolver_cache_entries_;
        }

        /// Returns bounded resolver-cache telemetry for the completed extraction operation.
        /// @return Snapshot of cache lookup hit/miss counters.
        [[nodiscard]] ResolverCacheStats resolver_cache_stats() const { return resolver_cache_stats_; }

        /// Returns cache activity for repeated strings stored in the same initialized memory range.
        /// @return Lookup hits, misses, and the largest range retained during this extraction.
        [[nodiscard]] MemoryRangeCacheStats memory_range_cache_stats() const noexcept {
            return {memory_range_cache_hits_, memory_range_cache_misses_, memory_range_cache_peak_bytes_,
                    instruction_memory_window_hits_, instruction_memory_window_misses_,
                    instruction_memory_window_peak_bytes_};
        }

        /// Returns aggregate function metadata cache counters shared by this connection and all worker readers.
        /// @return Bounded entry/byte totals and concurrent cache-hit statistics.
        [[nodiscard]] FunctionMetadataCache::Stats function_metadata_cache_stats() const noexcept {
            return function_metadata_cache_ ? function_metadata_cache_->stats() : FunctionMetadataCache::Stats{};
        }

        /// Looks up saved FUNCTION symbol fields without probing the all-symbol SQLite source table.
        /// @param source_key Function Data primary key matching the saved function Symbol ID.
        /// @return Borrowed immutable JSON fields, or null when this ID exceeded the cache budget.
        [[nodiscard]] const std::string* cached_function_symbol_fields(std::string_view source_key) const {
            return function_metadata_cache_ ? function_metadata_cache_->find_function_symbol(source_key) : nullptr;
        }

        /// Returns a complete-index answer for a parameter-owner query or leaves the SQLite indexed scan necessary.
        /// @param owner_id Decimal function Symbol ID from the Function Data row.
        /// @return Whether the function has parameter children, or empty if the bounded index overflowed.
        [[nodiscard]] std::optional<bool> cached_function_has_parameters(std::string_view owner_id) const {
            return function_metadata_cache_ ? function_metadata_cache_->cached_function_has_parameters(owner_id)
                                            : std::nullopt;
        }

        /// Checks whether every saved Thunk Functions row fits in the shared bounded function metadata cache.
        /// @return True when an absent function key proves it is not a thunk; false requires indexed fallback.
        [[nodiscard]] bool function_thunk_targets_complete() const noexcept {
            return function_metadata_cache_ && function_metadata_cache_->function_thunk_targets_complete();
        }

        /// Returns a saved thunk's linked function ID from the shared bounded cache without a SQLite lookup.
        /// @param function_id Decimal primary key shared with the Function Data table.
        /// @return Linked Function Data/Symbols key, or empty when this function is not a saved thunk.
        [[nodiscard]] std::optional<std::uint64_t> cached_function_thunk_target(
            std::string_view function_id) const {
            return function_metadata_cache_ ? function_metadata_cache_->cached_function_thunk_target(function_id)
                                            : std::nullopt;
        }

        /// Inserts one decoded source row while preserving its table traversal order on disk.
        /// @param table_name Persisted primary-table name from the validated MasterTable catalog.
        /// @param row One callback-delivered source row; its fields are copied into the disk index.
        /// @return Success after the row is staged, or a validation, SQLite, or disk-space diagnostic.
        [[nodiscard]] core::Result<void> insert_record(
            std::string_view table_name, const GzfDatabaseRecord& row) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF source row index is no longer writable"));
            constexpr std::string_view sql{
                "INSERT INTO source_rows(table_name,source_key,fields_json,parent_id,record_type) VALUES(?,?,?,?,?);"};
            if (!prepare_cached(source_row_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF source row write", database_));
            reset_statement(source_row_insert_);
            const std::string_view parent_field = table_name == "Component Data Types" ? "Parent" :
                                                  table_name == "Enumeration Values" ? "Enum ID" :
                                                  table_name == "Function Parameters" ? "Parent ID" :
                                                  table_name == "Symbols" ? "Namespace" : "";
            const auto parent_value = parent_field.empty() ? Json{} : field_value(row.fields_json, parent_field);
            // Preserve the complete source row while indexing only Ghidra PARAMETER symbols for function signatures.
            const auto symbol_type_value = table_name == "Symbols"
                                               ? unsigned_value(field_value(row.fields_json, "Symbol Type"))
                                               : std::nullopt;
            std::string parent_id;
            if (parent_value.is_string())
                parent_id = parent_value.get<std::string>();
            else if (const auto numeric_parent = unsigned_value(parent_value); numeric_parent)
                parent_id = std::to_string(*numeric_parent);
            const auto symbol_type = symbol_type_value &&
                                             *symbol_type_value <= static_cast<std::uint64_t>(
                                                                      std::numeric_limits<std::int64_t>::max())
                                         ? std::optional<std::int64_t>{static_cast<std::int64_t>(*symbol_type_value)}
                                         : std::nullopt;
            const auto symbol_type_bound = symbol_type
                                               ? sqlite3_bind_int64(source_row_insert_, 5, *symbol_type)
                                               : sqlite3_bind_null(source_row_insert_, 5);
            const auto bound = bind_text(source_row_insert_, 1, table_name) &&
                               bind_text(source_row_insert_, 2, row.key) &&
                               bind_text(source_row_insert_, 3, row.fields_json) &&
                               bind_text(source_row_insert_, 4, parent_id) && symbol_type_bound == SQLITE_OK;
            const auto step = bound ? sqlite3_step(source_row_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to stage a GZF source row", database_);
                reset_statement(source_row_insert_);
                return std::unexpected(error);
            }
            if (symbol_type && static_cast<std::uint64_t>(*symbol_type) == ghidra_parameter_symbol_type)
                ++function_parameter_rows_staged_;
            if (symbol_type && static_cast<std::uint64_t>(*symbol_type) == ghidra_function_symbol_type &&
                function_metadata_cache_)
                function_metadata_cache_->retain_function_symbol(row.key, row.fields_json);
            if (symbol_type && static_cast<std::uint64_t>(*symbol_type) == ghidra_parameter_symbol_type &&
                function_metadata_cache_)
                function_metadata_cache_->retain_function_parameter_owner(parent_id);
            if (table_name == "Thunk Functions" && function_metadata_cache_) {
                const auto target_id = unsigned_value(field_value(row.fields_json, "Linked Function ID"));
                const auto valid_target = target_id && *target_id != std::numeric_limits<std::uint64_t>::max()
                                              ? target_id
                                              : std::optional<std::uint64_t>{};
                function_metadata_cache_->retain_function_thunk_target(row.key, valid_target);
            }
            if (table_name == "Symbols" && symbol_type &&
                (*symbol_type == 0 || *symbol_type == 8)) {
                const auto name = field_value(row.fields_json, "Name");
                const auto address = unsigned_value(field_value(row.fields_json, "Address"));
                if (name.is_string() && !name.get<std::string>().empty() && address) {
                    const auto signed_address = std::bit_cast<std::int64_t>(*address);
                    if (const auto inserted = insert_named_data_symbol_address(std::to_string(signed_address));
                        !inserted) {
                        reset_statement(source_row_insert_);
                        return inserted;
                    }
                }
            }
            if (table_name == "Symbols") {
                const auto name = field_value(row.fields_json, "Name");
                const auto address = unsigned_value(field_value(row.fields_json, "Address"));
                if (name.is_string() && name.get_ref<const std::string&>().starts_with("__imp_") && address) {
                    if (const auto inserted = insert_import_iat_slot(std::to_string(*address)); !inserted) {
                        reset_statement(source_row_insert_);
                        return inserted;
                    }
                    if (const auto inserted = insert_import_iat_symbol(
                            name.get_ref<const std::string&>(), parent_id, std::to_string(*address)); !inserted) {
                        reset_statement(source_row_insert_);
                        return inserted;
                    }
                }
            }
            reset_statement(source_row_insert_);
            return {};
        }

        /// Stores an explicit IAT label address while the GZF Symbols table is staged.
        /// @param address_key Unsigned AddressMapDB key of a symbol named `__imp_*`.
        /// @return Success after the slot enters the disk-backed address index.
        [[nodiscard]] core::Result<void> insert_import_iat_slot(std::string_view address_key) {
            constexpr std::string_view sql{"INSERT OR IGNORE INTO import_iat_slots(address_key) VALUES(?);"};
            if (!prepare_cached(import_iat_slot_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF import IAT slot", database_));
            reset_statement(import_iat_slot_insert_);
            if (!bind_text(import_iat_slot_insert_, 1, address_key) ||
                sqlite3_step(import_iat_slot_insert_) != SQLITE_DONE) {
                const auto error = storage_error("Unable to index a GZF import IAT slot", database_);
                reset_statement(import_iat_slot_insert_);
                return std::unexpected(error);
            }
            reset_statement(import_iat_slot_insert_);
            return {};
        }

        /// Checks whether Ghidra already saved an explicit `__imp_*` label for one IAT address.
        [[nodiscard]] core::Result<bool> has_import_iat_slot(std::string_view address_key) {
            constexpr std::string_view sql{"SELECT 1 FROM import_iat_slots WHERE address_key=?;"};
            sqlite3_stmt* statement{};
            if (sqlite3_prepare_v2(database_, sql.data(), static_cast<int>(sql.size()), &statement, nullptr) != SQLITE_OK)
                return std::unexpected(storage_error("Unable to prepare a GZF import IAT lookup", database_));
            const bool bound = bind_text(statement, 1, address_key);
            const auto step = bound ? sqlite3_step(statement) : SQLITE_TOOBIG;
            sqlite3_finalize(statement);
            if (!bound)
                return std::unexpected(storage_error("A GZF import IAT lookup key exceeds SQLite limits"));
            if (step == SQLITE_ROW)
                return true;
            if (step == SQLITE_DONE)
                return false;
            return std::unexpected(storage_error("Unable to read a GZF import IAT lookup", database_));
        }

        /// Indexes an explicit GZF `__imp_*` symbol for imports whose FROM REFS relation was not serialized.
        [[nodiscard]] core::Result<void> insert_import_iat_symbol(
            std::string_view name, std::string_view namespace_id, std::string_view address_key) {
            constexpr std::string_view sql{
                "INSERT OR IGNORE INTO import_iat_symbols(name,namespace_id,address_key) VALUES(?,?,?);"};
            if (!prepare_cached(import_iat_symbol_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF import-symbol index write", database_));
            reset_statement(import_iat_symbol_insert_);
            if (!bind_text(import_iat_symbol_insert_, 1, name) ||
                !bind_text(import_iat_symbol_insert_, 2, namespace_id) ||
                !bind_text(import_iat_symbol_insert_, 3, address_key) ||
                sqlite3_step(import_iat_symbol_insert_) != SQLITE_DONE) {
                const auto error = storage_error("Unable to index a GZF import symbol", database_);
                reset_statement(import_iat_symbol_insert_);
                return std::unexpected(error);
            }
            reset_statement(import_iat_symbol_insert_);
            return {};
        }

        /// Begins disk-backed collection of external-address to IAT-slot links from FROM REFS.
        [[nodiscard]] core::Result<void> begin_external_iat_mapping_writes() {
            if (write_transaction_open_ || !source_indexes_created_)
                return std::unexpected(storage_error(
                    "GZF import IAT mappings require a committed source-row index", database_));
            const auto begun = execute("BEGIN IMMEDIATE;");
            if (!begun)
                return begun;
            write_transaction_open_ = true;
            return {};
        }

        /// Adds one external target to the IAT slot that references it, ignoring unrelated references.
        /// @param external_key AddressMapDB key of the external reference target.
        /// @param source_key AddressMapDB key of the source slot.
        /// @return Success after a Ghidra IAT data reference is indexed, or a SQLite diagnostic.
        [[nodiscard]] core::Result<void> insert_external_iat_mapping(
            std::string_view external_key, std::string_view source_key) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("GZF import IAT mapping index is not writable", database_));
            constexpr std::string_view sql{
                "INSERT OR IGNORE INTO external_iat_mappings(external_key,iat_key) VALUES(?,?);"};
            if (!prepare_cached(external_iat_mapping_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF external IAT mapping", database_));
            reset_statement(external_iat_mapping_insert_);
            if (!bind_text(external_iat_mapping_insert_, 1, external_key) ||
                !bind_text(external_iat_mapping_insert_, 2, source_key) ||
                sqlite3_step(external_iat_mapping_insert_) != SQLITE_DONE) {
                const auto error = storage_error("Unable to store a GZF external IAT mapping", database_);
                reset_statement(external_iat_mapping_insert_);
                return std::unexpected(error);
            }
            reset_statement(external_iat_mapping_insert_);
            return {};
        }

        /// Commits IAT links before Function Data rows are transformed by the bounded worker pool.
        [[nodiscard]] core::Result<void> finish_external_iat_mapping_writes() {
            if (!write_transaction_open_)
                return {};
            const auto committed = execute("COMMIT;");
            if (!committed)
                return committed;
            write_transaction_open_ = false;
            return {};
        }

        /// Resolves one imported external address to its Ghidra IAT data-reference source address.
        /// @param external_key Unsigned AddressMapDB key carried by Function Data's primary symbol.
        /// @return IAT address key, or no value when this external function has no known IAT reference.
        [[nodiscard]] core::Result<std::optional<std::string>> external_iat_address(
            std::string_view external_key, std::string_view function_name = {},
            std::string_view namespace_id = {}) {
            constexpr std::string_view sql{"SELECT iat_key FROM external_iat_mappings WHERE external_key=?;"};
            if (!prepare_cached(external_iat_mapping_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF external IAT lookup", database_));
            reset_statement(external_iat_mapping_lookup_);
            if (!bind_text(external_iat_mapping_lookup_, 1, external_key)) {
                reset_statement(external_iat_mapping_lookup_);
                return std::unexpected(storage_error("A GZF external IAT lookup key is too large"));
            }
            const auto step = sqlite3_step(external_iat_mapping_lookup_);
            if (step == SQLITE_DONE) {
                reset_statement(external_iat_mapping_lookup_);
                if (function_name.empty())
                    return std::optional<std::string>{};
                constexpr std::string_view symbol_sql{
                    "SELECT address_key FROM import_iat_symbols WHERE name=? "
                    "ORDER BY CASE WHEN namespace_id=? THEN 0 ELSE 1 END,address_key LIMIT 1;"};
                sqlite3_stmt* symbol_statement{};
                if (sqlite3_prepare_v2(database_, symbol_sql.data(), static_cast<int>(symbol_sql.size()),
                                       &symbol_statement, nullptr) != SQLITE_OK)
                    return std::unexpected(storage_error("Unable to prepare a GZF import-symbol lookup", database_));
                const std::string import_name{"__imp_" + std::string{function_name}};
                const bool bound = bind_text(symbol_statement, 1, import_name) &&
                                   bind_text(symbol_statement, 2, namespace_id);
                const auto symbol_step = bound ? sqlite3_step(symbol_statement) : SQLITE_TOOBIG;
                std::optional<std::string> address;
                if (symbol_step == SQLITE_ROW)
                    address = column_text(symbol_statement, 0);
                sqlite3_finalize(symbol_statement);
                if (!bound)
                    return std::unexpected(storage_error("A GZF import-symbol lookup key exceeds SQLite limits"));
                if (symbol_step != SQLITE_ROW && symbol_step != SQLITE_DONE)
                    return std::unexpected(storage_error("Unable to read a GZF import-symbol mapping", database_));
                if (symbol_step == SQLITE_ROW && !address)
                    return std::unexpected(storage_error("A GZF import symbol has no IAT address"));
                return address;
            }
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to read a GZF external IAT mapping", database_);
                reset_statement(external_iat_mapping_lookup_);
                return std::unexpected(error);
            }
            const auto address = column_text(external_iat_mapping_lookup_, 0);
            reset_statement(external_iat_mapping_lookup_);
            if (!address)
                return std::unexpected(storage_error("A GZF external IAT mapping has no slot address"));
            return std::optional<std::string>{*address};
        }

        /// Marks only named LABEL and GLOBAL_VAR addresses for a later bounded Data-row join.
        /// @param address_key Signed decimal primary-key spelling used by Ghidra's Data table.
        /// @return Success when the address was indexed on disk, or a SQLite diagnostic.
        [[nodiscard]] core::Result<void> insert_named_data_symbol_address(std::string_view address_key) {
            constexpr std::string_view sql{
                "INSERT OR IGNORE INTO named_data_symbol_addresses(address_key) VALUES(?);"};
            if (!prepare_cached(named_data_symbol_address_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a named GZF data-symbol address", database_));
            reset_statement(named_data_symbol_address_insert_);
            if (!bind_text(named_data_symbol_address_insert_, 1, address_key) ||
                sqlite3_step(named_data_symbol_address_insert_) != SQLITE_DONE) {
                const auto error = storage_error("Unable to index a named GZF data-symbol address", database_);
                reset_statement(named_data_symbol_address_insert_);
                return std::unexpected(error);
            }
            reset_statement(named_data_symbol_address_insert_);
            return {};
        }

        /// Checks the disk-backed named-symbol index without retaining the complete global-symbol set in RAM.
        /// @param address_key Signed decimal Ghidra Data primary key.
        /// @return Whether a named LABEL or GLOBAL_VAR exists at this address, or a SQLite diagnostic.
        [[nodiscard]] core::Result<bool> has_named_data_symbol(std::string_view address_key) {
            constexpr std::string_view sql{
                "SELECT 1 FROM named_data_symbol_addresses WHERE address_key=?;"};
            if (!prepare_cached(named_data_symbol_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare a named GZF data-symbol lookup", database_));
            reset_statement(named_data_symbol_lookup_);
            if (!bind_text(named_data_symbol_lookup_, 1, address_key)) {
                reset_statement(named_data_symbol_lookup_);
                return std::unexpected(storage_error("A named GZF data-symbol address is too large"));
            }
            const auto step = sqlite3_step(named_data_symbol_lookup_);
            if (step == SQLITE_ROW) {
                reset_statement(named_data_symbol_lookup_);
                return true;
            }
            if (step == SQLITE_DONE) {
                reset_statement(named_data_symbol_lookup_);
                return false;
            }
            const auto error = storage_error("Unable to read the named GZF data-symbol index", database_);
            reset_statement(named_data_symbol_lookup_);
            return std::unexpected(error);
        }

        /// Begins an extraction-scoped write transaction for datatype associations found while streaming Data rows.
        /// @return Success when the transaction is open, or a staging-storage diagnostic.
        [[nodiscard]] core::Result<void> begin_symbol_data_type_writes() {
            if (write_transaction_open_)
                return std::unexpected(storage_error("A GZF source index write transaction is already active"));
            const auto started = execute("BEGIN IMMEDIATE;");
            if (!started)
                return started;
            write_transaction_open_ = true;
            return {};
        }

        /// Saves the canonical datatype identity for one named data symbol without staging all GZF Data rows.
        /// @param address_key Signed decimal Data-table primary key matching a named symbol address.
        /// @param type_identity Stable common datatype identity derived from the saved Ghidra Data row.
        /// @return Success after the indexed association is stored, or a SQLite diagnostic.
        [[nodiscard]] core::Result<void> insert_symbol_data_type(
            std::string_view address_key, std::string_view type_identity) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF symbol datatype association index is not writable"));
            constexpr std::string_view sql{
                "INSERT OR REPLACE INTO named_data_symbol_types(address_key,type_identity) VALUES(?,?);"};
            if (!prepare_cached(named_symbol_data_type_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF symbol datatype association", database_));
            reset_statement(named_symbol_data_type_insert_);
            if (!bind_text(named_symbol_data_type_insert_, 1, address_key) ||
                !bind_text(named_symbol_data_type_insert_, 2, type_identity) ||
                sqlite3_step(named_symbol_data_type_insert_) != SQLITE_DONE) {
                const auto error = storage_error("Unable to save a GZF symbol datatype association", database_);
                reset_statement(named_symbol_data_type_insert_);
                return std::unexpected(error);
            }
            reset_statement(named_symbol_data_type_insert_);
            return {};
        }

        /// Commits the small named-symbol datatype map after the single streaming Data pass completes.
        /// @return Success after the temporary association index is visible to the following Symbols stage.
        [[nodiscard]] core::Result<void> finish_symbol_data_type_writes() {
            if (!write_transaction_open_)
                return {};
            const auto committed = execute("COMMIT;");
            if (!committed)
                return committed;
            write_transaction_open_ = false;
            return {};
        }

        /// Reads the datatype identity captured for one named LABEL or GLOBAL_VAR.
        /// @param address_key Signed decimal Ghidra Data primary key.
        /// @return Canonical datatype identity, or an empty optional when the source row had no typed Data record.
        [[nodiscard]] core::Result<std::optional<std::string>> find_symbol_data_type(
            std::string_view address_key) {
            constexpr std::string_view sql{
                "SELECT type_identity FROM named_data_symbol_types WHERE address_key=?;"};
            if (!prepare_cached(named_symbol_data_type_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF symbol datatype lookup", database_));
            reset_statement(named_symbol_data_type_lookup_);
            if (!bind_text(named_symbol_data_type_lookup_, 1, address_key)) {
                reset_statement(named_symbol_data_type_lookup_);
                return std::unexpected(storage_error("A GZF symbol datatype lookup key is too large"));
            }
            const auto step = sqlite3_step(named_symbol_data_type_lookup_);
            if (step == SQLITE_DONE) {
                reset_statement(named_symbol_data_type_lookup_);
                return std::optional<std::string>{};
            }
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to read a GZF symbol datatype association", database_);
                reset_statement(named_symbol_data_type_lookup_);
                return std::unexpected(error);
            }
            const auto identity = column_text(named_symbol_data_type_lookup_, 0);
            reset_statement(named_symbol_data_type_lookup_);
            if (!identity)
                return std::unexpected(storage_error("A GZF symbol datatype identity is null"));
            return std::optional<std::string>{*identity};
        }

        /// Reports how many source rows qualified for the partial function-parameter index.
        /// @return Number of successfully staged Symbols rows with Ghidra type code 6.
        [[nodiscard]] std::uint64_t function_parameter_rows_staged() const noexcept {
            return function_parameter_rows_staged_;
        }

        /// Starts the temporary disk-backed frequency index after source rows and their lookup indexes are committed.
        /// @return Success when namespace candidate observations can be written.
        [[nodiscard]] core::Result<void> begin_entity_namespace_inference_writes() {
            if (write_transaction_open_ || !source_indexes_created_)
                return std::unexpected(storage_error(
                    "The GZF namespace-inference index requires a committed source-row index", database_));
            const auto begun = execute("BEGIN IMMEDIATE;");
            if (!begun)
                return begun;
            write_transaction_open_ = true;
            namespace_inference_candidate_observations_ = 0U;
            namespace_inference_namespace_nodes_ = 0U;
            // A saved Data row makes a LABEL an independent global variable. Resolve membership once through the
            // source-row index instead of scanning Data for each symbol during the frequency pass.
            constexpr std::string_view data_symbol_sql{
                "INSERT OR IGNORE INTO entity_namespace_inference_data_addresses(address_key) "
                "SELECT named.address_key FROM named_data_symbol_addresses AS named "
                "WHERE EXISTS (SELECT 1 FROM source_rows AS data "
                "WHERE data.table_name='Data' AND data.source_key=named.address_key);"};
            const auto indexed_data_symbols = execute(data_symbol_sql);
            if (!indexed_data_symbols)
                return indexed_data_symbols;
            return {};
        }

        /// Begins a compact owner-name index used to recognize generated composite member types.
        /// @return Success when owner rows may be staged, or a source-index state diagnostic.
        [[nodiscard]] core::Result<void> begin_nested_composite_owner_writes() {
            if (write_transaction_open_ || !source_indexes_created_)
                return std::unexpected(storage_error(
                    "The GZF nested-composite owner index requires a committed source-row index", database_));
            const auto begun = execute("BEGIN IMMEDIATE;");
            if (!begun)
                return begun;
            write_transaction_open_ = true;
            return {};
        }

        /// Adds one composite owner under its exact name and, when present, its Ghidra trailing-underscore alias.
        /// @param category_id Category containing the owner type.
        /// @param owner_name Original composite type name.
        /// @param source_key Primary key of the owner row in Composite Data Types.
        /// @return Success after both keys are staged, or the first SQLite diagnostic.
        [[nodiscard]] core::Result<void> insert_nested_composite_owner(
            std::uint64_t category_id, std::string_view owner_name, std::string_view source_key) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF nested-composite owner index is not writable", database_));
            const auto insert_name = [&](std::string_view indexed_name) -> core::Result<void> {
                constexpr std::string_view sql{
                    "INSERT INTO nested_composite_owners(category_id,owner_name,source_key) "
                    "VALUES(?,?,?) ON CONFLICT(owner_name,source_key,category_id) DO NOTHING;"};
                if (!prepare_cached(nested_composite_owner_insert_, sql))
                    return std::unexpected(storage_error(
                        "Unable to prepare a GZF nested-composite owner write", database_));
                reset_statement(nested_composite_owner_insert_);
                if (!bind_text(nested_composite_owner_insert_, 1, std::to_string(category_id)) ||
                    !bind_text(nested_composite_owner_insert_, 2, indexed_name) ||
                    !bind_text(nested_composite_owner_insert_, 3, source_key) ||
                    sqlite3_step(nested_composite_owner_insert_) != SQLITE_DONE) {
                    const auto error = storage_error("Unable to stage a GZF nested-composite owner", database_);
                    reset_statement(nested_composite_owner_insert_);
                    return std::unexpected(error);
                }
                reset_statement(nested_composite_owner_insert_);
                return {};
            };
            const auto exact = insert_name(owner_name);
            if (!exact || owner_name.empty() || owner_name.back() != '_')
                return exact;
            auto normalized = owner_name;
            while (!normalized.empty() && normalized.back() == '_')
                normalized.remove_suffix(1U);
            if (normalized.empty() || normalized == owner_name)
                return exact;
            return insert_name(normalized);
        }

        /// Commits the indexed composite owner names before nested component relationships are probed.
        /// @return Success after the owner B-tree is available to read.
        [[nodiscard]] core::Result<void> finish_nested_composite_owner_writes() {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF nested-composite owner index is not writable", database_));
            const auto committed = execute("COMMIT;");
            if (!committed)
                return committed;
            write_transaction_open_ = false;
            return {};
        }

        /// Visits candidate composite owners with the inferred source spelling.
        /// @param owner_name Raw source name preceding a generated `_u_N`, `_s_N`, or `_e_N` suffix.
        /// @param accept Receiver for the owner's category ID and primary key.
        /// @return Success after indexed candidates are consumed, or the first lookup/receiver diagnostic.
        [[nodiscard]] core::Result<void> for_each_nested_composite_owner(
            std::string_view owner_name,
            const std::function<core::Result<void>(std::uint64_t, std::string_view)>& accept) {
            constexpr std::string_view sql{
                "SELECT category_id,source_key FROM nested_composite_owners "
                "WHERE owner_name=? ORDER BY category_id,source_key;"};
            if (!prepare_cached(nested_composite_owner_scan_, sql))
                return std::unexpected(storage_error(
                    "Unable to prepare a GZF nested-composite owner scan", database_));
            reset_statement(nested_composite_owner_scan_);
            if (!bind_text(nested_composite_owner_scan_, 1, owner_name)) {
                reset_statement(nested_composite_owner_scan_);
                return std::unexpected(storage_error("A GZF nested-composite owner name exceeds SQLite's supported size"));
            }
            int step{};
            while ((step = sqlite3_step(nested_composite_owner_scan_)) == SQLITE_ROW) {
                const auto category_id_text = column_text(nested_composite_owner_scan_, 0);
                const auto source_key = column_text(nested_composite_owner_scan_, 1);
                if (!category_id_text || !source_key || source_key->empty()) {
                    reset_statement(nested_composite_owner_scan_);
                    return std::unexpected(storage_error("A GZF nested-composite owner row is malformed"));
                }
                std::uint64_t category_id{};
                const auto [category_end, category_error] = std::from_chars(
                    category_id_text->data(), category_id_text->data() + category_id_text->size(), category_id);
                if (category_error != std::errc{} || category_end != category_id_text->data() + category_id_text->size()) {
                    reset_statement(nested_composite_owner_scan_);
                    return std::unexpected(storage_error("A GZF nested-composite owner category ID is invalid"));
                }
                const auto accepted = accept(category_id, *source_key);
                if (!accepted) {
                    reset_statement(nested_composite_owner_scan_);
                    return accepted;
                }
            }
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to scan GZF nested-composite owners", database_);
                reset_statement(nested_composite_owner_scan_);
                return std::unexpected(error);
            }
            reset_statement(nested_composite_owner_scan_);
            return {};
        }

        /// Adds one source-row type, function, global, or namespace observation to the temporary index.
        /// @param name Original unqualified entity or namespace-component spelling.
        /// @param namespace_name Existing source namespace or category path.
        /// @param namespace_entity True when `name` itself is an existing namespace node.
        /// @param namespace_path_contains_namespace_nodes True for datatype category paths whose nodes are namespaces.
        /// @return Success after candidate and namespace-path rows are staged.
        [[nodiscard]] core::Result<void> record_entity_namespace_inference_observation(
            std::string_view name, std::string_view namespace_name, bool namespace_entity = false,
            bool namespace_path_contains_namespace_nodes = false) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF namespace-inference index is not writable", database_));
            if (namespace_entity) {
                return record_entity_namespace_node(name, namespace_name);
            }
            if (namespace_path_contains_namespace_nodes) {
                const auto indexed_path = record_entity_namespace_path(namespace_name);
                if (!indexed_path)
                    return indexed_path;
            }
            const auto candidates = core::EntityNamespaceInferencePlan::candidate_prefixes(
                {name, namespace_name, namespace_entity});
            for (std::size_t index{}; index < candidates.count; ++index) {
                const auto inserted = increment_entity_namespace_candidate(candidates.values[index]);
                if (!inserted)
                    return inserted;
            }
            return {};
        }

        /// Finalizes the temporary frequency table and returns only prefixes meeting the shared support threshold.
        /// @return Deterministic shared plan with qualifying prefixes, or a temporary-storage diagnostic.
        [[nodiscard]] core::Result<core::EntityNamespaceInferencePlan> finish_entity_namespace_inference_writes() {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF namespace-inference index is not writable", database_));
            const auto committed = execute("COMMIT;");
            if (!committed)
                return std::unexpected(committed.error());
            write_transaction_open_ = false;
            constexpr std::string_view sql{
                "SELECT candidate FROM entity_namespace_inference_candidates "
                "WHERE support_count>=? ORDER BY candidate;"};
            if (!prepare_cached(namespace_inference_candidates_scan_, sql))
                return std::unexpected(storage_error(
                    "Unable to prepare the GZF namespace-inference frequency scan", database_));
            reset_statement(namespace_inference_candidates_scan_);
            const auto threshold_bound = sqlite3_bind_int64(
                namespace_inference_candidates_scan_, 1,
                static_cast<sqlite3_int64>(core::entity_namespace_inference_minimum_support));
            if (threshold_bound != SQLITE_OK)
                return std::unexpected(storage_error(
                    "Unable to bind the GZF namespace-inference support threshold", database_));
            std::vector<std::string> supported_prefixes;
            while (true) {
                const auto step = sqlite3_step(namespace_inference_candidates_scan_);
                if (step == SQLITE_DONE)
                    break;
                if (step != SQLITE_ROW) {
                    const auto error = storage_error(
                        "Unable to read GZF namespace-inference prefix frequencies", database_);
                    reset_statement(namespace_inference_candidates_scan_);
                    return std::unexpected(error);
                }
                const auto candidate = column_text(namespace_inference_candidates_scan_, 0);
                if (candidate)
                    supported_prefixes.push_back(*candidate);
            }
            reset_statement(namespace_inference_candidates_scan_);
            return core::EntityNamespaceInferencePlan::from_supported_prefixes(supported_prefixes);
        }

        /// Reports candidate observations accumulated in the extraction-scoped prefix-frequency table.
        [[nodiscard]] std::uint64_t namespace_inference_candidate_observations() const noexcept {
            return namespace_inference_candidate_observations_;
        }

        /// Reports distinct existing namespace path nodes counted as namespace entities.
        [[nodiscard]] std::uint64_t namespace_inference_namespace_nodes() const noexcept {
            return namespace_inference_namespace_nodes_;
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
            if (function_metadata_cache_)
                function_metadata_cache_->retain_function_range(owner_id, start_key, end_key);
            reset_statement(function_range_insert_);
            return {};
        }

        /// Commits staged rows, then bulk-builds lookup indexes before source joins begin.
        /// @return Success after the staging transaction and indexes complete, or a SQLite/disk diagnostic.
        [[nodiscard]] core::Result<void> finish_writes() {
            if (!write_transaction_open_)
                return {};
            const auto committed = execute("COMMIT;");
            if (!committed)
                return committed;
            write_transaction_open_ = false;
            if (source_indexes_created_)
                return {};
            // Deferring secondary indexes avoids random B-tree maintenance for every source row; bulk index builds
            // keep disk-backed staging bounded while making the later per-function joins indexed and deterministic.
            const auto indexed = execute(
                "BEGIN IMMEDIATE;"
                "CREATE UNIQUE INDEX source_rows_by_key ON source_rows(table_name,source_key);"
                "CREATE INDEX source_rows_by_table ON source_rows(table_name,row_id);"
                "CREATE INDEX source_rows_by_parent ON source_rows(table_name,parent_id,row_id);"
                "CREATE INDEX source_rows_function_parameters ON source_rows(parent_id,row_id) "
                "WHERE table_name='Symbols' AND record_type=6;"
                "CREATE INDEX function_body_ranges_by_owner ON function_body_ranges(owner_id,row_id);"
                "COMMIT;");
            if (!indexed)
                return indexed;
            source_indexes_created_ = true;
            return {};
        }

        /// Starts one transaction that builds compact indexed receiver metadata from the staged source tables.
        /// @return Success when receiver rows may be inserted, or a source-index state diagnostic.
        [[nodiscard]] core::Result<void> begin_receiver_type_index_writes() {
            if (write_transaction_open_ || !source_indexes_created_)
                return std::unexpected(storage_error(
                    "The GZF receiver-type index requires a committed source-row index", database_));
            const auto begun = execute("BEGIN IMMEDIATE;");
            if (!begun)
                return begun;
            write_transaction_open_ = true;
            return {};
        }

        /// Adds one class datatype to the disk-backed receiver-resolution index.
        [[nodiscard]] core::Result<void> insert_receiver_class_type(
            std::string_view category_path, std::string_view class_name,
            std::uint64_t type_id, std::uint64_t category_id) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF receiver-type index is not writable", database_));
            constexpr std::string_view sql{
                "INSERT INTO receiver_class_types(category_path,class_name,type_id,category_id) VALUES(?,?,?,?);"};
            if (!prepare_cached(receiver_class_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF receiver class write", database_));
            reset_statement(receiver_class_insert_);
            const auto bound = bind_text(receiver_class_insert_, 1, category_path) &&
                               bind_text(receiver_class_insert_, 2, class_name) &&
                               bind_text(receiver_class_insert_, 3, std::to_string(type_id)) &&
                               bind_text(receiver_class_insert_, 4, std::to_string(category_id));
            const auto step = bound ? sqlite3_step(receiver_class_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to stage a GZF receiver class", database_);
                reset_statement(receiver_class_insert_);
                return std::unexpected(error);
            }
            reset_statement(receiver_class_insert_);
            return {};
        }

        /// Adds one pointer datatype to the disk-backed receiver-resolution index.
        [[nodiscard]] core::Result<void> insert_receiver_pointer_type(
            std::uint64_t referenced_type_id, std::uint64_t category_id, std::uint64_t pointer_type_id) {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF receiver-type index is not writable", database_));
            constexpr std::string_view sql{
                "INSERT INTO receiver_pointer_types(referenced_type_id,category_id,pointer_type_id) VALUES(?,?,?);"};
            if (!prepare_cached(receiver_pointer_insert_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF receiver pointer write", database_));
            reset_statement(receiver_pointer_insert_);
            const auto bound = bind_text(receiver_pointer_insert_, 1, std::to_string(referenced_type_id)) &&
                               bind_text(receiver_pointer_insert_, 2, std::to_string(category_id)) &&
                               bind_text(receiver_pointer_insert_, 3, std::to_string(pointer_type_id));
            const auto step = bound ? sqlite3_step(receiver_pointer_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to stage a GZF receiver pointer", database_);
                reset_statement(receiver_pointer_insert_);
                return std::unexpected(error);
            }
            reset_statement(receiver_pointer_insert_);
            return {};
        }

        /// Commits receiver metadata and bulk-builds its two bounded lookup indexes.
        [[nodiscard]] core::Result<void> finish_receiver_type_index_writes() {
            if (!write_transaction_open_)
                return std::unexpected(storage_error("The GZF receiver-type index is not writable", database_));
            const auto finished = execute(
                "CREATE INDEX receiver_class_types_by_name ON receiver_class_types(category_path,class_name);"
                "CREATE INDEX receiver_pointer_types_by_target ON "
                "receiver_pointer_types(referenced_type_id,category_id);"
                "COMMIT;");
            if (!finished)
                return finished;
            write_transaction_open_ = false;
            return {};
        }

        /// Finds a unique class datatype by its exact normalized category and name; duplicates are ambiguous.
        [[nodiscard]] core::Result<std::optional<std::pair<std::uint64_t, std::uint64_t>>>
        receiver_class_type(std::string_view category_path, std::string_view class_name) {
            constexpr std::string_view sql{
                "SELECT type_id,category_id FROM receiver_class_types WHERE category_path=? AND class_name=? LIMIT 2;"};
            if (!prepare_cached(receiver_class_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF receiver class lookup", database_));
            reset_statement(receiver_class_lookup_);
            if (!bind_text(receiver_class_lookup_, 1, category_path) ||
                !bind_text(receiver_class_lookup_, 2, class_name)) {
                reset_statement(receiver_class_lookup_);
                return std::unexpected(storage_error("A GZF receiver class key exceeds SQLite's supported size"));
            }
            const auto step = sqlite3_step(receiver_class_lookup_);
            if (step == SQLITE_DONE) {
                reset_statement(receiver_class_lookup_);
                return std::optional<std::pair<std::uint64_t, std::uint64_t>>{};
            }
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to query the GZF receiver class index", database_);
                reset_statement(receiver_class_lookup_);
                return std::unexpected(error);
            }
            const auto type_text = column_text(receiver_class_lookup_, 0);
            const auto category_text = column_text(receiver_class_lookup_, 1);
            const auto duplicate_step = sqlite3_step(receiver_class_lookup_);
            if (duplicate_step == SQLITE_ROW) {
                reset_statement(receiver_class_lookup_);
                return std::optional<std::pair<std::uint64_t, std::uint64_t>>{};
            }
            if (duplicate_step != SQLITE_DONE) {
                const auto error = storage_error("Unable to finish the GZF receiver class lookup", database_);
                reset_statement(receiver_class_lookup_);
                return std::unexpected(error);
            }
            reset_statement(receiver_class_lookup_);
            if (!type_text || !category_text)
                return std::unexpected(storage_error("A GZF receiver class index row is malformed", database_));
            std::uint64_t type_id{};
            std::uint64_t category_id{};
            const auto [type_end, type_error] =
                std::from_chars(type_text->data(), type_text->data() + type_text->size(), type_id);
            const auto [category_end, category_error] =
                std::from_chars(category_text->data(), category_text->data() + category_text->size(), category_id);
            if (type_error != std::errc{} || type_end != type_text->data() + type_text->size() ||
                category_error != std::errc{} || category_end != category_text->data() + category_text->size())
                return std::unexpected(storage_error("A GZF receiver class index contains invalid IDs", database_));
            return std::optional{std::pair{type_id, category_id}};
        }

        /// Finds a unique pointer datatype for one referenced class and category; duplicate pointers are ambiguous.
        [[nodiscard]] core::Result<std::optional<std::uint64_t>> receiver_pointer_type(
            std::uint64_t referenced_type_id, std::uint64_t category_id) {
            constexpr std::string_view sql{
                "SELECT pointer_type_id FROM receiver_pointer_types WHERE referenced_type_id=? AND category_id=? "
                "LIMIT 2;"};
            if (!prepare_cached(receiver_pointer_lookup_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF receiver pointer lookup", database_));
            reset_statement(receiver_pointer_lookup_);
            if (!bind_text(receiver_pointer_lookup_, 1, std::to_string(referenced_type_id)) ||
                !bind_text(receiver_pointer_lookup_, 2, std::to_string(category_id))) {
                reset_statement(receiver_pointer_lookup_);
                return std::unexpected(storage_error("A GZF receiver pointer key exceeds SQLite's supported size"));
            }
            const auto step = sqlite3_step(receiver_pointer_lookup_);
            if (step == SQLITE_DONE) {
                reset_statement(receiver_pointer_lookup_);
                return std::optional<std::uint64_t>{};
            }
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to query the GZF receiver pointer index", database_);
                reset_statement(receiver_pointer_lookup_);
                return std::unexpected(error);
            }
            const auto pointer_text = column_text(receiver_pointer_lookup_, 0);
            const auto duplicate_step = sqlite3_step(receiver_pointer_lookup_);
            if (duplicate_step == SQLITE_ROW) {
                reset_statement(receiver_pointer_lookup_);
                return std::optional<std::uint64_t>{};
            }
            if (duplicate_step != SQLITE_DONE) {
                const auto error = storage_error("Unable to finish the GZF receiver pointer lookup", database_);
                reset_statement(receiver_pointer_lookup_);
                return std::unexpected(error);
            }
            reset_statement(receiver_pointer_lookup_);
            if (!pointer_text)
                return std::unexpected(storage_error("A GZF receiver pointer index row is malformed", database_));
            std::uint64_t pointer_id{};
            const auto [end, error] = std::from_chars(pointer_text->data(), pointer_text->data() + pointer_text->size(),
                                                      pointer_id);
            if (error != std::errc{} || end != pointer_text->data() + pointer_text->size())
                return std::unexpected(storage_error("A GZF receiver pointer index contains an invalid ID", database_));
            return std::optional{pointer_id};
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

        /// Loads only the original FileBytes view used to materialize the primary input executable.
        /// @param source_key Source FileBytes table primary key.
        /// @return Original byte vector for that row, or a missing/corrupt-cache diagnostic.
        [[nodiscard]] core::Result<std::vector<std::uint8_t>> file_bytes_original_contents(
            std::string_view source_key) {
            constexpr std::string_view sql{
                "SELECT original_bytes FROM file_bytes_content WHERE source_key=?;"};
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
            reset_statement(file_bytes_lookup_);
            if (!original)
                return std::unexpected(storage_error("A staged GZF File Bytes payload contains a null original blob"));
            return *original;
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

        /// Samples up to one maximum instruction from initialized Ghidra memory using a 64 KiB rolling window.
        /// @param address Default-space address of the saved instruction row.
        /// @return A bounded exact-byte sample, or a storage diagnostic; missing/uninitialized memory returns empty.
        [[nodiscard]] core::Result<GzfInstructionBytes> instruction_bytes_at(std::uint64_t address) {
            constexpr auto instruction_window_bytes = GzfEntityExtractor::instruction_memory_window_capacity_bytes;
            const auto copy_sample = [&](std::uint64_t window_start,
                                         std::span<const std::uint8_t> window) noexcept {
                GzfInstructionBytes sample;
                if (address < window_start || address - window_start >= window.size())
                    return sample;
                const auto offset = static_cast<std::size_t>(address - window_start);
                const auto count = std::min(GzfInstructionBytes::capacity, window.size() - offset);
                std::ranges::copy(window.subspan(offset, count), sample.values.begin());
                sample.size = static_cast<std::uint8_t>(count);
                return sample;
            };
            if (!instruction_memory_window_bytes_.empty() && address >= instruction_memory_window_start_address_ &&
                address - instruction_memory_window_start_address_ < instruction_memory_window_bytes_.size()) {
                ++instruction_memory_window_hits_;
                return copy_sample(instruction_memory_window_start_address_, instruction_memory_window_bytes_);
            }
            ++instruction_memory_window_misses_;

            constexpr std::string_view range_sql{
                "SELECT row_id,start_address,byte_count FROM memory_byte_ranges "
                "WHERE start_address<=? ORDER BY start_address DESC,row_id DESC LIMIT 1;"};
            if (!prepare_cached(instruction_memory_range_lookup_, range_sql))
                return std::unexpected(storage_error("Unable to prepare an exact GZF instruction-memory lookup",
                                                     database_));
            reset_statement(instruction_memory_range_lookup_);
            const auto encoded_address = encode_address(address);
            if (!bind_blob(instruction_memory_range_lookup_, 1, encoded_address)) {
                reset_statement(instruction_memory_range_lookup_);
                return std::unexpected(storage_error("Unable to bind an exact GZF instruction-memory lookup",
                                                     database_));
            }
            const auto range_step = sqlite3_step(instruction_memory_range_lookup_);
            if (range_step == SQLITE_DONE) {
                reset_statement(instruction_memory_range_lookup_);
                return GzfInstructionBytes{};
            }
            if (range_step != SQLITE_ROW) {
                const auto error = storage_error("Unable to read the GZF instruction-memory range index", database_);
                reset_statement(instruction_memory_range_lookup_);
                return std::unexpected(error);
            }
            const auto range_row_id = sqlite3_column_int64(instruction_memory_range_lookup_, 0);
            const auto range_start = column_blob(instruction_memory_range_lookup_, 1);
            const auto range_size = sqlite3_column_int64(instruction_memory_range_lookup_, 2);
            reset_statement(instruction_memory_range_lookup_);
            if (range_row_id <= 0 || !range_start || range_start->size() != 8U || range_size <= 0)
                return std::unexpected(storage_error("A GZF instruction-memory range index row is malformed"));
            const auto start_address = decode_address(*range_start);
            const auto byte_count = static_cast<std::uint64_t>(range_size);
            if (address < start_address || address - start_address >= byte_count)
                return GzfInstructionBytes{};

            const auto relative_address = address - start_address;
            const auto window_offset = relative_address / instruction_window_bytes * instruction_window_bytes;
            const auto window_length = static_cast<std::size_t>(
                std::min<std::uint64_t>(instruction_window_bytes, byte_count - window_offset));
            constexpr std::string_view slice_sql{
                "SELECT substr(bytes,?,?) FROM memory_byte_ranges WHERE row_id=?;"};
            if (!prepare_cached(instruction_memory_window_slice_, slice_sql))
                return std::unexpected(storage_error("Unable to prepare a bounded GZF instruction-memory slice",
                                                     database_));
            reset_statement(instruction_memory_window_slice_);
            const bool slice_bound =
                sqlite3_bind_int64(instruction_memory_window_slice_, 1,
                                   static_cast<sqlite3_int64>(window_offset + 1U)) == SQLITE_OK &&
                sqlite3_bind_int64(instruction_memory_window_slice_, 2,
                                   static_cast<sqlite3_int64>(window_length)) == SQLITE_OK &&
                sqlite3_bind_int64(instruction_memory_window_slice_, 3, range_row_id) == SQLITE_OK;
            if (!slice_bound) {
                reset_statement(instruction_memory_window_slice_);
                return std::unexpected(storage_error("Unable to bind a bounded GZF instruction-memory slice",
                                                     database_));
            }
            const auto slice_step = sqlite3_step(instruction_memory_window_slice_);
            if (slice_step != SQLITE_ROW) {
                const auto error = storage_error("Unable to read a bounded GZF instruction-memory slice", database_);
                reset_statement(instruction_memory_window_slice_);
                return std::unexpected(error);
            }
            auto window = column_blob(instruction_memory_window_slice_, 0);
            reset_statement(instruction_memory_window_slice_);
            if (!window || window->size() != window_length)
                return std::unexpected(storage_error("A bounded GZF instruction-memory slice is incomplete"));
            if (window_offset > std::numeric_limits<std::uint64_t>::max() - start_address)
                return std::unexpected(storage_error("A GZF instruction-memory window address overflows"));
            instruction_memory_window_start_address_ = start_address + window_offset;
            instruction_memory_window_bytes_ = std::move(*window);
            instruction_memory_window_peak_bytes_ =
                std::max(instruction_memory_window_peak_bytes_,
                         static_cast<std::uint64_t>(instruction_memory_window_bytes_.size()));
            return copy_sample(instruction_memory_window_start_address_, instruction_memory_window_bytes_);
        }

        /// Looks up the initialized range containing one address and loads only that range for string decoding.
        /// Ghidra's MemoryDB forbids overlapping initialized blocks, so the nearest preceding start is sufficient.
        /// @param address Decoded default-space address referenced by a saved Data record.
        /// @return Matching range, no value when bytes are unavailable, or a disk-index diagnostic.
        [[nodiscard]] core::Result<std::optional<GzfMemoryByteSegment>> memory_byte_range_at(std::uint64_t address) {
            if (memory_range_cache_bytes_ && address >= memory_range_cache_start_address_ &&
                address - memory_range_cache_start_address_ < memory_range_cache_bytes_->size()) {
                ++memory_range_cache_hits_;
                return std::optional<GzfMemoryByteSegment>{
                    GzfMemoryByteSegment{memory_range_cache_start_address_, memory_range_cache_bytes_}};
            }
            ++memory_range_cache_misses_;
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
            auto shared_bytes = std::make_shared<const std::vector<std::uint8_t>>(std::move(*bytes));
            if (shared_bytes->size() <= maximum_cached_memory_range_bytes) {
                memory_range_cache_start_address_ = start_address;
                memory_range_cache_bytes_ = shared_bytes;
                memory_range_cache_peak_bytes_ = std::max<std::uint64_t>(
                    memory_range_cache_peak_bytes_, static_cast<std::uint64_t>(shared_bytes->size()));
            } else {
                // Oversized ranges stay one-lookup temporaries so one pathological Ghidra block cannot pin RAM.
                memory_range_cache_start_address_ = 0U;
                memory_range_cache_bytes_.reset();
            }
            return std::optional<GzfMemoryByteSegment>{GzfMemoryByteSegment{start_address, std::move(shared_bytes)}};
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

        /// Checks whether a named LABEL address belongs to a saved Ghidra Data row.
        /// @param address_key Signed decimal Data-table key joined during namespace-inference setup.
        /// @return True for an independently named global data record; false for an ordinary label.
        [[nodiscard]] core::Result<bool> has_namespace_inference_data_address(std::string_view address_key) {
            constexpr std::string_view sql{
                "SELECT 1 FROM entity_namespace_inference_data_addresses WHERE address_key=?;"};
            if (!prepare_cached(namespace_inference_data_address_lookup_, sql))
                return std::unexpected(storage_error(
                    "Unable to prepare a GZF namespace-inference data-symbol lookup", database_));
            reset_statement(namespace_inference_data_address_lookup_);
            if (!bind_text(namespace_inference_data_address_lookup_, 1, address_key)) {
                reset_statement(namespace_inference_data_address_lookup_);
                return std::unexpected(storage_error("A GZF namespace-inference data key is too large"));
            }
            const auto step = sqlite3_step(namespace_inference_data_address_lookup_);
            reset_statement(namespace_inference_data_address_lookup_);
            if (step == SQLITE_ROW)
                return true;
            if (step == SQLITE_DONE)
                return false;
            return std::unexpected(storage_error(
                "Unable to read a GZF namespace-inference data-symbol index", database_));
        }

        /// Counts distinct primary keys across an internal set of manager tables without materializing them in RAM.
        /// @param table_names Trusted persisted Ghidra table names selected by the extractor.
        /// @return Distinct source-key count, or a SQLite, binding, or overflow diagnostic.
        [[nodiscard]] core::Result<std::uint64_t> count_distinct_source_keys(
            std::span<const std::string_view> table_names) {
            if (table_names.empty())
                return std::uint64_t{};
            std::string sql{"SELECT COUNT(DISTINCT source_key) FROM source_rows WHERE table_name IN ("};
            for (std::size_t index{}; index < table_names.size(); ++index) {
                if (index != 0U)
                    sql.push_back(',');
                sql.push_back('?');
            }
            sql.append(");");
            if (!prepare_cached(distinct_source_key_count_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF distinct-key count", database_));
            reset_statement(distinct_source_key_count_);
            for (std::size_t index{}; index < table_names.size(); ++index) {
                if (!bind_text(distinct_source_key_count_, static_cast<int>(index + 1U), table_names[index])) {
                    reset_statement(distinct_source_key_count_);
                    return std::unexpected(storage_error("A GZF table name exceeds SQLite's supported size"));
                }
            }
            const auto step = sqlite3_step(distinct_source_key_count_);
            if (step != SQLITE_ROW) {
                const auto error = storage_error("Unable to count distinct GZF source keys", database_);
                reset_statement(distinct_source_key_count_);
                return std::unexpected(error);
            }
            const auto count = sqlite3_column_int64(distinct_source_key_count_, 0);
            reset_statement(distinct_source_key_count_);
            if (count < 0)
                return std::unexpected(storage_error("A GZF distinct-key count is negative"));
            return static_cast<std::uint64_t>(count);
        }

        /// Serializes the rare source-key lookup needed when an instruction prototype exceeds the bounded byte cache.
        /// @param table_name Persisted source table name.
        /// @param source_key Exact primary-key text produced by the B-tree reader.
        /// @return The matching row, an empty optional when absent, or a SQLite diagnostic.
        [[nodiscard]] core::Result<std::optional<GzfDatabaseRecord>> find_record_from_worker(
            std::string_view table_name, std::string_view source_key) {
            std::scoped_lock lock{source_lookup_mutex_};
            return find_record(table_name, source_key);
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

        /// Visits only saved PARAMETER symbols for one function instead of materializing its local labels and variables.
        /// @param owner_id Decimal function Symbol ID stored as the child symbol's namespace.
        /// @param accept Synchronous receiver for each matching parameter row.
        /// @return Success after all indexed parameters are consumed, or the first SQLite/receiver diagnostic.
        [[nodiscard]] core::Result<void> for_each_function_parameter_record(
            std::string_view owner_id,
            const std::function<core::Result<void>(const GzfDatabaseRecord&)>& accept) {
            if (!accept)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "A GZF function parameter scan requires a record receiver"));
            // Most functions have no saved arguments. The bounded complete owner index avoids an empty SQLite seek for
            // each such function while leaving actual parameter rows disk-backed and preserving overflow fallback.
            if (const auto has_parameters = cached_function_has_parameters(owner_id);
                has_parameters && !*has_parameters)
                return {};
            constexpr std::string_view sql{
                "SELECT source_key,fields_json FROM source_rows "
                "WHERE table_name='Symbols' AND parent_id=? AND record_type=6 ORDER BY row_id;"};
            if (!prepare_cached(function_parameter_scan_, sql))
                return std::unexpected(storage_error("Unable to prepare a GZF function parameter scan", database_));
            reset_statement(function_parameter_scan_);
            if (!bind_text(function_parameter_scan_, 1, owner_id)) {
                reset_statement(function_parameter_scan_);
                return std::unexpected(storage_error("A GZF function ID exceeds SQLite's supported size"));
            }
            int step{};
            while ((step = sqlite3_step(function_parameter_scan_)) == SQLITE_ROW) {
                const auto key = column_text(function_parameter_scan_, 0);
                const auto fields = column_text(function_parameter_scan_, 1);
                if (!key || !fields) {
                    reset_statement(function_parameter_scan_);
                    return std::unexpected(storage_error("A staged GZF function parameter contains a null column"));
                }
                const auto accepted = accept(GzfDatabaseRecord{*key, *fields});
                if (!accepted) {
                    reset_statement(function_parameter_scan_);
                    return accepted;
                }
            }
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to read staged GZF function parameters", database_);
                reset_statement(function_parameter_scan_);
                return std::unexpected(error);
            }
            reset_statement(function_parameter_scan_);
            return {};
        }

        /// Visits all body ranges owned by one function in their original source order.
        /// @param owner_id Decimal Symbol ID identifying the owning function namespace.
        /// @param accept Receiver for source start/end keys; string views remain valid only during the callback.
        /// @return Success after all ranges are consumed, or the first SQLite/callback error.
        [[nodiscard]] core::Result<void> for_each_function_body_range(
            std::string_view owner_id,
            const std::function<core::Result<void>(std::string_view, std::string_view)>& accept) {
            if (function_metadata_cache_ && function_metadata_cache_->function_ranges_complete())
                return function_metadata_cache_->for_each_function_range(owner_id, accept);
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
        /// Increments one candidate's distinct-entity support count in the extraction-scoped table.
        [[nodiscard]] core::Result<void> increment_entity_namespace_candidate(std::string_view candidate) {
            constexpr std::string_view sql{
                "INSERT INTO entity_namespace_inference_candidates(candidate,support_count) VALUES(?,1) "
                "ON CONFLICT(candidate) DO UPDATE SET support_count=support_count+1;"};
            if (!prepare_cached(namespace_inference_candidate_insert_, sql))
                return std::unexpected(storage_error(
                    "Unable to prepare a GZF namespace-inference candidate write", database_));
            reset_statement(namespace_inference_candidate_insert_);
            const auto bound = bind_text(namespace_inference_candidate_insert_, 1, candidate);
            const auto step = bound ? sqlite3_step(namespace_inference_candidate_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error(
                    "Unable to stage a GZF namespace-inference candidate", database_);
                reset_statement(namespace_inference_candidate_insert_);
                return std::unexpected(error);
            }
            ++namespace_inference_candidate_observations_;
            reset_statement(namespace_inference_candidate_insert_);
            return {};
        }

        /// Adds each unique category-path node once; ordinary Symbol scopes are not counted as path evidence.
        /// @param namespace_path Full source category path; empty global scope contributes no namespace entity.
        /// @return Success after all unique path components and their candidates are staged.
        [[nodiscard]] core::Result<void> record_entity_namespace_path(std::string_view namespace_path) {
            if (namespace_path.empty())
                return {};
            std::string parent_path;
            std::size_t begin{};
            std::size_t component_count{};
            while (begin < namespace_path.size() &&
                   component_count < core::entity_namespace_inference_maximum_path_components) {
                const auto separator = namespace_path.find("::", begin);
                const auto end = separator == std::string_view::npos ? namespace_path.size() : separator;
                const auto component = namespace_path.substr(begin, end - begin);
                if (!component.empty()) {
                    const auto recorded = record_entity_namespace_node(component, parent_path);
                    if (!recorded)
                        return recorded;
                    if (!parent_path.empty())
                        parent_path += "::";
                    parent_path.append(component);
                }
                ++component_count;
                if (separator == std::string_view::npos)
                    break;
                begin = separator + 2U;
            }
            return {};
        }

        /// Adds one unique namespace node and counts its own spelling once, independent of member count.
        /// @param name Namespace component name.
        /// @param parent_path Parent namespace path; used only to distinguish same-named nodes under different parents.
        /// @return Success after a new node and its candidates are staged.
        [[nodiscard]] core::Result<void> record_entity_namespace_node(
            std::string_view name, std::string_view parent_path) {
            if (name.empty())
                return {};
            std::string full_path;
            if (!parent_path.empty()) {
                full_path.assign(parent_path);
                full_path += "::";
            }
            full_path.append(name);
            constexpr std::string_view sql{
                "INSERT OR IGNORE INTO entity_namespace_inference_nodes(path) VALUES(?);"};
            if (!prepare_cached(namespace_inference_namespace_path_insert_, sql))
                return std::unexpected(storage_error(
                    "Unable to prepare a GZF namespace-node write", database_));
            reset_statement(namespace_inference_namespace_path_insert_);
            const auto bound = bind_text(namespace_inference_namespace_path_insert_, 1, full_path);
            const auto step = bound ? sqlite3_step(namespace_inference_namespace_path_insert_) : SQLITE_TOOBIG;
            if (step != SQLITE_DONE) {
                const auto error = storage_error("Unable to stage a GZF namespace node", database_);
                reset_statement(namespace_inference_namespace_path_insert_);
                return std::unexpected(error);
            }
            const bool first_observation = sqlite3_changes(database_) == 1;
            reset_statement(namespace_inference_namespace_path_insert_);
            if (!first_observation)
                return {};
            ++namespace_inference_namespace_nodes_;
            const auto candidates = core::EntityNamespaceInferencePlan::candidate_prefixes(
                {name, parent_path, true});
            for (std::size_t index{}; index < candidates.count; ++index) {
                const auto inserted = increment_entity_namespace_candidate(candidates.values[index]);
                if (!inserted)
                    return inserted;
            }
            return {};
        }

        /// Opens the bounded write transaction and creates the source row and function-range lookup tables.
        /// @return Success after schema creation, or a SQLite/disk-space diagnostic.
        [[nodiscard]] core::Result<void> initialize() {
            // The 64 MiB page cache retains hot lookup B-trees during function/type joins; it is a fixed per-index
            // budget and is released with this extraction-scoped connection. Temp sort spill remains disk-backed.
            constexpr std::string_view setup{
                "PRAGMA journal_mode=OFF; PRAGMA synchronous=OFF; PRAGMA cache_size=-65536; "
                "PRAGMA mmap_size=0; PRAGMA temp_store=FILE; "
                "CREATE TABLE source_rows(row_id INTEGER PRIMARY KEY,table_name TEXT NOT NULL,source_key TEXT NOT NULL,"
                "fields_json TEXT NOT NULL,parent_id TEXT NOT NULL DEFAULT '',record_type INTEGER); "
                "CREATE TABLE entity_namespace_inference_candidates(candidate TEXT PRIMARY KEY,support_count INTEGER "
                "NOT NULL) WITHOUT ROWID; "
                "CREATE TABLE entity_namespace_inference_nodes(path TEXT PRIMARY KEY) WITHOUT ROWID; "
                "CREATE TABLE nested_composite_owners(category_id TEXT NOT NULL,owner_name TEXT NOT NULL,"
                "source_key TEXT NOT NULL,PRIMARY KEY(owner_name,source_key,category_id)) WITHOUT ROWID; "
                "CREATE TABLE entity_namespace_inference_data_addresses(address_key TEXT PRIMARY KEY) WITHOUT ROWID; "
                "CREATE TABLE named_data_symbol_addresses(address_key TEXT PRIMARY KEY) WITHOUT ROWID; "
                "CREATE TABLE import_iat_slots(address_key TEXT PRIMARY KEY) WITHOUT ROWID; "
                "CREATE TABLE import_iat_symbols(name TEXT NOT NULL,namespace_id TEXT NOT NULL,address_key TEXT NOT NULL,"
                "PRIMARY KEY(name,namespace_id,address_key)) WITHOUT ROWID; "
                "CREATE TABLE external_iat_mappings(external_key TEXT PRIMARY KEY,iat_key TEXT NOT NULL) WITHOUT ROWID; "
                "CREATE TABLE named_data_symbol_types(address_key TEXT PRIMARY KEY,type_identity TEXT NOT NULL) "
                "WITHOUT ROWID; "
                "CREATE TABLE receiver_class_types(category_path TEXT NOT NULL,class_name TEXT NOT NULL,"
                "type_id TEXT NOT NULL,category_id TEXT NOT NULL); "
                "CREATE TABLE receiver_pointer_types(referenced_type_id TEXT NOT NULL,category_id TEXT NOT NULL,"
                "pointer_type_id TEXT NOT NULL); "
                "CREATE TABLE function_body_ranges(row_id INTEGER PRIMARY KEY,owner_id TEXT NOT NULL,"
                "start_key TEXT NOT NULL,end_key TEXT NOT NULL); "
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
                for (auto* statement : {source_row_insert_, namespace_inference_candidate_insert_,
                                     namespace_inference_namespace_path_insert_, namespace_inference_candidates_scan_,
                                     nested_composite_owner_insert_, nested_composite_owner_scan_,
                                     namespace_inference_data_address_lookup_,
                                     named_data_symbol_address_insert_,
                                     named_data_symbol_lookup_, named_symbol_data_type_insert_,
                                     import_iat_slot_insert_,
                                     import_iat_symbol_insert_,
                                     external_iat_mapping_insert_, external_iat_mapping_lookup_,
                                     named_symbol_data_type_lookup_, function_range_insert_, source_scan_, nested_source_scan_,
                                     receiver_class_insert_, receiver_pointer_insert_, receiver_class_lookup_,
                                     receiver_pointer_lookup_,
                                     source_lookup_, distinct_source_key_count_, related_scan_,
                                     function_parameter_scan_, function_range_scan_, file_bytes_insert_,
                                     file_bytes_lookup_, file_bytes_slice_,
                                     memory_range_insert_, memory_range_lookup_,
                                     instruction_memory_range_lookup_, instruction_memory_window_slice_}) {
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
        /// SQLite connection with a fixed 64 MiB page cache and memory mapping disabled.
        sqlite3* database_{};
        /// Worker readers share the owner's directory but must never remove its source index on destruction.
        bool owns_directory_{true};
        /// Worker-local hash caches use a smaller entry limit because several connections coexist concurrently.
        bool worker_reader_{};
        /// Whether a bulk-load or artifact-cache transaction is open.
        bool write_transaction_open_{};
        /// Whether source-row lookup indexes have been bulk-built after the initial source staging pass.
        bool source_indexes_created_{};
        /// Reused insert statement for staged source rows; avoids preparing once per entity.
        sqlite3_stmt* source_row_insert_{};
        /// Reused frequency upsert for one normalized prefix.
        sqlite3_stmt* namespace_inference_candidate_insert_{};
        /// Reused insert that de-duplicates namespace nodes found through symbol and datatype scopes.
        sqlite3_stmt* namespace_inference_namespace_path_insert_{};
        /// Reused grouped read that returns only prefixes with sufficient support.
        sqlite3_stmt* namespace_inference_candidates_scan_{};
        /// Reused write/scan statements for the disk-backed composite owner name index.
        sqlite3_stmt* nested_composite_owner_insert_{};
        sqlite3_stmt* nested_composite_owner_scan_{};
        /// Reused lookup for LABEL addresses joined to actual Data rows.
        sqlite3_stmt* namespace_inference_data_address_lookup_{};
        /// Reused insert statement for the bounded set of named labels and global variables with source addresses.
        sqlite3_stmt* named_data_symbol_address_insert_{};
        /// Reused address membership query while the streamed Data table is normalized.
        sqlite3_stmt* named_data_symbol_lookup_{};
        /// Reused insert for staged `__imp_*` IAT addresses.
        sqlite3_stmt* import_iat_slot_insert_{};
        /// Reused insert for explicit `__imp_*` names and their namespaces/address-map identities.
        sqlite3_stmt* import_iat_symbol_insert_{};
        /// Reused insert for one FROM REFS external-address to IAT-slot relationship.
        sqlite3_stmt* external_iat_mapping_insert_{};
        /// Reused lookup for one external function's IAT slot.
        sqlite3_stmt* external_iat_mapping_lookup_{};
        /// Reused insert statement for canonical data-type links discovered during the Data pass.
        sqlite3_stmt* named_symbol_data_type_insert_{};
        /// Reused lookup statement attaching one staged Data type to its later Symbols payload.
        sqlite3_stmt* named_symbol_data_type_lookup_{};
        /// Reused insert statement for function body intervals.
        sqlite3_stmt* function_range_insert_{};
        /// Reused ordered scan statement for one source table at a time.
        sqlite3_stmt* source_scan_{};
        /// Independent ordered scan cursor for bounded nested lookups made while the primary row scan stays active.
        sqlite3_stmt* nested_source_scan_{};
        /// Reused writes and indexed lookups for normalized implicit receiver classes and pointer datatypes.
        sqlite3_stmt* receiver_class_insert_{};
        sqlite3_stmt* receiver_pointer_insert_{};
        sqlite3_stmt* receiver_class_lookup_{};
        sqlite3_stmt* receiver_pointer_lookup_{};
        /// Reused indexed source-table primary-key lookup for entity joins.
        sqlite3_stmt* source_lookup_{};
        /// Reused covering-index aggregate for exact datatype header progress totals.
        sqlite3_stmt* distinct_source_key_count_{};
        /// Protects the reusable lookup statement when instruction worker fallbacks need an uncached prototype row.
        std::mutex source_lookup_mutex_;
        /// Reused indexed child scan for components, enum values, and function-type parameters.
        sqlite3_stmt* related_scan_{};
        /// Reused partial-index scan for actual function PARAMETER symbols, excluding other scoped symbols.
        sqlite3_stmt* function_parameter_scan_{};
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
        /// Reused indexed metadata lookup for the initialized-memory range containing an instruction address.
        sqlite3_stmt* instruction_memory_range_lookup_{};
        /// Reused bounded substring query that loads a fixed-size window from one staged memory range.
        sqlite3_stmt* instruction_memory_window_slice_{};
        /// Most recently used memory range; its single-entry budget prevents string rows from copying the same BLOB.
        std::shared_ptr<const std::vector<std::uint8_t>> memory_range_cache_bytes_;
        /// Start address belonging to memory_range_cache_bytes_.
        std::uint64_t memory_range_cache_start_address_{};
        /// Aggregate cache hit and miss counters exported once at the end of extraction.
        std::uint64_t memory_range_cache_hits_{};
        std::uint64_t memory_range_cache_misses_{};
        /// Largest retained byte count; the single-entry cache never exceeds maximum_cached_memory_range_bytes.
        std::uint64_t memory_range_cache_peak_bytes_{};
        /// One rolling initialized-memory window used only while copying exact GZF instruction bytes.
        std::vector<std::uint8_t> instruction_memory_window_bytes_;
        /// Inclusive starting address of instruction_memory_window_bytes_.
        std::uint64_t instruction_memory_window_start_address_{};
        /// Aggregate instruction-memory window outcomes emitted once after extraction.
        std::uint64_t instruction_memory_window_hits_{};
        std::uint64_t instruction_memory_window_misses_{};
        std::uint64_t instruction_memory_window_peak_bytes_{};
        /// Shared immutable function joins within explicit symbol and body-range memory budgets.
        std::shared_ptr<FunctionMetadataCache> function_metadata_cache_;
        /// Bounded namespace ID to resolved path cache; repeated function/symbol namespaces avoid SQLite joins.
        std::unordered_map<std::uint64_t, std::string> namespace_path_cache_;
        /// Bounded category ID to normalized path cache shared by datatype descriptors and components.
        std::unordered_map<std::uint64_t, std::string> category_path_cache_;
        /// Bounded datatype ID to canonical identity cache shared by signatures, data rows, and type fields.
        std::unordered_map<std::uint64_t, std::string> type_identity_cache_;
        /// Bounded datatype ID to saved source name cache; Data rows repeat a small set of referenced datatype IDs.
        std::unordered_map<std::uint64_t, std::optional<std::string>> source_type_name_cache_;
        /// Bounded class namespace to optional implicit receiver pointer cache for repeated `__thiscall` methods.
        std::unordered_map<std::string, std::optional<std::string>> receiver_type_cache_;
        /// Aggregate hit/miss counters reported once on the extractor span at operation completion.
        ResolverCacheStats resolver_cache_stats_;
        /// Combined count for bounded namespace, category, and receiver-path caches; datatype caches have reserved caps.
        std::size_t resolver_cache_entries_{};
        /// Number of saved PARAMETER rows represented by the bounded partial index.
        std::uint64_t function_parameter_rows_staged_{};
        /// Candidate observations accumulated in the temporary disk-backed frequency table.
        std::uint64_t namespace_inference_candidate_observations_{};
        /// Unique existing namespace path nodes inserted into the temporary inference table.
        std::uint64_t namespace_inference_namespace_nodes_{};

        /// Adopts a staging directory and SQLite connection with explicit cleanup and worker-cache ownership.
        /// @param directory Newly created extraction-owned temporary directory.
        /// @param database Open connection whose lifetime is owned by this index.
        /// @param owns_directory Whether destruction removes the directory after closing the connection.
        /// @param worker_reader Whether this independent connection should use smaller per-thread hash caches.
        /// @param function_metadata_cache Shared source metadata populated before any worker readers are opened.
        SourceRecordIndex(std::filesystem::path directory, sqlite3* database,
                          bool owns_directory = true, bool worker_reader = false,
                          std::shared_ptr<FunctionMetadataCache> function_metadata_cache =
                              std::make_shared<FunctionMetadataCache>())
            : directory_(std::move(directory)), database_(database), owns_directory_(owns_directory),
              worker_reader_(worker_reader), function_metadata_cache_(std::move(function_metadata_cache)) {}

        /// Selects a per-connection cache ceiling so several workers cannot multiply the main extractor budget.
        /// @return Entry cap for namespace, category, receiver, and datatype resolver maps.
        [[nodiscard]] std::size_t resolver_cache_limit() const noexcept {
            return worker_reader_ ? maximum_worker_resolver_cache_entries : maximum_resolver_cache_entries;
        }

        /// Selects the independent datatype cache ceiling for main or worker-local SQLite connections.
        /// @return Entry cap for canonical IDs and source names retained by this connection.
        [[nodiscard]] std::size_t type_lookup_cache_limit() const noexcept {
            return worker_reader_ ? maximum_worker_type_lookup_cache_entries : maximum_type_lookup_cache_entries;
        }
    };

    /// Applies independent source-row transformations on isolated SQLite readers while keeping each batch bounded.
    /// Ordered results return to the owning thread so migration snapshot writes and progress callbacks stay stable.
    template <typename Value>
    class SourceRecordTransformWorkers final {
    public:
        /// Converts one source row using the SQLite connection owned by the current worker thread.
        using Transform = std::function<core::Result<Value>(const GzfDatabaseRecord&, SourceRecordIndex&)>;

        /// Starts one persistent worker for each successfully opened reader, up to the caller's bounded worker count.
        /// @param readers Independent read-only SQLite connections with worker-sized caches.
        /// @param transform Pure source-row conversion that may use only its supplied worker-owned index.
        SourceRecordTransformWorkers(std::vector<SourceRecordIndex> readers, Transform transform)
            : readers_(std::move(readers)), transform_(std::move(transform)) {
            workers_.reserve(readers_.size());
            for (std::size_t index{}; index < readers_.size(); ++index) {
                try {
                    workers_.emplace_back([this, index] { worker_loop(index); });
                } catch (const std::system_error&) {
                    // Keep already-started workers usable when the host cannot provide the full concurrency budget.
                    break;
                }
            }
        }

        /// Stops sleeping workers and joins them before any SQLite reader or transform state is released.
        ~SourceRecordTransformWorkers() {
            {
                std::scoped_lock lock{mutex_};
                stopping_ = true;
                ++generation_;
            }
            work_available_.notify_all();
            workers_.clear();
        }

        /// Prevents copied pools from sharing mutable reader connections and result queues.
        SourceRecordTransformWorkers(const SourceRecordTransformWorkers&) = delete;

        /// Prevents copied pools from sharing mutable reader connections and result queues.
        SourceRecordTransformWorkers& operator=(const SourceRecordTransformWorkers&) = delete;

        /// Reports how many independent database readers survived bounded thread creation.
        /// @return Active worker count; fewer than two selects the caller's serial path.
        [[nodiscard]] std::size_t worker_count() const noexcept {
            return workers_.size();
        }

        /// Transforms a bounded row batch concurrently and returns one result for every row in source order.
        /// @param rows Owned source records that remain alive until all workers finish the current batch.
        /// @return Ordered transformed values, or the first source-row transformation error.
        [[nodiscard]] core::Result<std::vector<Value>> transform_batch(
            const std::vector<GzfDatabaseRecord>& rows) {
            if (rows.empty())
                return std::vector<Value>{};
            if (workers_.size() < 2U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "Parallel GZF source-row transformation requires at least two worker threads"));

            std::vector<std::optional<core::Result<Value>>> results(rows.size());
            {
                std::scoped_lock lock{mutex_};
                current_rows_ = &rows;
                current_results_ = &results;
                next_row_.store(0U, std::memory_order_relaxed);
                active_workers_ = workers_.size();
                ++generation_;
            }
            work_available_.notify_all();
            {
                std::unique_lock lock{mutex_};
                batch_complete_.wait(lock, [this] { return active_workers_ == 0U; });
                current_rows_ = nullptr;
                current_results_ = nullptr;
            }

            std::vector<Value> values;
            values.reserve(rows.size());
            for (std::size_t index{}; index < results.size(); ++index) {
                if (!results[index])
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::unknown,
                        "A GZF source-row worker did not return its assigned result"));
                if (!*results[index])
                    return std::unexpected((*results[index]).error());
                values.push_back(std::move(**results[index]));
            }
            return values;
        }

    private:
        /// Runs one worker-owned source lookup context over distinct rows from each published batch.
        /// @param reader_index Index of the SQLite connection permanently assigned to this worker.
        void worker_loop(std::size_t reader_index) {
            std::uint64_t observed_generation{};
            for (;;) {
                std::unique_lock lock{mutex_};
                work_available_.wait(lock, [this, observed_generation] {
                    return stopping_ || generation_ != observed_generation;
                });
                if (stopping_)
                    return;
                observed_generation = generation_;
                const auto* rows = current_rows_;
                auto* results = current_results_;
                lock.unlock();

                std::size_t range_begin{};
                std::size_t range_end{};
                for (;;) {
                    if (range_begin == range_end) {
                        range_begin = next_row_.fetch_add(source_rows_per_claim, std::memory_order_relaxed);
                        if (rows == nullptr || results == nullptr || range_begin >= rows->size())
                            break;
                        range_end = std::min(rows->size(), range_begin + source_rows_per_claim);
                    }
                    const auto index = range_begin++;
                    try {
                        (*results)[index].emplace(transform_((*rows)[index], readers_[reader_index]));
                    } catch (const std::exception& error) {
                        (*results)[index].emplace(std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "Unexpected GZF source-row transformation error: " + std::string{error.what()})));
                    }
                }

                lock.lock();
                if (--active_workers_ == 0U)
                    batch_complete_.notify_one();
            }
        }

        /// Independent SQLite connections kept alive for each persistent worker.
        std::vector<SourceRecordIndex> readers_;
        /// Immutable per-row conversion closure shared by workers, each with its own mutable reader argument.
        Transform transform_;
        /// Persistent workers that share only atomic indexes and distinct result slots within a bounded batch.
        std::vector<std::jthread> workers_;
        /// Protects queue pointers, generation, completion counts, and shutdown state.
        std::mutex mutex_;
        /// Wakes workers after the caller publishes a new batch or shuts down the pool.
        std::condition_variable work_available_;
        /// Wakes the caller when every worker has completed the currently published batch.
        std::condition_variable batch_complete_;
        /// Current immutable source batch, valid until active_workers_ returns to zero.
        const std::vector<GzfDatabaseRecord>* current_rows_{};
        /// Distinct output slots written by workers and read by the owner after batch completion.
        std::vector<std::optional<core::Result<Value>>>* current_results_{};
        /// Atomic work cursor assigns each row to exactly one worker.
        std::atomic_size_t next_row_{};
        /// Reserves short adjacent chunks to reduce cross-core atomic traffic while keeping row cost balanced.
        static constexpr std::size_t source_rows_per_claim{8U};
        /// Monotonic batch generation prevents a sleeping worker from missing new work.
        std::uint64_t generation_{};
        /// Workers still using the active batch and its result storage.
        std::size_t active_workers_{};
        /// Set only while holding the mutex so every worker can leave its wait loop safely.
        bool stopping_{};
    };

    /// Resolves Data-row string types with bounded positive and negative caches so ordinary types need one probe.
    class StringTypeResolver final {
    public:
        /// Aggregates cache outcomes so real archives can measure avoided lookups for repeated non-string types.
        struct CacheStats final {
            /// Number of supported string-family answers reused from cache.
            std::uint64_t string_hits{};
            /// Number of string-family resolutions that reached source datatype tables.
            std::uint64_t string_misses{};
            /// Number of cached non-string answers reused by the `Data` classifier.
            std::uint64_t string_negative_hits{};
            /// Number of supported character-width answers reused from cache.
            std::uint64_t character_hits{};
            /// Number of character-width resolutions that reached source datatype tables.
            std::uint64_t character_misses{};
            /// Number of cached non-character answers reused by string-array classification.
            std::uint64_t character_negative_hits{};
        };

        /// Borrows the extraction's disk-backed source index for on-demand datatype lookups.
        /// @param source_index Index containing Built-in datatypes, Arrays, and Typedefs rows.
        explicit StringTypeResolver(SourceRecordIndex& source_index) : source_index_(source_index) {}

        /// Returns aggregate cache outcomes after Data and string entities have been extracted.
        /// @return Positive and negative cache hits and misses for both resolver stages.
        [[nodiscard]] CacheStats cache_stats() const noexcept { return cache_stats_; }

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
        /// @param type_key Canonical decimal datatype ID used for cycle detection and bounded caching.
        /// @param active IDs on the current alias-resolution path; this set is bounded by type nesting depth.
        /// @return String encoding when supported, an empty optional for other/cyclic types, or a lookup error.
        [[nodiscard]] core::Result<std::optional<GzfStringType>> resolve_string(
            const std::string& type_key, std::set<std::string>& active) {
            if (const auto cached = string_cache_.find(type_key); cached != string_cache_.end()) {
                ++cache_stats_.string_hits;
                if (!cached->second)
                    ++cache_stats_.string_negative_hits;
                return cached->second;
            }
            ++cache_stats_.string_misses;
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
            // Negative entries matter most because ordinary primitive IDs repeat across many defined-data rows.
            if (string_cache_entries_ < maximum_string_resolver_cache_entries &&
                string_cache_.try_emplace(type_key, *resolved).second)
                ++string_cache_entries_;
            return resolved;
        }

        /// Resolves one character primitive or typedef used as a string array's element type.
        /// @param type_key Canonical decimal datatype ID.
        /// @param active IDs on the current recursive typedef path.
        /// @return Character width in bytes, empty for non-character types, or an index diagnostic.
        [[nodiscard]] core::Result<std::optional<std::size_t>> resolve_character_width(
            const std::string& type_key, std::set<std::string>& active) {
            if (const auto cached = character_cache_.find(type_key); cached != character_cache_.end()) {
                ++cache_stats_.character_hits;
                if (!cached->second)
                    ++cache_stats_.character_negative_hits;
                return cached->second;
            }
            ++cache_stats_.character_misses;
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
            // String-array resolution often repeats one non-character primitive across many saved arrays.
            if (string_cache_entries_ < maximum_string_resolver_cache_entries &&
                character_cache_.try_emplace(type_key, *resolved).second)
                ++string_cache_entries_;
            return resolved;
        }

        /// Source table index borrowed for this extractor pass; it outlives the resolver.
        SourceRecordIndex& source_index_;
        /// Bounded string-type cache retaining both supported encodings and ordinary non-string answers.
        std::unordered_map<std::string, std::optional<GzfStringType>> string_cache_;
        /// Bounded character-width cache retaining both character widths and non-character answers.
        std::unordered_map<std::string, std::optional<std::size_t>> character_cache_;
        /// Aggregate counters stay off the per-record path and are exported once when extraction completes.
        CacheStats cache_stats_;
        /// Shared entry total enforces the 131,072-entry budget across both string resolver maps.
        std::size_t string_cache_entries_{};
    };

    /// Reports bounded scan counters to Grafana without logging or notifying on individual database rows.
    class GzfScanProgress final {
    public:
        /// Starts one source-table preflight scan with a known row denominator.
        /// @param phase Stable migration substage such as string_count or generated_source_file_count.
        /// @param source_table Ghidra table currently being scanned; retained as structured trace metadata.
        /// @param total_rows Expected primary rows from the validated MasterTable descriptor.
        /// @param observed_name Optional aggregate counter name included while progress is published.
        GzfScanProgress(std::string phase, std::string source_table, std::uint64_t total_rows,
                       std::string observed_name = {})
            : phase_(std::move(phase)), source_table_(std::move(source_table)), total_rows_(total_rows),
              observed_name_(std::move(observed_name)), started_at_(std::chrono::steady_clock::now()),
              last_log_at_(started_at_) {
            publish("GZF migration source scan started", 0U, 0U);
        }

        /// Publishes a source row count at most once every three seconds after a bounded row cadence.
        /// @param completed_rows Number of table rows visited so far.
        /// @param observed_count Number of matching logical entities or references found so far.
        void advance(std::uint64_t completed_rows, std::uint64_t observed_count = 0U) {
            if (completed_rows % 8192U != 0U)
                return;
            const auto now = std::chrono::steady_clock::now();
            if (now - last_log_at_ < std::chrono::seconds{3})
                return;
            publish("GZF migration source scan progress", completed_rows, observed_count, now);
            last_log_at_ = now;
        }

        /// Emits the final row and match totals even when the scan completed before its first periodic update.
        /// @param completed_rows Number of table rows visited before completion.
        /// @param observed_count Number of matching logical entities or references found.
        void finish(std::uint64_t completed_rows, std::uint64_t observed_count = 0U) const {
            publish("GZF migration source scan completed", completed_rows, observed_count,
                    std::chrono::steady_clock::now());
        }

    private:
        /// Clamps source-controlled unsigned row counts before serializing them as signed telemetry integers.
        /// @param value Source row count or matched entity count to serialize.
        /// @return Value representable by the telemetry integer field.
        [[nodiscard]] static std::int64_t bounded_count(std::uint64_t value) noexcept {
            return static_cast<std::int64_t>(std::min<std::uint64_t>(
                value, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())));
        }

        /// Writes the bounded progress snapshot shared by scan-start, periodic, and terminal records.
        /// @param message Lifecycle message describing the source scan transition.
        /// @param completed_rows Number of table rows visited so far.
        /// @param observed_count Number of matching entities or references discovered so far.
        /// @param now Steady-clock timestamp reused to calculate elapsed duration.
        void publish(std::string_view message, std::uint64_t completed_rows,
                     std::uint64_t observed_count, std::chrono::steady_clock::time_point now =
                         std::chrono::steady_clock::now()) const {
            const auto percent = total_rows_ == 0U ? 100.0 : std::min(
                100.0, static_cast<double>(completed_rows) * 100.0 / static_cast<double>(total_rows_));
            std::vector<telemetry::Field> fields{
                telemetry::Field{"recode.migration.phase", phase_},
                telemetry::Field{"recode.migration.source_table", source_table_},
                telemetry::Field{"recode.migration.source_rows_completed", bounded_count(completed_rows)},
                telemetry::Field{"recode.migration.source_rows_total", bounded_count(total_rows_)},
                telemetry::Field{"recode.migration.progress_percent", percent},
                telemetry::Field{"recode.migration.elapsed_ms",
                                 std::chrono::duration<double, std::milli>(now - started_at_).count()}};
            if (!observed_name_.empty())
                fields.push_back(telemetry::Field{"recode.migration." + observed_name_,
                                                  bounded_count(observed_count)});
            telemetry::log_required(telemetry::Severity::info, "project", message, fields);
        }

        /// Stable substage name used for filtering migration progress records.
        std::string phase_;
        /// Ghidra source table whose bounded scan counters are being reported.
        std::string source_table_;
        /// Exact primary-row denominator supplied by the validated source catalog.
        std::uint64_t total_rows_{};
        /// Optional name for one aggregate match counter carried by each progress record.
        std::string observed_name_;
        /// First scan timestamp used to report elapsed time without exposing a machine clock value.
        std::chrono::steady_clock::time_point started_at_{};
        /// Last periodic-log timestamp used to bound telemetry volume.
        std::chrono::steady_clock::time_point last_log_at_{};
    };

    /// Tracks exact per-family totals and throttles progress notifications to avoid per-record RPC overhead.
    class ProgressTracker final {
    public:
        /// Initializes family denominators before traversal so the UI can render stable mini progress bars.
        /// @param handler Optional caller-owned progress callback.
        /// @param totals Entity counts computed from the MasterTable catalog and source table rows.
        ProgressTracker(const MigrationProgressHandler& handler, std::map<std::string, std::uint64_t> totals)
            : handler_(handler), totals_(std::move(totals)) {
            started_at_ = std::chrono::steady_clock::now();
            last_telemetry_log_ = started_at_;
            for (const auto& [kind, count] : totals_) {
                families_.emplace(kind, MigrationEntityProgress{
                    kind, display_name(kind), 0U, count, count == 0U});
                order_.push_back(kind);
                telemetry::log_required(
                    telemetry::Severity::info, "project", "GZF migration entity family planned",
                    std::array{telemetry::Field{"recode.migration.phase", std::string{"entity_extraction"}},
                               telemetry::Field{"recode.migration.entity_kind", kind},
                               telemetry::Field{"recode.migration.display_name", display_name(kind)},
                               telemetry::Field{"recode.migration.family_total",
                                                static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                    count, static_cast<std::uint64_t>(
                                                               std::numeric_limits<std::int64_t>::max())))}});
            }
            if (handler_)
                handler_(MigrationProgressSnapshot{"extraction", "Reading saved Ghidra Program tables", {}, 0U,
                                                   total_work(), visible_entities()});
            log_progress("", "started", started_at_);
        }

        /// Records staged source rows and publishes only first, periodic, and final-family transitions.
        /// @param kind Stable common entity family already accepted by the destination sink.
        /// @param count Number of rows represented by the accepted entity envelope.
        void accepted(std::string_view kind, std::uint64_t count = 1U) {
            if (count == 0U)
                return;
            auto& family = ensure(kind);
            if (family.completed == 0U)
                family_started_at_.try_emplace(std::string{kind}, std::chrono::steady_clock::now());
            const auto previous_completed = family.completed;
            const bool was_complete = family.complete;
            family.completed = count > std::numeric_limits<std::uint64_t>::max() - family.completed
                                   ? std::numeric_limits<std::uint64_t>::max()
                                   : family.completed + count;
            family.complete = family.total > 0U && family.completed >= family.total;
            if (std::ranges::find(order_, kind) == order_.end())
                order_.emplace_back(kind);
            completed_work_ = count > std::numeric_limits<std::uint64_t>::max() - completed_work_
                                  ? std::numeric_limits<std::uint64_t>::max()
                                  : completed_work_ + count;
            if (!was_complete && family.complete) {
                const auto started = family_started_at_.find(family.kind);
                const auto elapsed = started == family_started_at_.end()
                                         ? 0.0
                                         : std::chrono::duration<double, std::milli>(
                                               std::chrono::steady_clock::now() - started->second).count();
                telemetry::log_required(
                    telemetry::Severity::info, "project", "GZF entity family extraction completed",
                    std::array{telemetry::Field{"recode.migration.phase", std::string{"entity_extraction"}},
                               telemetry::Field{"recode.migration.entity_kind", family.kind},
                               telemetry::Field{"recode.migration.display_name", family.display_name},
                               telemetry::Field{"recode.migration.entity_count", static_cast<std::int64_t>(std::min<
                                   std::uint64_t>(family.completed,
                                                  static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                               telemetry::Field{"recode.migration.duration_ms", elapsed}});
            }
            // Keep progress visible while large tables stream without turning each few hundred rows into an RPC/UI
            // notification. A thousand-row cadence is responsive for multi-million-row archives and bounds overhead.
            if (previous_completed == 0U || family.complete ||
                previous_completed / 1024U != family.completed / 1024U)
                publish("extraction", family.display_name + " extracted", kind);
        }

        /// Extends a family denominator for a derived entity discovered after source-table totals were planned.
        /// @param kind Stable entity family whose source contains derived records.
        /// @param count Number of additional records about to be emitted.
        void extend_total(std::string_view kind, std::uint64_t count = 1U) {
            if (count == 0U)
                return;
            auto& family = ensure(kind);
            family.total = count > std::numeric_limits<std::uint64_t>::max() - family.total
                               ? std::numeric_limits<std::uint64_t>::max()
                               : family.total + count;
            totals_.insert_or_assign(family.kind, family.total);
            family.complete = false;
            publish("extraction", family.display_name + " extraction plan extended", family.kind);
        }

        /// Returns stable family storage before its entity is moved into the caller-owned snapshot sink.
        /// @param kind Stable provider entity family associated with the next synchronous sink operation.
        /// @return View into the map-owned family key; valid for the lifetime of this tracker.
        [[nodiscard]] std::string_view retain_kind(std::string_view kind) {
            return ensure(kind).kind;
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
                if (actual != expected) {
                    const auto mismatch = "GZF entity family '" + kind + "' emitted " +
                                          std::to_string(actual) + " rows; preflight expected " +
                                          std::to_string(expected);
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch,
                        mismatch,
                        "Check the source entity counts and derived preflight totals."));
                }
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
            const auto now = std::chrono::steady_clock::now();
            if (handler_)
                handler_(MigrationProgressSnapshot{std::string{phase}, std::string{message},
                                                   std::string{active_kind}, completed_work_, total_work(),
                                                   visible_entities()});
            if (now - last_telemetry_log_ >= std::chrono::seconds{3} || active_kind.empty())
                log_progress(active_kind, phase, now);
        }

        /// Emits one time-throttled aggregate progress record suitable for live Grafana inspection.
        /// @param active_kind Current entity family, or an empty view between phases.
        /// @param phase Stable bounded lifecycle stage.
        /// @param now Current steady-clock point reused by the caller's throttle and duration calculation.
        void log_progress(std::string_view active_kind, std::string_view phase,
                          std::chrono::steady_clock::time_point now) const {
            const auto family = active_kind.empty() ? families_.end() : families_.find(std::string{active_kind});
            const auto family_completed = family == families_.end() ? 0U : family->second.completed;
            const auto family_total = family == families_.end() ? 0U : family->second.total;
            const auto family_percent = family_total == 0U ? 0.0 : std::min(
                100.0, static_cast<double>(family_completed) * 100.0 / static_cast<double>(family_total));
            const auto total = total_work();
            const auto percent = total == 0U ? 0.0 : std::min(
                100.0, static_cast<double>(completed_work_) * 100.0 / static_cast<double>(total));
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF migration extraction progress",
                std::array{telemetry::Field{"recode.migration.phase", std::string{phase}},
                           telemetry::Field{"recode.migration.active_kind", std::string{active_kind}},
                           telemetry::Field{"recode.migration.display_name",
                                            family == families_.end() ? std::string{} : family->second.display_name},
                           telemetry::Field{"recode.migration.family_completed", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(family_completed,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.family_total", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(family_total,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.family_progress_percent", family_percent},
                           telemetry::Field{"recode.migration.completed_work", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(completed_work_,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.total_work", static_cast<std::int64_t>(std::min<
                               std::uint64_t>(total,
                                              static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.progress_percent", percent},
                           telemetry::Field{"recode.migration.elapsed_ms", std::chrono::duration<double, std::milli>(
                               now - started_at_).count()}});
            last_telemetry_log_ = now;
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
                {"generated_source_file", "Generated source files"},
                {"data_type_component", "Data type components"}, {"data_type_category", "Data type categories"},
                {"function_parameter", "Function type parameters"}, {"enum_value", "Enumeration values"},
                {"reference", "References"},
                {"instruction", "Instructions"}, {"instruction_prototype", "Instruction prototypes"},
                {"defined_data", "Defined data"}, {"string", "String data"}, {"bookmark", "Bookmarks"},
                {"comment", "Comments"}, {"comment_history", "Comment history"},
                {"source_file", "Source files"}, {"source_location", "Source locations"},
                {"relocation", "Relocations"},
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
        /// First accepted-row time per family, used for one completion log rather than per-row telemetry.
        std::map<std::string, std::chrono::steady_clock::time_point> family_started_at_;
        /// Start of entity extraction, reported as a duration rather than an indexed timestamp label.
        std::chrono::steady_clock::time_point started_at_{};
        /// Last aggregate Grafana log time used to avoid high-volume per-record telemetry.
        mutable std::chrono::steady_clock::time_point last_telemetry_log_{};
    };

    /// Caches a bounded set of instruction byte prototypes used repeatedly by the six-million-row Instructions table.
    /// @param source_index Disk-backed source records containing the validated Prototypes primary table.
    /// @return Compact cache that avoids repeating SQLite lookups and binary-hex decoding for common prototypes.
    [[nodiscard]] static core::Result<GzfInstructionPrototypeCache> load_instruction_prototype_cache(
        SourceRecordIndex& source_index) {
        constexpr std::size_t maximum_cached_bytes{32U * 1024U * 1024U};
        GzfInstructionPrototypeCache cache;
        const auto loaded = source_index.for_each_record(
            "Prototypes", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto decoded = binary_field_bytes(field_value(row.fields_json, "Bytes"));
                // Unused malformed prototype rows remain available as raw entities; an instruction that references
                // one will still fail with its specific row diagnostic during the normal source join.
                if (!decoded || decoded->empty() || decoded->size() > 16U ||
                    decoded->size() > maximum_cached_bytes - cache.cached_bytes)
                    return {};
                cache.cached_bytes += decoded->size();
                cache.bytes_by_id.emplace(row.key, std::move(*decoded));
                return {};
            });
        if (!loaded)
            return std::unexpected(loaded.error());
        return cache;
    }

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

    /// Resolves a generated composite member type to its owner's category only when an owner really references it.
    ///
    /// Ghidra commonly assigns anonymous union/structure helpers to a category named after the owning type. Their raw
    /// names may still carry a frequent prefix (`tagTYPEDESC_u_0`) that namespace inference has not split yet. The
    /// generated ordinal suffix narrows candidates; the indexed owner and component relationship proves ownership.
    /// @param source_index Disk-backed source rows and the composite-owner B-tree.
    /// @param row Candidate composite datatype row.
    /// @param category_path Original Ghidra category path for the candidate.
    /// @return Owner category ID for a confirmed member type, or no override for an ordinary type.
    [[nodiscard]] static core::Result<std::optional<std::uint64_t>> find_nested_composite_member_category(
        SourceRecordIndex& source_index, const GzfDatabaseRecord& row, std::string_view category_path) {
        const auto separator = category_path.rfind("::");
        const auto category_leaf = separator == std::string_view::npos
                                       ? category_path
                                       : category_path.substr(separator + 2U);
        const auto raw_name = field_value(row.fields_json, "Name");
        if (category_leaf.empty() || !raw_name.is_string())
            return std::optional<std::uint64_t>{};
        const auto& type_name = raw_name.get_ref<const std::string&>();

        // The original type name can still carry a common prefix which inference later moves into the namespace.
        // Ghidra's category leaf has that prefix removed, so parse the final generated `_u_N`, `_s_N`, or `_e_N` suffix
        // before looking up the owner by its complete raw name.
        std::size_t marker{std::string::npos};
        for (const auto candidate : {type_name.rfind("_u_"), type_name.rfind("_s_"), type_name.rfind("_e_")})
            if (candidate != std::string::npos && (marker == std::string::npos || candidate > marker))
                marker = candidate;
        if (marker == std::string::npos || marker + 3U >= type_name.size())
            return std::optional<std::uint64_t>{};
        const auto generated_suffix = std::string_view{type_name}.substr(marker + 1U);
        std::size_t digit_end{2U};
        while (digit_end < generated_suffix.size() && generated_suffix[digit_end] >= '0' &&
               generated_suffix[digit_end] <= '9')
            ++digit_end;
        if (digit_end != generated_suffix.size() || digit_end == 2U)
            return std::optional<std::uint64_t>{};
        const auto owner_name = std::string_view{type_name}.substr(0U, marker);
        if (owner_name.empty() || !(owner_name == category_leaf || owner_name.ends_with(category_leaf)))
            return std::optional<std::uint64_t>{};

        std::uint64_t child_type_id{};
        const auto [key_end, key_error] = std::from_chars(
            row.key.data(), row.key.data() + row.key.size(), child_type_id);
        if (key_error != std::errc{} || key_end != row.key.data() + row.key.size()) {
            const auto signed_id = parse_signed_key(row.key);
            if (!signed_id)
                return std::unexpected(record_error(
                    "A GZF nested composite key is not numeric", "Composite Data Types", row.key));
            child_type_id = static_cast<std::uint64_t>(*signed_id);
        }

        bool matched_owner{};
        bool ambiguous_owner_category{};
        std::uint64_t owner_category_id{};
        const auto owners = source_index.for_each_nested_composite_owner(
            owner_name, [&](std::uint64_t candidate_category_id, std::string_view candidate_key) {
                bool references_child{};
                const auto components = source_index.for_each_related_record(
                    "Component Data Types", candidate_key,
                    [&](const GzfDatabaseRecord& component) -> core::Result<void> {
                        if (unsigned_value(field_value(component.fields_json, "Data Type ID")) == child_type_id)
                            references_child = true;
                        return {};
                    });
                if (!components)
                    return components;
                if (references_child) {
                    if (!matched_owner)
                        owner_category_id = candidate_category_id;
                    else if (owner_category_id != candidate_category_id)
                        ambiguous_owner_category = true;
                    matched_owner = true;
                }
                return core::Result<void>{};
            });
        if (!owners)
            return std::unexpected(owners.error());
        if (!matched_owner || ambiguous_owner_category)
            return std::optional<std::uint64_t>{};
        return std::optional<std::uint64_t>{owner_category_id};
    }

    /// Counts complete namespace groups and plans bounded shards before publishing migration progress.
    /// @param catalog Validated MasterTable descriptors for the source Program database.
    /// @param source_index Disk-backed manager index containing the already staged datatype primary rows.
    /// @return Stable shard counts and the exact number of generated headers.
    [[nodiscard]] static core::Result<SourceFileGroupingPlan> count_unique_generated_source_groups(
        const std::vector<GzfTableDescriptor>& catalog, SourceRecordIndex& source_index) {
        const auto namespace_inference_started = std::chrono::steady_clock::now();
        static constexpr std::size_t maximum_source_key_cache_entries{131'072U};
        telemetry::Span count_span{"migration.ghidra.gzf.count_type_headers", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "project"};
        static constexpr std::array<std::string_view, 7U> type_tables{
            "Built-in datatypes", "Arrays", "Typedefs", "Composite Data Types", "Function Definitions",
            "Pointers", "Enumeration Data Types"};

        // Ghidra stores implementation-only composite member types in a category named after their owner. Build a
        // disk-backed owner index once so only a generated name actually referenced by that owner can collapse its
        // category during inference and materialization.
        const auto owner_index_started = source_index.begin_nested_composite_owner_writes();
        if (!owner_index_started)
            return std::unexpected(owner_index_started.error());
        const auto owners_indexed = source_index.for_each_record(
            "Composite Data Types", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto category_id = unsigned_value(field_value(row.fields_json, "Category ID"))
                                             .value_or(unsigned_value(field_value(row.fields_json, "Cat ID"))
                                                           .value_or(0U));
                const auto raw_name = field_value(row.fields_json, "Name");
                if (!raw_name.is_string() || raw_name.get_ref<const std::string&>().empty())
                    return {};
                return source_index.insert_nested_composite_owner(
                    category_id, raw_name.get_ref<const std::string&>(), row.key);
            });
        if (!owners_indexed) {
            count_span.fail(owners_indexed.error(), "index_nested_composite_owners");
            return std::unexpected(owners_indexed.error());
        }
        const auto owner_index_finished = source_index.finish_nested_composite_owner_writes();
        if (!owner_index_finished) {
            count_span.fail(owner_index_finished.error(), "finish_nested_composite_owners");
            return std::unexpected(owner_index_finished.error());
        }
        const auto inference_writes = source_index.begin_entity_namespace_inference_writes();
        if (!inference_writes)
            return std::unexpected(inference_writes.error());

        std::unordered_map<std::uint64_t, std::uint64_t> nested_composite_type_category_ids;
        std::uint64_t source_rows_total{};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || std::ranges::find(type_tables, table.name) == type_tables.end())
                continue;
            if (table.record_count > std::numeric_limits<std::uint64_t>::max() - source_rows_total)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch, "GZF datatype row count overflowed",
                    "Check that the source MasterTable record counts are valid."));
            source_rows_total += table.record_count;
        }
        GzfScanProgress scan_progress{"generated_source_file_count", "datatype source tables", source_rows_total,
                                       "unique_type_headers_found"};
        std::unordered_set<std::string> seen_type_source_keys;
        seen_type_source_keys.reserve(
            static_cast<std::size_t>(std::min<std::uint64_t>(source_rows_total, maximum_source_key_cache_entries)));
        std::unordered_map<std::string, std::uint64_t> namespace_type_counts;
        std::unordered_set<std::uint64_t> function_signature_type_ids;
        std::unordered_map<std::uint64_t, std::uint64_t> function_signature_wrapper_targets;
        std::uint64_t source_rows_scanned{};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || std::ranges::find(type_tables, table.name) == type_tables.end())
                continue;
            const auto table_name = std::string_view{table.name};
            const auto scanned = source_index.for_each_record(
                table_name, [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                    const auto [key_position, first_source_key] = seen_type_source_keys.emplace(row.key);
                    (void)key_position;
                    if (first_source_key) {
                        if (seen_type_source_keys.size() > maximum_source_key_cache_entries)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch,
                                "The GZF datatype catalog exceeds the bounded category-grouping prepass",
                                "Retry with no more than 131,072 distinct datatype manager rows."));
                        const auto category_id = unsigned_value(field_value(row.fields_json, "Category ID"))
                                                     .value_or(unsigned_value(field_value(row.fields_json, "Cat ID"))
                                                                   .value_or(0U));
                        const auto category_path = resolve_category_path(source_index, category_id);
                        if (!category_path)
                            return std::unexpected(category_path.error());
                        const auto raw_name = field_value(row.fields_json, "Name");
                        const auto type_name = raw_name.is_string()
                                                   ? std::string_view{raw_name.get_ref<const std::string&>()}
                                                   : std::string_view{};
                        std::string inference_namespace = *category_path;
                        if (table_name == "Composite Data Types") {
                            const auto nested_category =
                                find_nested_composite_member_category(source_index, row, *category_path);
                            if (!nested_category)
                                return std::unexpected(nested_category.error());
                            if (*nested_category) {
                                std::uint64_t source_type_id{};
                                const auto [key_end, key_error] = std::from_chars(
                                    row.key.data(), row.key.data() + row.key.size(), source_type_id);
                                if (key_error != std::errc{} || key_end != row.key.data() + row.key.size()) {
                                    const auto signed_id = parse_signed_key(row.key);
                                    if (!signed_id)
                                        return std::unexpected(record_error(
                                            "A GZF nested composite key is not numeric", table_name, row.key));
                                    source_type_id = static_cast<std::uint64_t>(*signed_id);
                                }
                                nested_composite_type_category_ids.try_emplace(source_type_id, **nested_category);
                                const auto owner_namespace = resolve_category_path(source_index, **nested_category);
                                if (!owner_namespace)
                                    return std::unexpected(owner_namespace.error());
                                inference_namespace = *owner_namespace;
                            }
                        }
                        const auto group_root = GzfSourceFileGrouping::root_key(inference_namespace, table_name);
                        if (GzfSourceFileGrouping::is_namespace_inference_type_table(table_name)) {
                            const auto recorded_type = source_index.record_entity_namespace_inference_observation(
                                type_name, inference_namespace, false, true);
                            if (!recorded_type)
                                return recorded_type;
                        }
                        if (table_name == "Function Definitions" || table_name == "Pointers" ||
                            table_name == "Arrays" || table_name == "Typedefs") {
                            std::uint64_t source_type_id{};
                            const auto [key_end, key_error] = std::from_chars(
                                row.key.data(), row.key.data() + row.key.size(), source_type_id);
                            if (key_error != std::errc{} || key_end != row.key.data() + row.key.size()) {
                                const auto signed_id = parse_signed_key(row.key);
                                if (!signed_id)
                                    return std::unexpected(record_error(
                                        "A GZF function-definition key is not numeric", table_name, row.key));
                                source_type_id = static_cast<std::uint64_t>(*signed_id);
                            }
                            if (table_name == "Function Definitions") {
                                function_signature_type_ids.emplace(source_type_id);
                            } else if (const auto element_type_id =
                                           unsigned_value(field_value(row.fields_json, "Data Type ID"))) {
                                function_signature_wrapper_targets.try_emplace(source_type_id, *element_type_id);
                            }
                        }
                        ++namespace_type_counts[group_root];
                    }
                    scan_progress.advance(++source_rows_scanned, namespace_type_counts.size());
                    return {};
                });
            if (!scanned) {
                count_span.fail(scanned.error(), "count_type_headers");
                return std::unexpected(scanned.error());
            }
        }

        std::uint64_t symbol_observations{};
        const auto symbols_scanned = source_index.for_each_record(
            "Symbols", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto raw_name = field_value(row.fields_json, "Name");
                const auto name = raw_name.is_string() ? raw_name.get<std::string>() : std::string{};
                const auto symbol_type = unsigned_value(field_value(row.fields_json, "Symbol Type"));
                if (!symbol_type)
                    return {};
                bool eligible_entity = GzfSourceFileGrouping::is_namespace_inference_symbol(*symbol_type);
                if (*symbol_type == 0U && !name.empty()) {
                    const auto address = unsigned_value(field_value(row.fields_json, "Address"));
                    if (address) {
                        const auto signed_address = std::bit_cast<std::int64_t>(*address);
                        const auto has_data = source_index.has_namespace_inference_data_address(
                            std::to_string(signed_address));
                        if (!has_data)
                            return std::unexpected(has_data.error());
                        eligible_entity = *has_data;
                    }
                }
                if (!eligible_entity)
                    return {};
                const auto namespace_id = unsigned_value(field_value(row.fields_json, "Namespace")).value_or(0U);
                const auto namespace_path = namespace_id == 0U
                                                ? core::Result<std::string>{std::string{}}
                                                : resolve_namespace_path(source_index, namespace_id);
                if (!namespace_path)
                    return std::unexpected(namespace_path.error());
                const bool namespace_entity = symbol_type && !name.empty() &&
                                              *symbol_type == ghidra_namespace_symbol_type;
                const auto flags = unsigned_value(field_value(row.fields_json, "Flags"));
                const bool name_is_semantic = !name.empty() &&
                                              (namespace_entity || !flags ||
                                               ghidra_symbol_source_name(*flags) != "DEFAULT");
                const auto inference_name = name_is_semantic ? std::string_view{name} : std::string_view{};
                const auto recorded = source_index.record_entity_namespace_inference_observation(
                    inference_name, *namespace_path, namespace_entity);
                if (!recorded)
                    return recorded;
                ++symbol_observations;
                return {};
            });
        if (!symbols_scanned) {
            count_span.fail(symbols_scanned.error(), "count_entity_namespace_prefixes");
            return std::unexpected(symbols_scanned.error());
        }
        auto namespace_plan = source_index.finish_entity_namespace_inference_writes();
        if (!namespace_plan) {
            count_span.fail(namespace_plan.error(), "finalize_entity_namespace_prefixes");
            return std::unexpected(namespace_plan.error());
        }
        // Prefixes can move a datatype itself into an inferred namespace, as well as split its existing category
        // path. Count the final (name, namespace) pair exactly as build_data_type_model will emit it. This bounded
        // scan reads the already-staged SQLite source rows; it does not re-open or re-parse the GZF archive.
        std::unordered_map<std::string, std::uint64_t> transformed_namespace_type_counts;
        transformed_namespace_type_counts.reserve(namespace_type_counts.size());
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || std::ranges::find(type_tables, table.name) == type_tables.end())
                continue;
            const auto table_name = std::string_view{table.name};
            const auto regrouped = source_index.for_each_record(
                table_name, [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                    const auto category_id = unsigned_value(field_value(row.fields_json, "Category ID"))
                                                 .value_or(unsigned_value(field_value(row.fields_json, "Cat ID"))
                                                               .value_or(0U));
                    const auto category_path = resolve_category_path(source_index, category_id);
                    if (!category_path)
                        return std::unexpected(category_path.error());
                    const auto raw_name = field_value(row.fields_json, "Name");
                    const auto type_name = raw_name.is_string()
                                               ? std::string_view{raw_name.get_ref<const std::string&>()}
                                               : std::string_view{};
                    auto source_namespace = *category_path;
                    if (table_name == "Composite Data Types") {
                        std::uint64_t source_type_id{};
                        const auto [key_end, key_error] = std::from_chars(
                            row.key.data(), row.key.data() + row.key.size(), source_type_id);
                        if (key_error != std::errc{} || key_end != row.key.data() + row.key.size()) {
                            const auto signed_id = parse_signed_key(row.key);
                            if (!signed_id)
                                return std::unexpected(record_error(
                                    "A GZF nested composite key is not numeric", table_name, row.key));
                            source_type_id = static_cast<std::uint64_t>(*signed_id);
                        }
                        if (const auto nested = nested_composite_type_category_ids.find(source_type_id);
                            nested != nested_composite_type_category_ids.end()) {
                            const auto nested_namespace = resolve_category_path(source_index, nested->second);
                            if (!nested_namespace)
                                return std::unexpected(nested_namespace.error());
                            source_namespace = *nested_namespace;
                        }
                    }
                    const auto inferred = namespace_plan->apply(type_name, source_namespace);
                    const auto group_root = GzfSourceFileGrouping::root_key(inferred.namespace_name, table_name);
                    ++transformed_namespace_type_counts[group_root];
                    return {};
                });
            if (!regrouped) {
                count_span.fail(regrouped.error(), "count_transformed_type_headers");
                return std::unexpected(regrouped.error());
            }
        }
        namespace_type_counts = std::move(transformed_namespace_type_counts);

        SourceFileGroupingPlan plan;
        plan.entity_namespace_plan = std::move(*namespace_plan);
        plan.nested_composite_type_category_ids = std::move(nested_composite_type_category_ids);
        plan.namespace_inference_candidate_observations =
            source_index.namespace_inference_candidate_observations();
        plan.namespace_inference_namespace_nodes = source_index.namespace_inference_namespace_nodes();
        plan.file_count = 0U;
        std::uint64_t sharded_group_count{};
        std::uint64_t occupied_shard_count{};
        for (const auto& [group_root, type_count] : namespace_type_counts) {
            const auto shard_count = GzfSourceFileGrouping::shard_count_for(type_count);
            if (shard_count == 0U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch, "A GZF datatype group has no planned output header"));
            plan.shard_count_by_root.emplace(group_root, shard_count);
            // shard_count is ceil(type_count / 512), so every planned shard must be occupied when no shard may
            // exceed 512 records. This exact capacity argument avoids retaining all source IDs in RAM.
            plan.file_count += shard_count;
            if (shard_count > 1U) {
                ++sharded_group_count;
                occupied_shard_count += shard_count;
            }
        }
        plan.function_signature_type_ids = std::move(function_signature_type_ids);
        plan.function_signature_wrapper_targets = std::move(function_signature_wrapper_targets);
        scan_progress.finish(source_rows_scanned, plan.file_count);
        count_span.attribute("recode.migration.type_header_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
            plan.file_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.namespace_inference_candidate_observations",
                             static_cast<std::int64_t>(std::min<std::uint64_t>(
                                 plan.namespace_inference_candidate_observations,
                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.namespace_inference_namespace_nodes",
                             static_cast<std::int64_t>(std::min<std::uint64_t>(
                                 plan.namespace_inference_namespace_nodes,
                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.namespace_inference_supported_prefixes",
                             static_cast<std::int64_t>(std::min<std::size_t>(
                                 plan.entity_namespace_plan.supported_prefix_count(),
                                 static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.namespace_inference_symbol_observations",
                             static_cast<std::int64_t>(std::min<std::uint64_t>(
                                 symbol_observations,
                                 static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.namespace_inference_elapsed_ms",
                             std::chrono::duration_cast<std::chrono::milliseconds>(
                                 std::chrono::steady_clock::now() - namespace_inference_started).count());
        count_span.attribute("recode.migration.type_header_source_group_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
            namespace_type_counts.size(),
            static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.type_header_sharded_group_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
            sharded_group_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.type_header_occupied_shard_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
            occupied_shard_count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.result("completed");
        return plan;
    }

    /// Computes progress denominators from primary tables, including namespace-grouped type headers and typed strings.
    /// @param catalog Validated MasterTable descriptors from the native GZF database reader.
    /// @param initialized_memory_count Exact count from a streaming Sub Memory Blocks pass.
    /// @param string_record_count Number of string-family rows discovered by a streaming Data-table pass.
    /// @param saved_reference_count Number of logical rows decoded from the Ghidra source-reference index.
    /// @param generated_source_file_count Namespace headers counted by a streaming manager-table pass.
    /// @return Exact expected entity count for each visible common family.
    [[nodiscard]] static std::map<std::string, std::uint64_t> progress_totals(
        const std::vector<GzfTableDescriptor>& catalog,
        std::uint64_t initialized_memory_count,
        std::uint64_t string_record_count,
        std::uint64_t saved_reference_count,
        std::uint64_t generated_source_file_count) {
        std::map<std::string, std::uint64_t> totals{{"program", 1U}};
        std::uint64_t reference_side_rows{};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || table.name == "Program" || table.name == "Metadata")
                continue;
            const auto kind = entity_kind(table.name);
            if (kind == "database_record" || kind == "reference_storage") {
                if (table.name.starts_with("FromBigRefList_"))
                    reference_side_rows = table.record_count > std::numeric_limits<std::uint64_t>::max() -
                            reference_side_rows
                        ? std::numeric_limits<std::uint64_t>::max()
                        : reference_side_rows + table.record_count;
                continue;
            }
            totals[kind] = table.record_count > std::numeric_limits<std::uint64_t>::max() - totals[kind]
                               ? std::numeric_limits<std::uint64_t>::max()
                               : totals[kind] + table.record_count;
        }
        totals["generated_source_file"] = generated_source_file_count;
        totals["string"] = string_record_count;
        totals["reference"] = reference_side_rows > std::numeric_limits<std::uint64_t>::max() - saved_reference_count
                                   ? std::numeric_limits<std::uint64_t>::max()
                                   : saved_reference_count + reference_side_rows;
        totals["memory_bytes"] = initialized_memory_count;
        return totals;
    }

    /// Adds the validated primary-row denominator for one named source table.
    /// @param catalog MasterTable descriptors discovered from the source Program.
    /// @param table_name Exact Ghidra table name whose streamed rows will be counted.
    /// @return Saturating sum of primary rows, excluding secondary index descriptors.
    [[nodiscard]] static std::uint64_t primary_table_record_count(
        const std::vector<GzfTableDescriptor>& catalog, std::string_view table_name) noexcept {
        std::uint64_t total{};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || table.name != table_name)
                continue;
            total = table.record_count > std::numeric_limits<std::uint64_t>::max() - total
                        ? std::numeric_limits<std::uint64_t>::max()
                        : total + table.record_count;
        }
        return total;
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

    /// Parses one address emitted by the GZF address decoder into the canonical project model.
    /// @param text Decoded memory address or opaque Ghidra address-map key.
    /// @return Typed address when the text is a supported address representation.
    [[nodiscard]] static std::optional<core::Address> parse_reference_address(std::string_view text) {
        constexpr std::string_view opaque_prefix{"ghidra-key:0x"};
        if (text.starts_with(opaque_prefix)) {
            const auto digits = text.substr(opaque_prefix.size());
            std::uint64_t offset{};
            const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
            if (error != std::errc{} || end != digits.data() + digits.size())
                return std::nullopt;
            return core::Address{core::AddressSpaceId{"ghidra-key"}, offset};
        }
        const auto marker = text.rfind("0x");
        if (marker == std::string_view::npos)
            return std::nullopt;
        const auto digits = text.substr(marker + 2U);
        std::uint64_t offset{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
        if (error != std::errc{} || end != digits.data() + digits.size())
            return std::nullopt;
        auto space = text.substr(0U, marker);
        if (space.ends_with(':'))
            space.remove_suffix(1U);
        return core::Address{core::AddressSpaceId{space.empty() ? "ram" : std::string{space}}, offset};
    }

    /// Preserves the prior JSON promotion's supported reference-kind mapping for migration compatibility.
    /// @param kind Source kind produced from the saved Ghidra RefType identifier.
    /// @return Canonical kind retained by the existing migration projection.
    [[nodiscard]] static core::ReferenceKind migration_reference_kind(core::ReferenceKind kind) noexcept {
        using Kind = core::ReferenceKind;
        switch (kind) {
        case Kind::fallthrough:
        case Kind::conditional_jump:
        case Kind::unconditional_jump:
        case Kind::conditional_call:
        case Kind::unconditional_call:
        case Kind::computed_jump:
        case Kind::computed_call:
        case Kind::indirection:
        case Kind::read:
        case Kind::write:
        case Kind::read_write:
        case Kind::read_indirect:
        case Kind::write_indirect:
        case Kind::read_write_indirect:
        case Kind::external_reference:
        case Kind::data_indirect:
        case Kind::parameter:
        case Kind::data:
            return kind;
        default:
            return Kind::data;
        }
    }

    /// Builds one provider-neutral directed reference from its checked Ghidra row facts.
    /// @param source_address Decoded source address owning the FROM REFS list.
    /// @param target_key Raw AddressMapDB key stored as the opposite endpoint.
    /// @param flags Source, primary, symbol, offset, and shift bits from the packed row.
    /// @param type_id Ghidra RefType ID stored in the packed row.
    /// @param operand_index Signed byte operand index; negative sentinels mean no specific operand.
    /// @param ordinal Stable index within this endpoint's source list or side table.
    /// @param symbol_id Optional Ghidra symbol identity retained by the relationship.
    /// @param offset_or_shift Optional big-endian offset or shift payload when the corresponding flag is set.
    /// @param address_decoder Source address map used for the saved target key.
    /// @return A typed canonical reference, or the first malformed-reference diagnostic.
    [[nodiscard]] static core::Result<core::Reference> build_reference(
        std::string_view source_address, std::uint64_t target_key, std::uint8_t flags,
        std::uint8_t type_id, std::int8_t operand_index, std::uint64_t ordinal,
        std::optional<std::uint64_t> symbol_id, std::optional<std::uint64_t> offset_or_shift,
        const GzfProgramAddressDecoder& address_decoder) {
        if (((flags & 0x04U) != 0U) && ((flags & 0x10U) != 0U))
            return std::unexpected(record_error(
                "A GZF reference cannot carry both an offset and a shift", "FROM REFS", std::to_string(ordinal)));
        const bool offset_reference = (flags & 0x04U) != 0U;
        const bool shift_reference = (flags & 0x10U) != 0U;
        if (offset_reference && !offset_or_shift)
            return std::unexpected(record_error(
                "A GZF offset reference has no saved offset value", "FROM REFS", std::to_string(ordinal)));
        if (shift_reference && (!offset_or_shift || *offset_or_shift > std::numeric_limits<std::uint32_t>::max()))
            return std::unexpected(record_error(
                "A GZF shifted reference has no valid shift value", "FROM REFS", std::to_string(ordinal)));
        const auto target_address = address_decoder.decode(target_key);
        const auto kind = reference_kind(type_id);
        const auto origin = reference_origin(flags);
        const bool external = target_address.starts_with("ghidra-key:");
        const std::string_view location_kind = external ? "external" : offset_reference ? "offset_memory"
                                                        : shift_reference ? "shifted_memory"
                                                        : type_id == 110U || type_id == 111U ? "stack" : "memory";
        const bool primary = (flags & 0x02U) != 0U;
        const auto source = parse_reference_address(source_address);
        if (!source)
            return std::unexpected(record_error(
                "A GZF reference has an invalid decoded source address", "FROM REFS", std::to_string(ordinal)));
        const auto target = parse_reference_address(target_address);
        core::Reference reference;
        reference.source = *source;
        reference.target = target;
        reference.kind = migration_reference_kind(kind);
        reference.origin = origin;
        reference.location_kind = external ? core::ReferenceLocationKind::external
                                   : offset_reference ? core::ReferenceLocationKind::offset_memory
                                   : shift_reference ? core::ReferenceLocationKind::shifted_memory
                                   : type_id == 110U || type_id == 111U ? core::ReferenceLocationKind::stack
                                                                        : core::ReferenceLocationKind::memory;
        reference.primary = primary;
        reference.external = external;
        // Ghidra persists exported entry points as EXTERNAL references whose source is the
        // special Address.EXT_FROM_ADDRESS sentinel in the Entry Point address space.
        // Keep that semantic bit so migrated FunctionSnapshots can be classified as exports.
        reference.entry_point = reference.kind == core::ReferenceKind::external_reference &&
                                source->space == "ghidra-key" &&
                                source->offset == std::numeric_limits<std::uint64_t>::max() - 1U;
        reference.provenance = "ghidra_gzf";
        if (symbol_id) {
            reference.target_entity = core::EntityId{"Symbols:" + std::to_string(*symbol_id)};
        }
        if (operand_index >= 0)
            reference.operand_index = static_cast<std::uint8_t>(operand_index);
        if (offset_reference)
            reference.offset = std::bit_cast<std::int64_t>(*offset_or_shift);
        if (shift_reference)
            reference.shift = static_cast<std::uint32_t>(*offset_or_shift);
        switch (reference.kind) {
        case core::ReferenceKind::read:
        case core::ReferenceKind::read_indirect:
            reference.access = core::ReferenceAccess::read;
            break;
        case core::ReferenceKind::write:
        case core::ReferenceKind::write_indirect:
            reference.access = core::ReferenceAccess::write;
            break;
        case core::ReferenceKind::read_write:
        case core::ReferenceKind::read_write_indirect:
            reference.access = core::ReferenceAccess::read_write;
            break;
        default:
            break;
        }
        return reference;
    }

    /// Builds and synchronously accepts one high-fan-out reference entity.
    /// @param source_address Decoded source address owning the side-table row.
    /// @param target_key Encoded target address stored in the side-table row.
    /// @param flags Persisted source, primary, and optional metadata bits.
    /// @param type_id Persisted Ghidra RefType value.
    /// @param operand_index Signed operand index, with negative values denoting no operand.
    /// @param ordinal Stable side-table row key within the source list.
    /// @param symbol_id Optional Symbol database key attached to the reference.
    /// @param offset_or_shift Optional serialized offset or shift value.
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
        auto reference = build_reference(
            source_address, target_key, flags, type_id, operand_index, ordinal,
            symbol_id, offset_or_shift, address_decoder);
        if (!reference)
            return std::unexpected(reference.error());
        MigrationEntity entity{"reference", "ghidra-reference-batch:" + std::to_string(ordinal), {}};
        entity.reference_batch.push_back(std::move(*reference));
        return emit(std::move(entity), accept, progress);
    }

    /// Visits every compact reference record in one Ghidra RefListV0 BinaryField without retaining the full list.
    /// @param row One primary FROM REFS record, including its count and encoded Ref Data.
    /// @param source_key Encoded address key owning this list, retained compactly in each emitted fact.
    /// @param accept Synchronous receiver that appends the next fact to the bounded transformation batch.
    /// @return Success after all encoded references are visited, or a malformed source-row diagnostic.
    [[nodiscard]] static core::Result<void> for_each_inline_reference_fact(
        const GzfDatabaseRecord& row, std::uint64_t source_key,
        const std::function<core::Result<void>(GzfReferenceFact)>& accept) {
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
            const auto accepted = accept(GzfReferenceFact{
                source_key, target_key, ordinal, symbol_id, offset_or_shift,
                flags, type_id, operand_index});
            if (!accepted)
                return accepted;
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
        telemetry::Span count_span{"migration.ghidra.gzf.count_references", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "project"};
        const auto count_started = std::chrono::steady_clock::now();
        std::uint64_t total{};
        std::uint64_t rows_scanned{};
        double decode_duration_ms{};
        std::size_t worker_count{1U};
        std::size_t peak_batch_accounted_bytes{};
        for (const auto& table : catalog) {
            if (table.indexed_column != -1 || table.name != "FROM REFS")
                continue;
            GzfScanProgress scan_progress{"reference_count", table.name, table.record_count,
                                           "logical_references_counted"};
            const auto requested_workers = recommended_raw_record_worker_count(table.record_count);
            std::uint64_t table_rows_scanned{};
            const auto counted = GzfDatabaseReader::for_each_table_record_parallel(
                database_path, table, requested_workers,
                [&](GzfDatabaseRecord row) -> core::Result<void> {
                    const auto count = unsigned_value(field_value(row.fields_json, "Number of Refs"));
                    if (!count || *count > std::numeric_limits<std::uint64_t>::max() - total)
                        return std::unexpected(record_error(
                            "A GZF source-reference list has an invalid or overflowing count", table.name, row.key));
                    total += *count;
                    ++rows_scanned;
                    scan_progress.advance(++table_rows_scanned, total);
                    return {};
                });
            if (!counted) {
                count_span.fail(counted.error(), "count_source_references");
                return std::unexpected(counted.error());
            }
            worker_count = std::max(worker_count, counted->worker_count);
            decode_duration_ms += counted->decode_duration_ms;
            peak_batch_accounted_bytes = std::max(peak_batch_accounted_bytes,
                                                  counted->peak_batch_accounted_bytes);
            scan_progress.finish(table_rows_scanned, total);
        }
        count_span.attribute("recode.migration.reference_count", static_cast<std::int64_t>(std::min<std::uint64_t>(
            total, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.source_rows_scanned", static_cast<std::int64_t>(std::min<std::uint64_t>(
            rows_scanned, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.attribute("recode.migration.reference_count_worker_count", static_cast<std::int64_t>(worker_count));
        count_span.attribute("recode.migration.reference_count_decode_duration_ms", decode_duration_ms);
        count_span.attribute("recode.migration.reference_count_peak_batch_accounted_bytes",
                             static_cast<std::int64_t>(peak_batch_accounted_bytes));
        count_span.attribute("recode.migration.reference_count_elapsed_ms",
                             std::chrono::duration<double, std::milli>(
                                 std::chrono::steady_clock::now() - count_started).count());
        count_span.result("completed");
        return total;
    }

    /// Reconstructs FileBytes one row at a time and writes each result to temporary disk-backed storage.
    /// @param database_path Expanded LocalBufferFile containing ChainedBuffer nodes.
    /// @param source_index Disk-backed primary rows and byte cache owned by this extraction.
    /// @return Success after all FileBytes rows are cached, or the first source/storage diagnostic.
    [[nodiscard]] static core::Result<void> stage_file_bytes(
        const std::filesystem::path& database_path, SourceRecordIndex& source_index,
        std::uint64_t total_rows) {
        const auto started = source_index.begin_artifact_writes();
        if (!started)
            return started;
        GzfScanProgress row_progress{"file_bytes_stage", "File Bytes", total_rows,
                                      "file_bytes_records_staged"};
        std::uint64_t rows_staged{};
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
            const auto bytes_started_at = std::chrono::steady_clock::now();
            auto last_bytes_progress = bytes_started_at;
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF saved file-byte reconstruction started",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"file_bytes_stage"}},
                           telemetry::Field{"recode.migration.source_table", std::string{"File Bytes"}},
                           telemetry::Field{"recode.migration.file_bytes_total",
                                            static_cast<std::int64_t>(std::min<std::uint64_t>(
                                                *size, static_cast<std::uint64_t>(
                                                           std::numeric_limits<std::int64_t>::max())))},
                           telemetry::Field{"recode.migration.chain_count",
                                            static_cast<std::int64_t>(original_ids->size())}});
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
                const auto now = std::chrono::steady_clock::now();
                if (now - last_bytes_progress >= std::chrono::seconds{3} && index + 1U < original_ids->size()) {
                    const auto percent = *size == 0U ? 100.0 : std::min(
                        100.0, static_cast<double>(contents.original.size()) * 100.0 / static_cast<double>(*size));
                    telemetry::log_required(
                        telemetry::Severity::info, "project", "GZF saved file-byte reconstruction progress",
                        std::array{telemetry::Field{"recode.migration.phase", std::string{"file_bytes_stage"}},
                                   telemetry::Field{"recode.migration.source_table", std::string{"File Bytes"}},
                                   telemetry::Field{"recode.migration.file_bytes_completed",
                                                    static_cast<std::int64_t>(contents.original.size())},
                                   telemetry::Field{"recode.migration.file_bytes_total",
                                                    static_cast<std::int64_t>(*size)},
                                   telemetry::Field{"recode.migration.chain_completed",
                                                    static_cast<std::int64_t>(index + 1U)},
                                   telemetry::Field{"recode.migration.chain_total",
                                                    static_cast<std::int64_t>(original_ids->size())},
                                   telemetry::Field{"recode.migration.progress_percent", percent},
                                   telemetry::Field{"recode.migration.elapsed_ms",
                                                    std::chrono::duration<double, std::milli>(
                                                        now - bytes_started_at).count()}});
                    last_bytes_progress = now;
                }
            }
            if (contents.original.size() != *size || contents.modified.size() != *size)
                return std::unexpected(record_error(
                    "The reconstructed GZF File Bytes length disagrees with its saved size", "File Bytes", row.key));
            const auto inserted = source_index.insert_file_bytes(row.key, contents.original, contents.modified);
            if (!inserted)
                return inserted;
            ++rows_staged;
            row_progress.advance(rows_staged, rows_staged);
            telemetry::log_required(
                telemetry::Severity::info, "project", "GZF saved file-byte reconstruction completed",
                std::array{telemetry::Field{"recode.migration.phase", std::string{"file_bytes_stage"}},
                           telemetry::Field{"recode.migration.source_table", std::string{"File Bytes"}},
                           telemetry::Field{"recode.migration.file_bytes_completed",
                                            static_cast<std::int64_t>(contents.original.size())},
                           telemetry::Field{"recode.migration.chain_completed",
                                            static_cast<std::int64_t>(original_ids->size())}});
            return {};
        });
        if (!scanned)
            return std::unexpected(scanned.error());
        row_progress.finish(rows_staged, rows_staged);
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
    /// @param total_rows Exact primary-row count from the validated MasterTable catalog.
    /// @return Exact byte-entity count announced to progress, or an index diagnostic.
    [[nodiscard]] static core::Result<std::uint64_t> count_initialized_memory_entities(
        SourceRecordIndex& source_index, std::uint64_t total_rows) {
        telemetry::Span count_span{"migration.ghidra.gzf.count_memory_ranges", telemetry::current_operation_id(),
                                   telemetry::SpanKind::internal, "project"};
        GzfScanProgress scan_progress{"memory_range_count", "Sub Memory Blocks", total_rows,
                                       "initialized_memory_ranges_found"};
        std::uint64_t count{};
        std::uint64_t rows_scanned{};
        const auto scanned = source_index.for_each_record(
            "Sub Memory Blocks", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto type = unsigned_value(field_value(row.fields_json, "Type"));
                if (type && (*type == 2U || *type == 4U))
                    ++count;
                scan_progress.advance(++rows_scanned, count);
                return {};
            });
        if (!scanned) {
            count_span.fail(scanned.error(), "count_memory_ranges");
            return std::unexpected(scanned.error());
        }
        scan_progress.finish(rows_scanned, count);
        count_span.attribute("recode.migration.initialized_memory_count", static_cast<std::int64_t>(std::min<
            std::uint64_t>(count, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        count_span.result("completed");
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
            if (const auto numeric_address = parse_default_space_address(*address)) {
                const auto cached = source_index.insert_memory_byte_range(*numeric_address, bytes);
                if (!cached)
                    return cached;
            }
            auto region_start = parse_reference_address(*address);
            if (!region_start || *length - 1U > std::numeric_limits<std::uint64_t>::max() - region_start->offset)
                return std::unexpected(record_error(
                    "An initialized GZF memory range has an invalid address extent", "Sub Memory Blocks", row.key));
            const auto flags = unsigned_value(field_value((**parent).fields_json, "Flags")).value_or(0U);
            const auto parent_name = field_value((**parent).fields_json, "Name");
            core::MemoryRegion region;
            region.id = core::EntityId{source_id("memory_bytes", row.key)};
            region.range = core::AddressRange{
                *region_start,
                core::Address{region_start->space, region_start->offset + *length - 1U}};
            region.name = parent_name.is_string() ? parent_name.get<std::string>() : "memory";
            region.permissions = core::MemoryPermissions{(flags & 0x4U) != 0U, (flags & 0x2U) != 0U,
                                                         (flags & 0x1U) != 0U};
            region.initialized = true;
            region.file_backed = *type == 4U;
            region.provenance = "ghidra_gzf";
            MigrationEntity entity;
            entity.kind = "memory_bytes";
            entity.source_id = region.id.value();
            entity.memory_region = contracts::MigrationMemoryRegion{std::move(region), std::move(owned_source_bytes)};
            return emit(std::move(entity), accept, progress);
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
    /// @return Decoded UTF-8 text and source byte length, or an empty optional when saved memory is unavailable.
    [[nodiscard]] static core::Result<std::optional<std::pair<std::string, std::size_t>>> read_string_literal(
        const GzfDatabaseRecord& row, const GzfProgramAddressDecoder& address_decoder,
        SourceRecordIndex& source_index, StringTypeResolver& string_types, bool little_endian) {
        const auto type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
        if (!type_id)
            return std::optional<std::pair<std::string, std::size_t>>{};
        const auto string_type = string_types.resolve(*type_id);
        if (!string_type)
            return std::unexpected(string_type.error());
        const auto address_key = parse_signed_key(row.key);
        if (!*string_type || !address_key)
            return std::optional<std::pair<std::string, std::size_t>>{};
        const auto& layout = **string_type;
        const auto address = parse_default_space_address(
            address_decoder.decode(static_cast<std::uint64_t>(*address_key)));
        if (!address)
            return std::optional<std::pair<std::string, std::size_t>>{};
        const auto segment_result = source_index.memory_byte_range_at(*address);
        if (!segment_result)
            return std::unexpected(segment_result.error());
        if (!*segment_result)
            return std::optional<std::pair<std::string, std::size_t>>{};
        auto segment = std::move(**segment_result);
        const auto begin = static_cast<std::size_t>(*address - segment.start_address);
        auto available = std::span<const std::uint8_t>{*segment.bytes}.subspan(begin);
        std::size_t unit_count = std::numeric_limits<std::size_t>::max();
        if (layout.length_prefix_bytes > 0U) {
            if (available.size() < layout.length_prefix_bytes)
                return std::optional<std::pair<std::string, std::size_t>>{};
            std::uint32_t prefix_length{};
            for (std::size_t index{}; index < layout.length_prefix_bytes; ++index) {
                const auto byte_index = little_endian ? index : layout.length_prefix_bytes - index - 1U;
                prefix_length |= static_cast<std::uint32_t>(available[index]) << (byte_index * 8U);
            }
            available = available.subspan(layout.length_prefix_bytes);
            unit_count = prefix_length;
            if (unit_count > available.size() / layout.code_unit_width)
                return std::optional<std::pair<std::string, std::size_t>>{};
        }
        const auto prefix_bytes = layout.length_prefix_bytes;
        std::size_t consumed_units{};
        bool terminated{};
        std::string text;
        std::vector<std::uint16_t> code_units;
        if (layout.code_unit_width == 1U) {
            for (const auto byte : available) {
                if (byte == 0U) {
                    terminated = true;
                    break;
                }
                append_utf8(text, byte);
                ++consumed_units;
            }
        } else if (layout.code_unit_width == 2U) {
            for (std::size_t offset{}; offset + 1U < available.size() && code_units.size() < unit_count;
                 offset += 2U) {
                const auto unit = little_endian
                                      ? static_cast<std::uint16_t>(available[offset]) |
                                            static_cast<std::uint16_t>(available[offset + 1U] << 8U)
                                      : static_cast<std::uint16_t>(available[offset + 1U]) |
                                            static_cast<std::uint16_t>(available[offset] << 8U);
                if (unit == 0U) {
                    terminated = true;
                    break;
                }
                code_units.push_back(unit);
            }
            consumed_units = code_units.size();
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
                if (code_point == 0U) {
                    terminated = true;
                    break;
                }
                if (code_point > 0x10ffffU || (code_point >= 0xd800U && code_point <= 0xdfffU))
                    code_point = 0xfffdU;
                append_utf8(text, code_point);
                ++decoded_units;
            }
            consumed_units = decoded_units;
        } else {
            return std::unexpected(record_error(
                "A GZF string datatype has an unsupported character width", "Data", row.key));
        }
        const auto content_bytes = consumed_units * layout.code_unit_width;
        const auto terminator_bytes = terminated && layout.length_prefix_bytes == 0U ? layout.code_unit_width : 0U;
        if (content_bytes > std::numeric_limits<std::size_t>::max() - prefix_bytes - terminator_bytes)
            return std::unexpected(record_error(
                "A GZF string byte length exceeds the host range", "Data", row.key));
        const auto source_byte_length = prefix_bytes + content_bytes + terminator_bytes;
        return std::optional<std::pair<std::string, std::size_t>>{
            std::pair{std::move(text), source_byte_length}};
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

    using GzfDynamicTypeResolver = std::optional<GzfDynamicTypeLayout> (*) (
        std::span<const std::uint8_t>, bool, std::uint64_t);

    /// Registers providers by Ghidra implementation class; the ordinary type model consumes their common layout.
    struct GzfDynamicTypeProvider final {
        /// Fully-qualified persisted Java class from Ghidra's Built-in datatypes table.
        std::string_view source_class_name;
        /// Resolves one bounded instance into a provider-neutral structure layout.
        GzfDynamicTypeResolver resolve{};
        /// True when Listing must resolve a separate layout for each address-backed instance.
        bool instance_layout_provider{};
    };

    /// Resolves a little- or big-endian 32-bit value from a bounded dynamic-type sample.
    /// @param bytes Instance bytes supplied by the saved GZF memory map.
    /// @param offset Byte offset of the requested value.
    /// @param big_endian Source Program byte order.
    /// @return Value only when the full four-byte range is available.
    [[nodiscard]] static std::optional<std::uint32_t> dynamic_type_u32(
        std::span<const std::uint8_t> bytes, std::size_t offset, bool big_endian) noexcept {
        if (offset > bytes.size() || bytes.size() - offset < 4U)
            return std::nullopt;
        std::uint32_t value{};
        for (std::size_t index{}; index < 4U; ++index) {
            const auto source_index = big_endian ? index : 3U - index;
            value = (value << 8U) | bytes[offset + source_index];
        }
        return value;
    }

    /// Resolves Ghidra's instance-dependent PE Rich table into its ordinary structure components.
    ///
    /// This is a provider for the persisted DynamicDataType implementation class, not a type-name override. It ports
    /// the bounded Rich/DanS scan from Ghidra's RichTable and emits the component list from PERichTableDataType.
    /// @param bytes At most 400 initialized bytes at the Data instance address.
    /// @param big_endian Source Program byte order used by Ghidra MemBuffer reads.
    /// @param source_type_id Persisted Built-in datatypes key used to make stable field IDs.
    /// @return A fixed layout only when the signatures, XOR pads, and record bounds are internally consistent.
    [[nodiscard]] static std::optional<GzfDynamicTypeLayout> resolve_rich_table_dynamic_layout(
        std::span<const std::uint8_t> bytes, bool big_endian, std::uint64_t source_type_id) {
        constexpr std::uint32_t rich_signature{0x68636952U};
        constexpr std::uint32_t pe_signature{0x00004550U};
        constexpr std::uint32_t dans_signature{0x536e6144U};
        constexpr std::size_t maximum_search_dwords{100U};
        constexpr std::size_t maximum_sample_bytes{maximum_search_dwords * 4U};
        bytes = bytes.first(std::min(bytes.size(), maximum_sample_bytes));

        std::optional<std::size_t> rich_offset;
        for (std::size_t offset{}; offset + 4U <= bytes.size() && offset / 4U < maximum_search_dwords;
             offset += 4U) {
            const auto value = dynamic_type_u32(bytes, offset, big_endian);
            if (!value)
                break;
            if (*value == rich_signature) {
                rich_offset = offset;
                break;
            }
            if (*value == pe_signature)
                break;
        }
        if (!rich_offset || *rich_offset > bytes.size() || bytes.size() - *rich_offset < 8U)
            return std::nullopt;

        const auto mask = dynamic_type_u32(bytes, *rich_offset + 4U, big_endian);
        if (!mask)
            return std::nullopt;
        std::optional<std::size_t> dans_offset;
        for (std::size_t offset = *rich_offset; offset >= 4U;) {
            offset -= 4U;
            const auto value = dynamic_type_u32(bytes, offset, big_endian);
            if (!value)
                break;
            if ((*value ^ *mask) == dans_signature) {
                dans_offset = offset;
                break;
            }
        }
        // Ghidra's Data item starts at the Rich table's DanS word; fields are laid out from that same base.
        if (!dans_offset || *dans_offset != 0U || *rich_offset < 16U || (*rich_offset - 16U) % 8U != 0U)
            return std::nullopt;
        for (std::size_t offset = 4U; offset < 16U; offset += 4U) {
            const auto padding = dynamic_type_u32(bytes, offset, big_endian);
            if (!padding || (*padding ^ *mask) != 0U)
                return std::nullopt;
        }

        const auto record_count = (*rich_offset - 16U) / 8U;
        const auto byte_length = *rich_offset + 8U;
        if (record_count > 0xffffffffU || byte_length > 0xffffffffU)
            return std::nullopt;
        std::uint32_t product_name_width{1U};
        for (auto remaining = record_count; remaining > 10U; remaining /= 10U)
            ++product_name_width;

        GzfDynamicTypeLayout layout;
        layout.byte_length = static_cast<std::uint32_t>(byte_length);
        layout.alignment = 4U;
        layout.fields = Json::array();
        layout.helper_types = Json::array();
        const std::string product_info_type_id{"ghidra.dynamic.PERichTableDataType.ProductInfo"};
        const std::string rich_record_type_id{"ghidra.dynamic.PERichTableDataType.MSRichRecord"};
        const std::string product_id_type_id{"ghidra.dynamic.PERichTableDataType.MSProductID"};
        const std::string build_number_type_id{"ghidra.dynamic.PERichTableDataType.MSProductBuildNumber"};
        const std::string object_count_type_id{"ghidra.dynamic.PERichTableDataType.RichObjectCount"};
        const auto add_field = [&](std::string name, std::string_view type_id, std::uint32_t offset,
                                   std::uint32_t length, std::uint32_t ordinal, std::string comment = {}) {
            layout.fields.push_back(Json{
                {"id", "ghidra.dynamic.field." + std::to_string(source_type_id) + "." +
                           std::to_string(ordinal)},
                {"name", std::move(name)}, {"type_id", type_id}, {"offset", offset}, {"length", length},
                {"bit_offset", 0U}, {"bit_size", 0U}, {"ordinal", ordinal}, {"comment", std::move(comment)},
            });
        };
        add_field("field0", "type.uint4", 0U, 4U, 0U, "DanS signature encoded with the Rich mask");
        add_field("__pad0", "type.uint4", 4U, 4U, 1U, "XOR-encoded zero padding");
        add_field("__pad1", "type.uint4", 8U, 4U, 2U, "XOR-encoded zero padding");
        add_field("__pad2", "type.uint4", 12U, 4U, 3U, "XOR-encoded zero padding");
        for (std::size_t index{}; index < record_count; ++index) {
            std::array<char, 32U> digits{};
            const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), index);
            if (error != std::errc{})
                return std::nullopt;
            std::string name{"product_"};
            const auto digits_count = static_cast<std::size_t>(end - digits.data());
            if (digits_count < product_name_width)
                name.append(product_name_width - digits_count, '0');
            name.append(digits.data(), end);
            const auto offset = static_cast<std::uint32_t>(16U + index * 8U);
            const auto product_info = dynamic_type_u32(bytes, offset, big_endian);
            const auto object_count = dynamic_type_u32(bytes, offset + 4U, big_endian);
            if (!product_info || !object_count)
                return std::nullopt;
            add_field(std::move(name), rich_record_type_id, offset, 8U, static_cast<std::uint32_t>(4U + index),
                      "MSRichRecord");
        }
        const auto signature_offset = static_cast<std::uint32_t>(*rich_offset);
        const auto signature_ordinal = static_cast<std::uint32_t>(4U + record_count);
        add_field("signature", "type.uint4", signature_offset, 4U, signature_ordinal, "Rich signature");
        add_field("mask", "type.uint4", signature_offset + 4U, 4U, signature_ordinal + 1U, "Rich XOR mask");

        const auto helper_field = [&](std::string_view id, std::string name, std::string_view type_id,
                                      std::uint32_t offset, std::uint32_t length, std::uint32_t ordinal) {
            return Json{{"id", id}, {"name", std::move(name)}, {"type_id", type_id}, {"offset", offset},
                        {"length", length}, {"bit_offset", 0U}, {"bit_size", 0U}, {"ordinal", ordinal},
                        {"comment", "Reconstructed from Ghidra's dynamic Rich datatype implementation"}};
        };
        const auto helper_type = [&](std::string id, std::string name, std::string kind, std::uint32_t size,
                                     std::uint32_t alignment, Json fields) {
            layout.helper_types.push_back(Json{
                {"id", std::move(id)}, {"path", ""}, {"name", std::move(name)}, {"namespace_name", "PE"},
                {"kind", std::move(kind)}, {"size", size}, {"alignment", alignment},
                {"signed_value", false}, {"element_type", ""}, {"element_count", 0U},
                {"fields", std::move(fields)}, {"enum_values", Json::array()}, {"function_signature", nullptr},
                {"source_archive", "ghidra.gzf"},
                {"comment", "Runtime-only datatype reconstructed from Ghidra's dynamic Rich table provider"},
                {"file_id", ""},
            });
        };
        helper_type(product_id_type_id, "MSProductID", "unsigned_integer", 2U, 2U, Json::array());
        helper_type(build_number_type_id, "MSProductBuildNumber", "unsigned_integer", 2U, 2U, Json::array());
        helper_type(object_count_type_id, "RichObjectCount", "unsigned_integer", 4U, 4U, Json::array());
        helper_type(product_info_type_id, "ProductInfo", "structure", 4U, 2U,
                    Json::array({helper_field("ghidra.dynamic.field.PERichTableDataType.ProductInfo.product",
                                              "product", product_id_type_id, 0U, 2U, 0U),
                                 helper_field("ghidra.dynamic.field.PERichTableDataType.ProductInfo.buildNumber",
                                              "buildNumber", build_number_type_id, 2U, 2U, 1U)}));
        helper_type(rich_record_type_id, "MSRichRecord", "structure", 8U, 4U,
                    Json::array({helper_field("ghidra.dynamic.field.PERichTableDataType.MSRichRecord.productInfo",
                                              "productInfo", product_info_type_id, 0U, 4U, 0U),
                                 helper_field("ghidra.dynamic.field.PERichTableDataType.MSRichRecord.objectCount",
                                              "objectCount", object_count_type_id, 4U, 4U, 1U)}));
        return layout;
    }

    /// Finds a Ghidra dynamic datatype provider by persisted implementation class.
    /// @param source_class_name Fully-qualified Java class stored in the Built-in datatypes row.
    /// @return Registered provider, or null when this importer has no layout resolver for the class.
    [[nodiscard]] static const GzfDynamicTypeProvider* dynamic_type_provider(
        std::string_view source_class_name) noexcept {
        static constexpr std::array providers{
            GzfDynamicTypeProvider{
                "ghidra.app.util.bin.format.pe.rich.PERichTableDataType", &resolve_rich_table_dynamic_layout, false},
            GzfDynamicTypeProvider{
                "ghidra.app.util.bin.format.pe.PEx64UnwindInfoDataType", nullptr, true},
        };
        const auto found = std::ranges::find(providers, source_class_name, &GzfDynamicTypeProvider::source_class_name);
        return found == providers.end() ? nullptr : &*found;
    }

    /// Checks whether two dynamic instances have the same reusable declaration shape.
    ///
    /// Ghidra's dynamic components may carry per-instance value comments. Those comments do not change the C++ type
    /// shape and therefore must not make otherwise compatible instances conflict.
    [[nodiscard]] static bool dynamic_type_layout_shapes_match(
        const GzfDynamicTypeLayout& left, const GzfDynamicTypeLayout& right) {
        if (left.byte_length != right.byte_length || left.alignment != right.alignment ||
            !left.fields.is_array() || !right.fields.is_array() || left.fields.size() != right.fields.size() ||
            left.helper_types != right.helper_types)
            return false;
        constexpr std::array<std::string_view, 8U> shape_keys{
            "name", "type_id", "offset", "length", "bit_offset", "bit_size", "ordinal", "id"};
        for (std::size_t index{}; index < left.fields.size(); ++index)
            for (const auto key : shape_keys)
                if (!left.fields[index].contains(key) || !right.fields[index].contains(key) ||
                    left.fields[index][key] != right.fields[index][key])
                    return false;
        return true;
    }

    /// Reads a bounded dynamic-type sample directly from the one staged memory sub-block containing its address.
    ///
    /// This avoids waiting for full memory-entity streaming or retaining whole initialized blocks in RAM. FileBytes
    /// samples use indexed SQLite slices; DBBuffer samples are capped to a short prefix before copying the requested
    /// window. Only a dynamic Data instance triggers this scan of the already staged sub-block metadata.
    /// @param database_path Expanded GZF database needed for BufferSubMemoryBlock data.
    /// @param source_index Indexed Memory Blocks, Sub Memory Blocks, and File Bytes rows.
    /// @param address_decoder Ghidra AddressMapDB decoder for the Data item address and block ranges.
    /// @param target Data instance address in the default RAM space.
    /// @return Up to 400 bytes, or no sample when the address is not in initialized source memory.
    [[nodiscard]] static core::Result<std::optional<GzfDynamicTypeSample>> dynamic_type_sample_at_address(
        const std::filesystem::path& database_path, SourceRecordIndex& source_index,
        const GzfProgramAddressDecoder& address_decoder, const core::Address& target) {
        constexpr std::size_t maximum_dynamic_sample_bytes{400U};
        constexpr std::uint64_t maximum_database_buffer_prefix{64U * 1024U};
        std::optional<GzfDynamicTypeSample> sample;
        const auto scanned = source_index.for_each_record(
            "Sub Memory Blocks", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                if (sample)
                    return {};
                const auto block_type = unsigned_value(field_value(row.fields_json, "Type"));
                const auto parent_id = unsigned_value(field_value(row.fields_json, "Parent ID"));
                const auto length = unsigned_value(field_value(row.fields_json, "Length"));
                const auto block_offset = unsigned_value(field_value(row.fields_json, "Starting Offset"));
                const auto source_id = unsigned_value(field_value(row.fields_json, "Source ID"));
                const auto source_offset = unsigned_value(field_value(row.fields_json, "Source Address/Offset"));
                if (!block_type || (*block_type != 2U && *block_type != 4U) || !parent_id || !length ||
                    *length == 0U || !block_offset || !source_id || !source_offset)
                    return {};
                const auto parent = source_index.find_record("Memory Blocks", std::to_string(*parent_id));
                if (!parent)
                    return std::unexpected(parent.error());
                if (!*parent)
                    return {};
                const auto parent_start = unsigned_value(field_value((**parent).fields_json, "Start Address"));
                if (!parent_start)
                    return {};
                const auto block_address = add_address_offset(address_decoder.decode(*parent_start), *block_offset);
                if (!block_address)
                    return {};
                const auto block_start = parse_default_space_address(*block_address);
                if (!block_start || target.space != "ram" || target.offset < *block_start ||
                    target.offset - *block_start >= *length)
                    return {};
                const auto displacement = target.offset - *block_start;
                const auto count = static_cast<std::size_t>(std::min<std::uint64_t>(
                    maximum_dynamic_sample_bytes, *length - displacement));
                std::vector<std::uint8_t> bytes;
                if (*block_type == 4U) {
                    if (*source_offset > std::numeric_limits<std::uint64_t>::max() - displacement)
                        return {};
                    auto source_bytes = source_index.read_file_bytes_range(
                        std::to_string(*source_id), *source_offset + displacement, count);
                    if (!source_bytes)
                        return std::unexpected(source_bytes.error());
                    bytes = std::move(*source_bytes);
                } else {
                    if (*source_id > static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()) ||
                        *source_offset != 0U || displacement > maximum_database_buffer_prefix ||
                        count > maximum_database_buffer_prefix - displacement)
                        return {};
                    const auto required_prefix = static_cast<std::size_t>(displacement + count);
                    auto source_bytes = GzfChainedBufferReader::read_database_buffer(
                        database_path, static_cast<std::int32_t>(*source_id), required_prefix);
                    if (!source_bytes)
                        return std::unexpected(source_bytes.error());
                    bytes.assign(source_bytes->begin() + static_cast<std::ptrdiff_t>(displacement),
                                 source_bytes->begin() + static_cast<std::ptrdiff_t>(required_prefix));
                }
                GzfDynamicTypeSample resolved_sample;
                resolved_sample.size = std::min(bytes.size(), resolved_sample.values.size());
                std::ranges::copy(std::span{bytes}.first(resolved_sample.size), resolved_sample.values.begin());
                sample = std::move(resolved_sample);
                return {};
            });
        if (!scanned)
            return std::unexpected(scanned.error());
        return sample;
    }

    /// Builds one bounded immutable lookup for the type identity/name fields repeated by Ghidra Data rows.
    /// @param source_index Committed disk-backed datatype tables from the inspected Program database.
    /// @param builtin_type_widths Source ABI widths used to recognize aliases with omitted serialized lengths.
    /// @return Canonical IDs and retained names for at most 131,072 source datatypes, or an index diagnostic.
    [[nodiscard]] static core::Result<GzfDataTypeLookup> build_data_type_lookup(
        const std::filesystem::path& database_path, const std::vector<GzfTableDescriptor>& catalog,
        const GzfProgramAddressDecoder& address_decoder, bool source_big_endian,
        SourceRecordIndex& source_index, const GzfBuiltinTypeWidths& builtin_type_widths) {
        static constexpr std::array<std::string_view, 7U> type_tables{
            "Built-in datatypes", "Typedefs", "Arrays", "Pointers", "Composite Data Types",
            "Function Definitions", "Enumeration Data Types"};
        GzfDataTypeLookup lookup;
        lookup.entries.reserve(maximum_data_type_lookup_entries);
        std::size_t retained_name_bytes{};
        for (const auto table_name : type_tables) {
            const auto scanned = source_index.for_each_record(table_name, [&](const GzfDatabaseRecord& row) {
                std::uint64_t type_id{};
                const auto [unsigned_end, unsigned_error] =
                    std::from_chars(row.key.data(), row.key.data() + row.key.size(), type_id);
                if (unsigned_error != std::errc{} || unsigned_end != row.key.data() + row.key.size()) {
                    const auto signed_id = parse_signed_key(row.key);
                    if (!signed_id)
                        return core::Result<void>{std::unexpected(record_error(
                            "A staged GZF datatype has a nonnumeric primary key", table_name, row.key))};
                    type_id = std::bit_cast<std::uint64_t>(*signed_id);
                }

                if (lookup.entries.contains(type_id))
                    return core::Result<void>{};
                if (lookup.entries.size() >= maximum_data_type_lookup_entries) {
                    // Continue scanning so completeness reflects IDs omitted after the cap, not merely the row count.
                    lookup.complete = false;
                    return core::Result<void>{};
                }
                const auto name_value = field_value(row.fields_json, "Name");
                GzfResolvedDataType resolved;
                const auto canonical_builtin = table_name == "Built-in datatypes"
                                                   ? canonical_builtin_type_identity(
                                                         row, builtin_type_widths)
                                                   : std::nullopt;
                resolved.canonical_identity = canonical_builtin.value_or("ghidra.type." + std::to_string(type_id));
                auto byte_length = nonnegative_value(field_value(row.fields_json, "Length"))
                                       .value_or(nonnegative_value(field_value(row.fields_json, "Size")).value_or(0U));
                if (table_name == "Built-in datatypes" && byte_length == 0U) {
                    const auto class_name = field_value(row.fields_json, "Class Name");
                    const auto type_name = field_value(row.fields_json, "Name");
                    if (class_name.is_string() && type_name.is_string())
                        if (const auto inferred = builtin_type_size(class_name.get_ref<const std::string&>(),
                                                                    type_name.get_ref<const std::string&>(),
                                                                    builtin_type_widths))
                            byte_length = *inferred;
                }
                if (table_name == "Built-in datatypes") {
                    const auto class_name = field_value(row.fields_json, "Class Name");
                    if (class_name.is_string())
                        resolved.source_class_name = class_name.get<std::string>();
                }
                if (table_name == "Arrays") {
                    const auto dimension = unsigned_value(field_value(row.fields_json, "Dimension")).value_or(0U);
                    const auto element_type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
                    resolved.is_array = true;
                    resolved.referenced_element_count = static_cast<std::uint32_t>(
                        std::min<std::uint64_t>(dimension, 0xffffffffU));
                    if (element_type_id) {
                        resolved.referenced_type_id = *element_type_id;
                        resolved.has_referenced_type = true;
                    }
                    if (byte_length != 0U && dimension != 0U)
                        byte_length = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                            static_cast<std::uint64_t>(byte_length) * dimension, 0xffffffffU));
                } else if (table_name == "Typedefs") {
                    if (const auto target_type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"))) {
                        resolved.referenced_type_id = *target_type_id;
                        resolved.referenced_element_count = 1U;
                        resolved.has_referenced_type = true;
                    }
                }
                if (table_name == "Pointers" && byte_length > 16U)
                    byte_length = 0U;
                resolved.byte_length = static_cast<std::uint32_t>(std::min<std::uint64_t>(byte_length, 0xffffffffU));
                if (name_value.is_string() && !name_value.get<std::string>().empty()) {
                    const auto& name = name_value.get_ref<const std::string&>();
                    if (name.size() <= maximum_data_type_name_bytes - retained_name_bytes) {
                        resolved.source_name = name;
                        retained_name_bytes += name.size();
                    } else {
                        // Keep identity-only metadata when the aggregate name budget is exhausted; the indexed
                        // resolver retrieves the exact oversized spelling on demand for affected rows.
                        resolved.source_name_requires_lookup = true;
                    }
                }
                lookup.entries.emplace(type_id, std::move(resolved));
                return core::Result<void>{};
            });
            if (!scanned)
                return std::unexpected(scanned.error());
        }

        // Ghidra's Arrays table stores an element Length only for dynamic element types. Fixed element widths are
        // derived by ArrayDB from the referenced type's aligned length, so restore missing widths from this catalog.
        // The bounded walk also resolves typedef-wrapped and nested fixed arrays without issuing per-type SQL probes.
        static constexpr std::size_t maximum_array_element_type_depth{64U};
        for (auto& [type_id, resolved] : lookup.entries) {
            if (!resolved.is_array || resolved.byte_length != 0U)
                continue;
            std::array<std::uint64_t, maximum_array_element_type_depth> chain{};
            std::size_t chain_size{};
            auto current_id = type_id;
            std::uint64_t element_size{};
            for (std::size_t depth{}; depth < maximum_array_element_type_depth; ++depth) {
                const auto current = lookup.entries.find(current_id);
                if (current == lookup.entries.end())
                    break;
                if (current->second.byte_length != 0U) {
                    element_size = current->second.byte_length;
                    break;
                }
                if (!current->second.has_referenced_type || current->second.referenced_element_count == 0U ||
                    std::ranges::find(std::span{chain}.first(chain_size), current_id) !=
                        std::span{chain}.first(chain_size).end())
                    break;
                chain[chain_size++] = current_id;
                current_id = current->second.referenced_type_id;
            }
            const bool root_in_chain = chain_size != 0U && chain[0U] == type_id;

            while (chain_size != 0U) {
                const auto chain_id = chain[--chain_size];
                const auto current = lookup.entries.find(chain_id);
                if (current == lookup.entries.end()) {
                    element_size = 0U;
                    continue;
                }
                const auto count = current->second.referenced_element_count;
                if (element_size == 0U || count == 0U ||
                    element_size > std::numeric_limits<std::uint32_t>::max() / count) {
                    element_size = 0U;
                    if (current->second.is_array)
                        ++lookup.unresolved_array_sizes;
                    continue;
                }
                element_size *= count;
                current->second.byte_length = static_cast<std::uint32_t>(element_size);
                if (current->second.is_array)
                    ++lookup.inferred_array_sizes;
            }
            if (!root_in_chain && resolved.byte_length == 0U)
                ++lookup.unresolved_array_sizes;
        }

        const bool has_dynamic_providers = std::ranges::any_of(lookup.entries, [](const auto& entry) {
            const auto* provider = dynamic_type_provider(entry.second.source_class_name);
            return provider != nullptr && provider->resolve != nullptr;
        });
        if (!has_dynamic_providers)
            return lookup;
        const auto data_table = std::ranges::find_if(catalog, [](const GzfTableDescriptor& table) {
            return table.indexed_column == -1 && table.name == "Data";
        });
        if (data_table == catalog.end())
            return lookup;
        const auto scanned = GzfDatabaseReader::for_each_table_record(
            database_path, *data_table, [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto source_type_id = unsigned_value(field_value(row.fields_json, "Data Type ID"));
                if (!source_type_id)
                    return {};
                const auto resolved = lookup.entries.find(*source_type_id);
                if (resolved == lookup.entries.end())
                    return {};
                const auto* provider = dynamic_type_provider(resolved->second.source_class_name);
                if (provider == nullptr || provider->resolve == nullptr)
                    return {};
                ++lookup.dynamic_data_instances_seen;
                const auto signed_key = parse_signed_key(row.key);
                if (!signed_key) {
                    ++lookup.dynamic_data_instances_unresolved;
                    return {};
                }
                const auto address = address_decoder.decode_address(std::bit_cast<std::uint64_t>(*signed_key));
                if (address.space != "ram") {
                    ++lookup.dynamic_data_instances_unresolved;
                    return {};
                }
                auto sample = dynamic_type_sample_at_address(
                    database_path, source_index, address_decoder, address);
                if (!sample)
                    return std::unexpected(sample.error());
                if (!*sample) {
                    ++lookup.dynamic_data_instances_unresolved;
                    return {};
                }
                const auto layout = provider->resolve(
                    std::span{(**sample).values}.first((**sample).size), source_big_endian, *source_type_id);
                if (!layout) {
                    ++lookup.dynamic_data_instances_unresolved;
                    return {};
                }
                ++lookup.dynamic_data_instances_resolved;
                if (resolved->second.dynamic_layout_conflict)
                    return {};
                if (!resolved->second.dynamic_layout) {
                    resolved->second.byte_length = layout->byte_length;
                    resolved->second.dynamic_layout = *layout;
                } else if (!dynamic_type_layout_shapes_match(*resolved->second.dynamic_layout, *layout)) {
                    resolved->second.dynamic_layout.reset();
                    resolved->second.byte_length = 0U;
                    resolved->second.dynamic_layout_conflict = true;
                    ++lookup.dynamic_layout_conflicts;
                }
                return {};
            });
        if (!scanned)
            return std::unexpected(scanned.error());
        return lookup;
    }

    /// Preloads the small convention table so function conversion does not seek SQLite once per saved function.
    /// @param source_index Committed source index containing Ghidra's Calling Conventions manager table.
    /// @return Bounded ID-to-name map; IDs beyond the cap remain resolvable through the indexed fallback.
    [[nodiscard]] static core::Result<GzfCallingConventionLookup> build_calling_convention_lookup(
        SourceRecordIndex& source_index) {
        GzfCallingConventionLookup lookup;
        lookup.entries.reserve(maximum_calling_convention_lookup_entries);
        const auto scanned = source_index.for_each_record(
            "Calling Conventions", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                std::uint64_t convention_id{};
                const auto [end, error] =
                    std::from_chars(row.key.data(), row.key.data() + row.key.size(), convention_id);
                if (error != std::errc{} || end != row.key.data() + row.key.size())
                    return {};
                if (lookup.entries.contains(convention_id))
                    return {};
                if (lookup.entries.size() >= maximum_calling_convention_lookup_entries) {
                    lookup.complete = false;
                    return {};
                }
                const auto name = field_value(row.fields_json, "Name");
                if (name.is_string())
                    lookup.entries.try_emplace(convention_id, name.get<std::string>());
                return {};
            });
        if (!scanned)
            return std::unexpected(scanned.error());
        return lookup;
    }

    /// Resolves function signature IDs from the already-built immutable datatype catalog when it contains them.
    /// @param source_index Indexed source rows used as the exact fallback for IDs outside the bounded catalog.
    /// @param data_type_lookup Immutable datatype identities shared with Data normalization.
    /// @param type_id Saved datatype identity referenced by one function return or parameter.
    /// @param cache_hits Atomic aggregate count of datatype IDs found in the immutable map.
    /// @param catalog_misses Atomic count of absent IDs resolved from a complete table scan without querying SQLite.
    /// @param fallback_lookups Atomic aggregate count of IDs absent from the catalog.
    /// @return Canonical type identity, or a source-index diagnostic from the fallback resolver.
    [[nodiscard]] static core::Result<std::string> function_type_identity(
        SourceRecordIndex& source_index, const GzfDataTypeLookup& data_type_lookup, std::uint64_t type_id,
        std::atomic<std::uint64_t>& cache_hits, std::atomic<std::uint64_t>& catalog_misses,
        std::atomic<std::uint64_t>& fallback_lookups) {
        // Ghidra reserves the signed datatype ID -1 for a null type; its unsigned archive representation is not a
        // missing user datatype and must retain ReCode's canonical void identity in this complete-catalog fast path.
        if (std::bit_cast<std::int64_t>(type_id) == -1) {
            source_index.cache_type_identity(type_id, "type.void");
            return std::string{"type.void"};
        }
        if (const auto found = data_type_lookup.entries.find(type_id);
            found != data_type_lookup.entries.end()) {
            cache_hits.fetch_add(1U, std::memory_order_relaxed);
            return found->second.canonical_identity;
        }
        if (data_type_lookup.complete) {
            // A full scan proves the ID is absent; the existing resolver would repeat seven empty table probes
            // before returning this same deterministic identity for every occurrence.
            catalog_misses.fetch_add(1U, std::memory_order_relaxed);
            return "ghidra.type." + std::to_string(type_id);
        }
        fallback_lookups.fetch_add(1U, std::memory_order_relaxed);
        return canonical_type_identity(source_index, type_id);
    }

    /// Resolves one datatype relationship through the shared bounded catalog, with an indexed fallback if needed.
    /// @param source_index Disk-backed Ghidra datatype tables used when the bounded catalog is incomplete.
    /// @param data_type_lookup Immutable identities built for the current archive.
    /// @param type_id Saved datatype identity referenced by a datatype component or signature.
    /// @return Canonical ReCode identity for built-in aliases, or the stable imported Ghidra identity.
    [[nodiscard]] static core::Result<std::string> resolved_data_type_identity(
        SourceRecordIndex& source_index, const GzfDataTypeLookup* data_type_lookup, std::uint64_t type_id) {
        if (std::bit_cast<std::int64_t>(type_id) == -1)
            return std::string{"type.void"};
        if (data_type_lookup != nullptr) {
            if (const auto found = data_type_lookup->entries.find(type_id);
                found != data_type_lookup->entries.end())
                return found->second.canonical_identity;
            if (data_type_lookup->complete)
                return "ghidra.type." + std::to_string(type_id);
        }
        return canonical_type_identity(source_index, type_id);
    }

    /// Resolves one persisted datatype ID to its stable cross-table migration identity.
    /// @param source_index Disk-backed Ghidra datatype tables used for ID validation and builtin recognition.
    /// @param type_id Unsigned ID stored in a Data, Symbol, function, or datatype relationship.
    /// @return Stable shared identity, using ReCode's canonical void ID when the source type is void.
    [[nodiscard]] static core::Result<std::string> canonical_type_identity(
        SourceRecordIndex& source_index, std::uint64_t type_id) {
        if (const auto cached = source_index.cached_type_identity(type_id); cached)
            return *cached;
        // Ghidra's NULL_DATATYPE_ID is signed -1. The archive stores it through unsigned key paths, so normalize it
        // before probing datatype tables or synthesizing a `ghidra.type.<id>` identity.
        if (std::bit_cast<std::int64_t>(type_id) == -1) {
            source_index.cache_type_identity(type_id, "type.void");
            return std::string{"type.void"};
        }
        static constexpr std::array<std::string_view, 7U> type_tables{
            "Built-in datatypes", "Typedefs", "Arrays", "Pointers", "Composite Data Types",
            "Function Definitions", "Enumeration Data Types"};
        const auto unsigned_key = std::to_string(type_id);
        const auto signed_id = std::bit_cast<std::int64_t>(type_id);
        const auto signed_key = signed_id < 0 ? std::to_string(signed_id) : std::string{};
        for (const auto table_name : type_tables) {
            auto row = source_index.find_record(table_name, unsigned_key);
            if (!row)
                return std::unexpected(row.error());
            if (!*row && signed_id < 0) {
                row = source_index.find_record(table_name, signed_key);
                if (!row)
                    return std::unexpected(row.error());
            }
            if (!*row)
                continue;
            if (table_name == "Built-in datatypes") {
                const auto name = field_value((**row).fields_json, "Name");
                const auto class_name = field_value((**row).fields_json, "Class Name");
                if ((name.is_string() && name.get<std::string>() == "void") ||
                    (class_name.is_string() && class_name.get<std::string>().find("VoidDataType") !=
                                                     std::string::npos)) {
                    source_index.cache_type_identity(type_id, "type.void");
                    return std::string{"type.void"};
                }
            }
            auto identity = "ghidra.type." + unsigned_key;
            source_index.cache_type_identity(type_id, identity);
            return identity;
        }
        // Unknown references still receive a deterministic identity so incomplete source schemas remain inspectable.
        auto identity = "ghidra.type." + unsigned_key;
        source_index.cache_type_identity(type_id, identity);
        return identity;
    }

    /// Resolves one category parent chain to ReCode's namespace spelling while bounding malformed cycles.
    /// @param source_index Disk-backed Categories rows available during typed datatype normalization.
    /// @param category_id Ghidra category ID from a datatype row, with zero naming the global category.
    /// @return Category path joined by `::`, empty for the global category, or a corrupt parent-chain diagnostic.
    [[nodiscard]] static core::Result<std::string> resolve_category_path(
        SourceRecordIndex& source_index, std::uint64_t category_id) {
        if (const auto cached = source_index.cached_category_path(category_id); cached)
            return *cached;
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
            if (!*row) {
                source_index.cache_category_path(category_id, {});
                return std::string{};
            }
            const auto name = field_value((**row).fields_json, "Name");
            const auto parent = unsigned_value(field_value((**row).fields_json, "Parent ID"));
            if (!name.is_string() || name.get<std::string>().empty() || !parent) {
                source_index.cache_category_path(category_id, {});
                return std::string{};
            }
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
        source_index.cache_category_path(category_id, path);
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
        if (class_name.find("UndefinedDataType") != std::string_view::npos ||
            class_name.find("Undefined1DataType") != std::string_view::npos || name == "undefined" ||
            name == "undefined1" ||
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
        // WideCharDataType also contains the substring `CharDataType`; handle it before the generic byte/char
        // branches so a Windows wchar_t with an omitted serialized size receives the target ABI width.
        if (class_name.find("WideCharDataType") != std::string_view::npos || name == "wchar_t")
            return widths.wide_character_size;
        if (class_name.find("ShortDataType") != std::string_view::npos ||
            class_name.find("UnsignedShortDataType") != std::string_view::npos)
            return 2U;
        if (class_name.find("ByteDataType") != std::string_view::npos ||
            class_name.find("CharDataType") != std::string_view::npos ||
            class_name.find("SignedCharDataType") != std::string_view::npos ||
            class_name.find("UnsignedCharDataType") != std::string_view::npos)
            return 1U;
        if (class_name.find("FloatDataType") != std::string_view::npos || name == "float" || name == "float4")
            return 4U;
        if (class_name.find("DoubleDataType") != std::string_view::npos || name == "double" || name == "float8")
            return 8U;
        if (class_name.find("WideCharDataType") != std::string_view::npos || name == "wchar_t")
            return widths.wide_character_size;
        if (class_name.find("GuidDataType") != std::string_view::npos || name == "GUID")
            return 16U;
        return std::nullopt;
    }

    /// Resolves Ghidra's scalar built-ins to the canonical ReCode identities when the ABI and signedness match.
    /// @param row One persisted Ghidra Built-in datatypes row.
    /// @param widths Source ABI widths used when the row omits its serialized length.
    /// @return Canonical built-in ID for a shared scalar, or no value when the type must remain imported.
    [[nodiscard]] static std::optional<std::string> canonical_builtin_type_identity(
        const GzfDatabaseRecord& row, const GzfBuiltinTypeWidths& widths) {
        const auto name_value = field_value(row.fields_json, "Name");
        const auto class_value = field_value(row.fields_json, "Class Name");
        const auto name = name_value.is_string() ? name_value.get_ref<const std::string&>() : std::string{};
        const auto class_name = class_value.is_string() ? class_value.get_ref<const std::string&>() : std::string{};
        // Wide-character identity is semantically different from a fixed-width integer of the same ABI size. Keep
        // wchar_t/wchar16/wchar32 as imported Ghidra built-ins so signatures such as wcsncmp remain wide pointers.
        if (name == "wchar_t" || name == "wchar16" || name == "wchar32" ||
            class_name.find("WideChar") != std::string::npos)
            return std::nullopt;
        if (name == "void" || class_name.find("VoidDataType") != std::string::npos)
            return "type.void";

        // Keep the nominal Windows LLP64 `long` spellings as imported identities. Although their width is four
        // bytes, `long` and `int` are distinct C++ types and declarations such as `unsigned long* __doserrno()`
        // must continue to match the CRT prototype instead of being collapsed to `uint4*`.
        if (name == "ulong" || name == "long")
            return std::nullopt;

        auto size = nonnegative_value(field_value(row.fields_json, "Length"))
                        .value_or(nonnegative_value(field_value(row.fields_json, "Size")).value_or(0U));
        if (size == 0U)
            size = builtin_type_size(class_name, name, widths).value_or(0U);

        if (name == "undefined" && size == 1U)
            return "type.undefined";
        if ((name == "undefined1" && size == 1U) ||
            (name == "undefined2" && size == 2U) ||
            (name == "undefined4" && size == 4U) ||
            (name == "undefined8" && size == 8U))
            return "type." + name;

        const bool is_float = class_name.find("FloatDataType") != std::string::npos || name == "float" ||
                              name == "float4";
        const bool is_double = class_name.find("DoubleDataType") != std::string::npos || name == "double" ||
                               name == "float8";
        if (is_float && size == 4U)
            return "type.float4";
        if (is_double && size == 8U)
            return "type.float8";

        const bool is_unsigned =
            class_name.find("Unsigned") != std::string::npos ||
            class_name.find("DWordDataType") != std::string::npos ||
            class_name.find("QWordDataType") != std::string::npos ||
            class_name.find("WordDataType") != std::string::npos || name == "byte" || name == "word" ||
            name == "dword" || name == "qword" || name == "uchar" || name == "ushort" || name == "uint" ||
            name == "ulong" || name == "ulonglong" || name == "uint32_t" || name == "uint64_t";
        const bool is_signed = !is_unsigned &&
            (class_name.find("IntegerDataType") != std::string::npos ||
             class_name.find("LongLongDataType") != std::string::npos ||
             class_name.find("LongDataType") != std::string::npos ||
             class_name.find("ShortDataType") != std::string::npos ||
             class_name.find("ByteDataType") != std::string::npos ||
             class_name.find("CharDataType") != std::string::npos || name == "int" || name == "long" ||
             name == "longlong" || name == "short" || name == "char" || name == "schar");
        if ((!is_signed && !is_unsigned) ||
            (size != 1U && size != 2U && size != 4U && size != 8U))
            return std::nullopt;

        if (is_unsigned && name == "uint32_t" && size == 4U)
            return "type.uint32";
        if (is_unsigned && name == "uint64_t" && size == 8U)
            return "type.uint64";
        return std::string{"type."} + (is_signed ? "int" : "uint") + std::to_string(size);
    }

    /// Encodes a normalized descriptor identical to the seeded ReCode built-in record.
    /// @param type_id Canonical built-in ID selected for a Ghidra scalar alias.
    /// @return Stable ReCode descriptor JSON, with no GZF file ownership or source metadata.
    [[nodiscard]] static std::optional<Json> canonical_builtin_type_model(std::string_view type_id) {
        std::string name;
        std::string kind;
        std::uint32_t size{};
        bool signed_value{};
        if (type_id == "type.void") {
            name = "void_t";
            kind = "void";
        } else if (type_id == "type.undefined") {
            name = "undefined";
            kind = "unknown";
            size = 1U;
        } else if (type_id == "type.float4" || type_id == "type.float8") {
            name = std::string{type_id.substr(5U)};
            kind = "floating_point";
            size = type_id == "type.float4" ? 4U : 8U;
        } else if (type_id.starts_with("type.undefined")) {
            name = std::string{type_id.substr(5U)};
            kind = "unknown";
            const auto width = std::string_view{name}.substr(std::string_view{"undefined"}.size());
            const auto [end, error] = std::from_chars(width.data(), width.data() + width.size(), size);
            if (error != std::errc{} || end != width.data() + width.size() ||
                (size != 1U && size != 2U && size != 4U && size != 8U))
                return std::nullopt;
        } else if (type_id.starts_with("type.int") || type_id.starts_with("type.uint")) {
            const bool is_unsigned = type_id.starts_with("type.uint");
            kind = is_unsigned ? "unsigned_integer" : "signed_integer";
            signed_value = !is_unsigned;
            if (type_id == "type.uint32") {
                name = "uint32_t";
                size = 4U;
            } else if (type_id == "type.uint64") {
                name = "uint64_t";
                size = 8U;
            } else {
                name = std::string{type_id.substr(5U)};
                const auto prefix_size = is_unsigned ? std::string_view{"uint"}.size()
                                                     : std::string_view{"int"}.size();
                const auto width = std::string_view{name}.substr(prefix_size);
                const auto [end, error] = std::from_chars(width.data(), width.data() + width.size(), size);
                if (error != std::errc{} || end != width.data() + width.size() ||
                    (size != 1U && size != 2U && size != 4U && size != 8U))
                    return std::nullopt;
            }
        } else {
            return std::nullopt;
        }

        const auto alignment = size == 0U ? 1U : std::min<std::uint32_t>(size, 8U);
        return Json{{"id", std::string{type_id}}, {"path", ""}, {"name", std::move(name)}, {"namespace_name", ""},
                    {"kind", std::move(kind)}, {"size", size}, {"alignment", alignment},
                    {"signed_value", signed_value}, {"element_type", ""}, {"element_count", 0U},
                    {"fields", Json::array()}, {"enum_values", Json::array()}, {"function_signature", nullptr},
                    {"source_archive", ""}, {"declaration", ""}, {"comment", ""}};
    }

    /// Builds one common descriptor nested in a raw datatype migration record, including disk-indexed children.
    /// @param table_name Ghidra primary datatype table that owns the current source row.
    /// @param row Persisted source datatype record whose children are joined without retaining whole tables.
    /// @param source_index Disk-backed datatype, category, component, enum, and parameter indexes.
    /// @param builtin_type_widths Source ABI widths used when built-in manager rows omit their resolved size.
    /// @return JSON representation of `core::DataTypeDescriptor`, or the first malformed-relationship diagnostic.
    [[nodiscard]] static core::Result<Json> build_data_type_model(
        std::string_view table_name, const GzfDatabaseRecord& row, SourceRecordIndex& source_index,
        const GzfBuiltinTypeWidths& builtin_type_widths, const GzfDataTypeLookup* data_type_lookup,
        const core::EntityNamespaceInferencePlan* entity_namespace_plan = nullptr,
        const std::unordered_map<std::uint64_t, std::uint64_t>* nested_composite_type_category_ids = nullptr) {
        std::uint64_t source_type_id{};
        const auto [key_end, key_error] = std::from_chars(
            row.key.data(), row.key.data() + row.key.size(), source_type_id);
        if (key_error != std::errc{} || key_end != row.key.data() + row.key.size()) {
            const auto signed_key = parse_signed_key(row.key);
            if (!signed_key)
                return std::unexpected(record_error("A GZF datatype has a nonnumeric primary key", table_name, row.key));
            source_type_id = static_cast<std::uint64_t>(*signed_key);
        }
        if (table_name == "Built-in datatypes" && data_type_lookup != nullptr) {
            if (const auto resolved = data_type_lookup->entries.find(source_type_id);
                resolved != data_type_lookup->entries.end() && resolved->second.canonical_identity.starts_with("type.")) {
                if (const auto model = canonical_builtin_type_model(resolved->second.canonical_identity))
                    return *model;
            }
        }
        const auto name_value = field_value(row.fields_json, "Name");
        const auto comment_value = field_value(row.fields_json, "Comment");
        auto name = name_value.is_string() ? name_value.get<std::string>() : std::string{};
        const auto category = unsigned_value(field_value(row.fields_json, "Category ID"))
                                  .value_or(unsigned_value(field_value(row.fields_json, "Cat ID")).value_or(0U));
        const auto namespace_path = resolve_category_path(source_index, category);
        if (!namespace_path)
            return std::unexpected(namespace_path.error());
        auto type_id = resolved_data_type_identity(source_index, data_type_lookup, source_type_id);
        if (!type_id)
            return std::unexpected(type_id.error());
        const GzfResolvedDataType* resolved_source_type{};
        if (data_type_lookup != nullptr) {
            if (const auto resolved = data_type_lookup->entries.find(source_type_id);
                resolved != data_type_lookup->entries.end())
                resolved_source_type = &resolved->second;
        }

        std::string kind{"unknown"};
        if (table_name == "Built-in datatypes") {
            const auto class_name = field_value(row.fields_json, "Class Name");
            const auto source_class = class_name.is_string() ? class_name.get<std::string>() : std::string{};
            if (resolved_source_type != nullptr && resolved_source_type->dynamic_layout) {
                // Dynamic Ghidra types use their resolved instance layout and then flow through the same structure
                // descriptor, field navigation, source grouping, and materialization paths as persisted composites.
                kind = "structure";
            } else if (source_class.find("VoidDataType") != std::string::npos || name == "void") {
                kind = "void";
                name = "void_t";
                type_id = std::string{"type.void"};
            } else if (source_class.find("IBO32DataType") != std::string::npos) {
                // Ghidra's IBO32 built-in is a four-byte image-base-relative pointer typedef, not an unknown scalar.
                // Keep it pointer-shaped so source materialization can retain the encoded width in a typed wrapper.
                kind = "pointer";
            } else if (source_class.find("Boolean") != std::string::npos) {
                kind = "boolean";
            } else if (source_class.find("Float") != std::string::npos || source_class.find("Double") != std::string::npos) {
                kind = "floating_point";
            } else if (source_class.find("WideChar") != std::string::npos || name == "wchar_t" ||
                       name == "wchar16" || name == "wchar32") {
                // Preserve the native C++ wide-character spelling; it is not a signed integer alias even when the
                // archived width equals one of ReCode's canonical integer widths.
                kind = "unknown";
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
            // Ghidra stores structures and unions in one table and records the distinction on each row. Preserve
            // that semantic kind for the decompiler and source renderer instead of inferring it from field overlap.
            const auto is_union = field_value(row.fields_json, "Is Union");
            kind = is_union.is_boolean() && is_union.get<bool>() ? "union" : "structure";
        } else if (table_name == "Enumeration Data Types") {
            kind = "enumeration";
        } else if (table_name == "Function Definitions") {
            kind = "function_definition";
        }
        if (name.empty())
            name = "ghidra_type_" + std::to_string(source_type_id);
        auto size = nonnegative_value(field_value(row.fields_json, "Length"))
                        .value_or(nonnegative_value(field_value(row.fields_json, "Size")).value_or(0U));
        if (data_type_lookup != nullptr) {
            if (const auto resolved = data_type_lookup->entries.find(source_type_id);
                resolved != data_type_lookup->entries.end() && resolved->second.byte_length > size)
                size = resolved->second.byte_length;
        }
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
            return resolved_data_type_identity(source_index, data_type_lookup, *referenced_id);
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

        if (table_name == "Built-in datatypes" && kind == "pointer") {
            const auto class_name = field_value(row.fields_json, "Class Name");
            if (class_name.is_string() && class_name.get_ref<const std::string&>().find("IBO32DataType") !=
                                              std::string::npos)
                // AbstractPointerTypedefBuiltIn stores IBO32 with no referent; Ghidra treats that as an unspecified
                // pointee, which is most accurately represented as void while retaining its four-byte pointer size.
                model["element_type"] = "type.void";
        }

        if (kind == "typedef" || kind == "pointer" || kind == "array") {
            const auto element = referenced_type("Data Type ID");
            if (!element)
                return std::unexpected(element.error());
            if (!element->empty() || model["element_type"].get<std::string>().empty())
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
                    const auto raw_name = field_value(component.fields_json, "Field Name");
                    auto field_name = raw_name.is_string() ? raw_name.get<std::string>() : std::string{};
                    // Ghidra's PDB importer marks filler members with this exact name; keep the parent extent and
                    // real member offsets so the editor and source materializer can represent their gaps synthetically.
                    if (field_name == "_padding_")
                        return core::Result<void>{};
                    const auto field_type = unsigned_value(field_value(component.fields_json, "Data Type ID"));
                    if (!field_type)
                        return core::Result<void>{};
                    const auto bitfield = decode_gzf_bitfield_type_id(*field_type);
                    const auto base_type_id = bitfield ? bitfield->source_base_type_id() : std::nullopt;
                    const auto canonical = resolved_data_type_identity(
                        source_index, data_type_lookup, base_type_id.value_or(*field_type));
                    if (!canonical)
                        return core::Result<void>{std::unexpected(canonical.error())};
                    const auto ordinal = unsigned_value(field_value(component.fields_json, "Ordinal")).value_or(0U);
                    if (field_name.empty())
                        field_name = "field_" + std::to_string(ordinal);
                    model["fields"].push_back(Json{
                        {"id", "ghidra.field." + component.key},
                        {"name", field_name},
                        {"type_id", *canonical},
                        {"offset", unsigned_value(field_value(component.fields_json, "Offset")).value_or(0U)},
                        {"length", unsigned_value(field_value(component.fields_json, "Component Size")).value_or(0U)},
                        {"bit_offset", bitfield ? bitfield->bit_offset : 0U},
                        {"bit_size", bitfield ? bitfield->bit_size : 0U},
                        {"ordinal", ordinal},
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
                    const auto canonical = resolved_data_type_identity(source_index, data_type_lookup, *parameter_type);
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
        if (resolved_source_type != nullptr) {
            if (const auto* provider = dynamic_type_provider(resolved_source_type->source_class_name);
                provider != nullptr && provider->instance_layout_provider)
                model["dynamic_layout_provider"] = provider->source_class_name;
        }
        if (resolved_source_type != nullptr && resolved_source_type->dynamic_layout) {
            model["kind"] = "structure";
            model["size"] = resolved_source_type->dynamic_layout->byte_length;
            model["alignment"] = resolved_source_type->dynamic_layout->alignment;
            model["fields"] = resolved_source_type->dynamic_layout->fields;
            if (resolved_source_type->dynamic_layout->helper_types.is_array() &&
                !resolved_source_type->dynamic_layout->helper_types.empty())
                model["_migration_dynamic_helper_types"] = resolved_source_type->dynamic_layout->helper_types;
        }
        if (entity_namespace_plan != nullptr) {
            const auto source_name = field_value(row.fields_json, "Name");
            const bool has_source_name = source_name.is_string() && !source_name.get<std::string>().empty();
            auto source_namespace = model.value("namespace_name", std::string{});
            if (nested_composite_type_category_ids != nullptr) {
                if (const auto nested = nested_composite_type_category_ids->find(source_type_id);
                    nested != nested_composite_type_category_ids->end()) {
                    const auto nested_namespace = resolve_category_path(source_index, nested->second);
                    if (!nested_namespace)
                        return std::unexpected(nested_namespace.error());
                    source_namespace = *nested_namespace;
                }
            }
            const auto inferred = entity_namespace_plan->apply(
                has_source_name ? std::string_view{model.value("name", std::string{})} : std::string_view{},
                source_namespace);
            if (has_source_name)
                model["name"] = inferred.name;
            model["namespace_name"] = inferred.namespace_name;
        }
        return model;
    }

    /// Reads only a source datatype name for defined-data metadata without expanding its full descriptor graph.
    /// @param source_index Disk-backed Ghidra datatype tables.
    /// @param type_id Unsigned datatype ID carried by one saved Data row.
    /// @return Saved display name, no name when the source ID is unresolved, or a disk-index diagnostic.
    [[nodiscard]] static core::Result<std::optional<std::string>> source_type_name(
        SourceRecordIndex& source_index, std::uint64_t type_id) {
        std::optional<std::string> cached_name;
        if (source_index.cached_source_type_name(type_id, cached_name))
            return cached_name;

        // Defined-data rows often reuse the same small datatype set; cache both names and misses to avoid seven
        // repeated SQLite probes per row in large programs.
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
                cached_name = name.get<std::string>();
            source_index.cache_source_type_name(type_id, cached_name);
            return cached_name;
        }
        source_index.cache_source_type_name(type_id, std::nullopt);
        return std::optional<std::string>{};
    }

    /// Counts and timings for the compact receiver metadata built once before function workers start.
    struct ReceiverTypeIndexBuildStats final {
        /// Composite class and structure rows accepted into the temporary lookup table.
        std::uint64_t class_rows{};
        /// Pointer rows accepted into the temporary lookup table.
        std::uint64_t pointer_rows{};
        /// Field rows that needed the general JSON compatibility parser.
        std::uint64_t field_dom_fallbacks{};
    };

    /// Builds disk-backed exact-name lookup rows for implicit C++ receiver resolution in two source-table passes.
    ///
    /// Previously every cache miss during function conversion rescanned both complete source tables and reparsed
    /// their JSON rows. With many namespaced functions, this multiplied datatype-table size by function count. The
    /// staged index adds only two temporary tables and two B-tree indexes in the extraction-scoped SQLite database;
    /// its retained RAM is bounded by SQLite's existing 64 MiB staging cache.
    /// @param source_index Committed disk-backed source rows and category lookup cache.
    /// @return Counts describing the temporary index, or the first source/SQLite diagnostic.
    [[nodiscard]] static core::Result<ReceiverTypeIndexBuildStats> build_receiver_type_index(
        SourceRecordIndex& source_index) {
        ReceiverTypeIndexBuildStats stats;
        if (const auto begun = source_index.begin_receiver_type_index_writes(); !begun)
            return std::unexpected(begun.error());

        static constexpr std::array<std::string_view, 3U> class_fields{"Name", "Category ID", "Cat ID"};
        const auto classes = source_index.for_each_nested_record(
            "Composite Data Types", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto selected = selected_field_values(row.fields_json, class_fields, row.key);
                if (!selected)
                    return std::unexpected(selected.error());
                stats.field_dom_fallbacks += static_cast<std::uint64_t>(selected->used_dom_fallback);
                const auto& name = selected->values[0U];
                if (!name.is_string() || name.get_ref<const std::string&>().empty())
                    return {};
                const auto category_id = unsigned_value(selected->values[1U])
                                             .value_or(unsigned_value(selected->values[2U]).value_or(0U));
                std::uint64_t type_id{};
                const auto [type_end, type_error] =
                    std::from_chars(row.key.data(), row.key.data() + row.key.size(), type_id);
                if (type_error != std::errc{} || type_end != row.key.data() + row.key.size())
                    return {};
                const auto category_path = resolve_category_path(source_index, category_id);
                if (!category_path)
                    return std::unexpected(category_path.error());
                const auto inserted = source_index.insert_receiver_class_type(
                    *category_path, name.get_ref<const std::string&>(), type_id, category_id);
                if (!inserted)
                    return inserted;
                ++stats.class_rows;
                return {};
            });
        if (!classes)
            return std::unexpected(classes.error());

        static constexpr std::array<std::string_view, 3U> pointer_fields{"Data Type ID", "Category ID", "Cat ID"};
        const auto pointers = source_index.for_each_nested_record(
            "Pointers", [&](const GzfDatabaseRecord& row) -> core::Result<void> {
                const auto selected = selected_field_values(row.fields_json, pointer_fields, row.key);
                if (!selected)
                    return std::unexpected(selected.error());
                stats.field_dom_fallbacks += static_cast<std::uint64_t>(selected->used_dom_fallback);
                const auto referenced_type_id = unsigned_value(selected->values[0U]);
                if (!referenced_type_id)
                    return {};
                const auto category_id = unsigned_value(selected->values[1U])
                                             .value_or(unsigned_value(selected->values[2U]).value_or(0U));
                std::uint64_t pointer_type_id{};
                const auto [pointer_end, pointer_error] =
                    std::from_chars(row.key.data(), row.key.data() + row.key.size(), pointer_type_id);
                if (pointer_error != std::errc{} || pointer_end != row.key.data() + row.key.size())
                    return {};
                const auto inserted = source_index.insert_receiver_pointer_type(
                    *referenced_type_id, category_id, pointer_type_id);
                if (!inserted)
                    return inserted;
                ++stats.pointer_rows;
                return {};
            });
        if (!pointers)
            return std::unexpected(pointers.error());
        if (const auto finished = source_index.finish_receiver_type_index_writes(); !finished)
            return std::unexpected(finished.error());
        return stats;
    }

    /// Finds the saved pointer descriptor for a qualified member's implicit `this` parameter.
    /// @param source_index Disk-backed datatype and category rows from the archive being streamed.
    /// @param function_namespace Qualified namespace of the function, whose final component names its class.
    /// @return Canonical pointer datatype ID when the class and pointer are uniquely represented, otherwise empty.
    /// @throws core::Error if an indexed source lookup fails.
    [[nodiscard]] static core::Result<std::optional<std::string>> member_receiver_pointer_type(
        SourceRecordIndex& source_index, std::string_view function_namespace) {
        const auto separator = function_namespace.rfind("::");
        if (function_namespace.empty() ||
            (separator != std::string_view::npos && separator + 2U >= function_namespace.size()))
            return std::optional<std::string>{};
        std::optional<std::string> cached_receiver;
        if (source_index.cached_receiver_type(function_namespace, cached_receiver))
            return cached_receiver;
        const auto class_namespace = separator == std::string_view::npos
                                         ? std::string_view{}
                                         : function_namespace.substr(0U, separator);
        const auto class_name = separator == std::string_view::npos
                                    ? function_namespace
                                    : function_namespace.substr(separator + 2U);
        const auto class_type = source_index.receiver_class_type(class_namespace, class_name);
        if (!class_type)
            return std::unexpected(class_type.error());
        if (!*class_type) {
            source_index.cache_receiver_type(std::string{function_namespace}, std::nullopt);
            return std::optional<std::string>{};
        }
        const auto pointer_type = source_index.receiver_pointer_type((*class_type)->first, (*class_type)->second);
        if (!pointer_type)
            return std::unexpected(pointer_type.error());
        if (!*pointer_type) {
            source_index.cache_receiver_type(std::string{function_namespace}, std::nullopt);
            return std::optional<std::string>{};
        }
        auto receiver_type = std::optional<std::string>{"ghidra.type." + std::to_string(**pointer_type)};
        source_index.cache_receiver_type(std::string{function_namespace}, receiver_type);
        return receiver_type;
    }

    /// Reads only the selected scalar values from one decoded Ghidra field array.
    ///
    /// Function, symbol, and parameter rows preserve their original field JSON in the emitted provenance payload.
    /// Building a full map/vector DOM for those rows therefore allocates temporary nodes that are immediately
    /// discarded; this SAX reader retains only the small set of signature values required for normalization.
    template <std::size_t FieldCount>
    class SelectedFieldValuesSax final : public Json::json_sax_t {
    public:
        /// Describes which property is currently being read from one typed-field record.
        enum class Member : std::uint8_t { none, name, value };

        /// Starts a bounded SAX parse for one ordered set of persisted field names.
        /// @param names Exact Ghidra column names whose scalar values should be retained.
        explicit SelectedFieldValuesSax(std::array<std::string_view, FieldCount> names) : names_(names) {}

        /// Retains a selected JSON null while skipping null values from unrelated columns.
        /// @return True when the event is valid for the typed-field array shape.
        bool null() override {
            return consume_scalar(Json(nullptr));
        }

        /// Retains a selected boolean while skipping booleans from unrelated columns.
        /// @param value Boolean source value emitted by the JSON SAX parser.
        /// @return True when the event is valid for the typed-field array shape.
        bool boolean(bool value) override {
            return consume_scalar(Json(value));
        }

        /// Retains a selected signed integer while skipping unrelated numeric fields.
        /// @param value Signed source value emitted by the JSON SAX parser.
        /// @return True when the event is valid for the typed-field array shape.
        bool number_integer(typename Json::json_sax_t::number_integer_t value) override {
            // Parentheses keep this a scalar; nlohmann brace initialization would wrap it as a one-item array.
            return consume_scalar(Json(value));
        }

        /// Retains a selected unsigned integer while skipping unrelated numeric fields.
        /// @param value Unsigned source value emitted by the JSON SAX parser.
        /// @return True when the event is valid for the typed-field array shape.
        bool number_unsigned(typename Json::json_sax_t::number_unsigned_t value) override {
            return consume_scalar(Json(value));
        }

        /// Retains a selected floating-point value with the same JSON number semantics as DOM parsing.
        /// @param value Floating-point source value emitted by the JSON SAX parser.
        /// @param token Original numeric spelling supplied by the parser for diagnostic compatibility.
        /// @return True when the event is valid for the typed-field array shape.
        bool number_float(typename Json::json_sax_t::number_float_t value,
                          const typename Json::json_sax_t::string_t& token) override {
            static_cast<void>(token);
            return consume_scalar(Json(value));
        }

        /// Selects a column label or retains a selected source string without materializing unrelated strings.
        /// @param value Decoded JSON string supplied by the SAX parser.
        /// @return True when the event is valid for the typed-field array shape.
        bool string(typename Json::json_sax_t::string_t& value) override {
            if (ignored_container_depth_ != 0U)
                return true;
            if (single_value_array_depth_ != 0U)
                return consume_scalar(Json(value));
            if (depth_ == 2U && field_object_open_ && current_member_ == Member::name) {
                select_field(value);
                field_name_read_ = true;
                current_member_ = Member::none;
                return true;
            }
            if (depth_ == 2U && field_object_open_ && current_member_ == Member::value) {
                if (current_field_ != no_field && !value_seen_[current_field_]) {
                    values_[current_field_] = value;
                    value_seen_[current_field_] = true;
                }
                current_member_ = Member::none;
                return true;
            }
            return consume_scalar(Json(value));
        }

        /// Rejects binary SAX events because the source field envelope is JSON text and must use the exact DOM fallback.
        /// @param value Binary source value supplied by a non-JSON format adapter.
        /// @return True only while consuming an unrelated field; otherwise requests the exact parser fallback.
        bool binary(typename Json::json_sax_t::binary_t& value) override {
            static_cast<void>(value);
            return request_dom_fallback();
        }

        /// Opens a field object, a one-element scalar wrapper, or a container whose value is irrelevant.
        /// @param elements Number of children reported by the parser, or an unknown-size sentinel.
        /// @return True when the current container can be skipped or represented without a full DOM.
        bool start_object(std::size_t elements) override {
            static_cast<void>(elements);
            return start_container(false);
        }

        /// Records the next direct field property without retaining arbitrary JSON keys.
        /// @param value Decoded key from one JSON object.
        /// @return True when the key occurs in the expected typed-field structure.
        bool key(typename Json::json_sax_t::string_t& value) override {
            if (ignored_container_depth_ != 0U)
                return true;
            if (depth_ == 2U && field_object_open_) {
                if (value == "name") {
                    current_member_ = Member::name;
                } else if (value == "value") {
                    if (!field_name_read_)
                        return request_dom_fallback();
                    current_member_ = Member::value;
                } else {
                    current_member_ = Member::none;
                }
                return true;
            }
            return request_dom_fallback();
        }

        /// Closes a field object or an ignored nested source value.
        /// @return True after consuming a structurally valid object boundary.
        bool end_object() override {
            if (ignored_container_depth_ == depth_) {
                ignored_container_depth_ = 0U;
                --depth_;
                return true;
            }
            if (depth_ == 2U && field_object_open_) {
                field_object_open_ = false;
                current_field_ = no_field;
                current_member_ = Member::none;
                field_name_read_ = false;
                --depth_;
                return true;
            }
            return request_dom_fallback();
        }

        /// Opens the root field array, a one-element scalar wrapper, or an ignored nested array.
        /// @param elements Number of array entries reported by the parser, or an unknown-size sentinel.
        /// @return True when the current array can be skipped or represented without a full DOM.
        bool start_array(std::size_t elements) override {
            static_cast<void>(elements);
            return start_container(true);
        }

        /// Closes an array and applies the existing one-element-array scalar normalization rule.
        /// @return True after consuming a structurally valid array boundary.
        bool end_array() override {
            if (ignored_container_depth_ == depth_) {
                ignored_container_depth_ = 0U;
                --depth_;
                return true;
            }
            if (single_value_array_depth_ == depth_) {
                const bool has_one_value = single_value_array_items_ == 1U;
                if (has_one_value)
                    value_seen_[single_value_array_field_] = true;
                single_value_array_depth_ = 0U;
                single_value_array_field_ = no_field;
                single_value_array_items_ = 0U;
                --depth_;
                return has_one_value || request_dom_fallback();
            }
            if (depth_ == 1U && root_array_open_) {
                root_array_open_ = false;
                root_array_closed_ = true;
                --depth_;
                return true;
            }
            return request_dom_fallback();
        }

        /// Marks malformed JSON so the caller can retry through the existing diagnostic-producing DOM parser.
        /// @param position Byte offset reported by the SAX parser.
        /// @param last_token Most recently consumed token, omitted from user-visible diagnostics.
        /// @param error Parser failure detail, omitted to keep diagnostics bounded and source-neutral.
        /// @return False so nlohmann stops this partial-value parse.
        bool parse_error(std::size_t position, const std::string& last_token,
                         const nlohmann::detail::exception& error) override {
            static_cast<void>(position);
            static_cast<void>(last_token);
            static_cast<void>(error);
            parse_failed_ = true;
            return false;
        }

        /// Reports whether the entire root field array was read without requiring a compatibility fallback.
        /// @return True for one complete array of field objects and scalar selected values.
        [[nodiscard]] bool complete() const noexcept {
            return root_array_started_ && root_array_closed_ && depth_ == 0U && !fallback_required_ &&
                   !parse_failed_;
        }

        /// Returns retained values in the exact order requested by the caller.
        /// @return Selected scalar JSON values, null for missing or sparse columns.
        [[nodiscard]] const std::array<Json, FieldCount>& values() const noexcept {
            return values_;
        }

    private:
        /// Opens a container while recognizing the root array and safely skipping unselected nested values.
        /// @param is_array Whether the parser is opening an array rather than an object.
        /// @return True for a supported container or false to request DOM compatibility parsing.
        bool start_container(bool is_array) {
            if (ignored_container_depth_ != 0U) {
                ++depth_;
                return true;
            }
            if (depth_ == 0U && is_array && !root_array_started_) {
                root_array_started_ = true;
                root_array_open_ = true;
                ++depth_;
                return true;
            }
            if (depth_ == 1U && root_array_open_ && !is_array) {
                field_object_open_ = true;
                current_field_ = no_field;
                current_member_ = Member::none;
                field_name_read_ = false;
                ++depth_;
                return true;
            }
            if (depth_ == 2U && field_object_open_) {
                const auto field = current_field_;
                const bool is_selected_value = current_member_ == Member::value && field != no_field &&
                                               !value_seen_[field];
                current_member_ = Member::none;
                if (is_selected_value && is_array) {
                    single_value_array_depth_ = depth_ + 1U;
                    single_value_array_field_ = field;
                    single_value_array_items_ = 0U;
                    ++depth_;
                    return true;
                }
                if (is_selected_value)
                    return request_dom_fallback();
                ignored_container_depth_ = depth_ + 1U;
                ++depth_;
                return true;
            }
            if (single_value_array_depth_ != 0U)
                return request_dom_fallback();
            return request_dom_fallback();
        }

        /// Places one scalar into the selected direct value or into its one-element array wrapper.
        /// @param value Parsed scalar whose type and spelling match ordinary JSON DOM semantics.
        /// @return True when the scalar belongs to a supported field position.
        bool consume_scalar(Json value) {
            if (ignored_container_depth_ != 0U)
                return true;
            if (single_value_array_depth_ != 0U) {
                if (depth_ != single_value_array_depth_ || single_value_array_items_ != 0U)
                    return request_dom_fallback();
                values_[single_value_array_field_] = std::move(value);
                ++single_value_array_items_;
                return true;
            }
            if (depth_ == 2U && field_object_open_) {
                if (current_member_ == Member::name) {
                    if (value.is_string())
                        select_field(value.get_ref<const std::string&>());
                    field_name_read_ = true;
                    current_member_ = Member::none;
                    return true;
                }
                if (current_member_ == Member::value) {
                    if (current_field_ != no_field && !value_seen_[current_field_]) {
                        values_[current_field_] = std::move(value);
                        value_seen_[current_field_] = true;
                    }
                    current_member_ = Member::none;
                    return true;
                }
                current_member_ = Member::none;
                return true;
            }
            return request_dom_fallback();
        }

        /// Selects the first occurrence of a requested column, matching the existing array scan behavior.
        /// @param field_name Decoded persisted column label from one field record.
        void select_field(std::string_view field_name) {
            if (current_field_ != no_field)
                return;
            for (std::size_t index{}; index < FieldCount; ++index) {
                if (!column_seen_[index] && names_[index] == field_name) {
                    column_seen_[index] = true;
                    current_field_ = index;
                    return;
                }
            }
        }

        /// Requests the old exact DOM path for valid but unsupported selected value shapes or malformed structure.
        /// @return Always false so SAX parsing stops before retaining a partial selection.
        bool request_dom_fallback() noexcept {
            fallback_required_ = true;
            return false;
        }

        /// Sentinel used when a field label is absent or does not match the selected columns.
        static constexpr std::size_t no_field{FieldCount};
        /// Requested source column names, retained by view while the corresponding caller constants remain alive.
        std::array<std::string_view, FieldCount> names_;
        /// Selected values only; unrelated field contents never receive a JSON DOM allocation.
        std::array<Json, FieldCount> values_{};
        /// Tracks the first occurrence of each selected field name, including a missing value property.
        std::array<bool, FieldCount> column_seen_{};
        /// Tracks whether the selected field supplied a value or normalized one-element array.
        std::array<bool, FieldCount> value_seen_{};
        /// Number of currently open JSON containers in the typed-field envelope.
        std::size_t depth_{};
        /// Current direct field label selected from the top-level array.
        std::size_t current_field_{no_field};
        /// Selected field whose value is wrapped by exactly one array level.
        std::size_t single_value_array_field_{no_field};
        /// Open-container depth of the one-element selected scalar array.
        std::size_t single_value_array_depth_{};
        /// Number of scalar items seen in the current selected array wrapper.
        std::size_t single_value_array_items_{};
        /// Open-container depth of one unselected subtree currently being skipped.
        std::size_t ignored_container_depth_{};
        /// Property of the current direct field object whose value event is next.
        Member current_member_{Member::none};
        /// True after the expected top-level array begins.
        bool root_array_started_{};
        /// True while the root array remains open.
        bool root_array_open_{};
        /// True after a complete root array closes.
        bool root_array_closed_{};
        /// True while a direct `{name, value}` record is open.
        bool field_object_open_{};
        /// True after the column label precedes its value, as expected by the compact source-field encoder.
        bool field_name_read_{};
        /// True when an unusual selected value or invalid structure needs exact DOM fallback.
        bool fallback_required_{};
        /// True when the SAX parser reports malformed source JSON.
        bool parse_failed_{};
    };

    /// Selects several named values in one pass over a decoded Ghidra field array.
    ///
    /// Function conversion reads multiple fields from each row. This helper avoids rescanning the full array and
    /// copying each JSON value for every lookup while preserving the existing single-element-array normalization.
    /// @tparam FieldCount Number of persisted column names selected by the caller.
    /// @param fields Parsed Ghidra field objects, already validated as an array.
    /// @param names Exact persisted column names to return in the corresponding array slots.
    /// @return Pointers into `fields`, null for names that do not exist; pointers live as long as `fields`.
    template <std::size_t FieldCount>
    [[nodiscard]] static std::array<const Json*, FieldCount> select_field_values(
        const Json& fields, const std::array<std::string_view, FieldCount>& names) {
        std::array<const Json*, FieldCount> selected{};
        std::array<bool, FieldCount> found{};
        for (const auto& field : fields) {
            const auto name = field.find("name");
            if (name == field.end() || !name->is_string())
                continue;
            const auto& raw_name = name->get_ref<const std::string&>();
            const auto value = field.find("value");
            for (std::size_t index{}; index < FieldCount; ++index) {
                if (found[index] || raw_name != names[index])
                    continue;
                found[index] = true;
                if (value == field.end())
                    break;
                selected[index] = &value.value();
                if (selected[index]->is_array() && selected[index]->size() == 1U)
                    selected[index] = &selected[index]->front();
                break;
            }
        }
        return selected;
    }

    /// Carries selected values and whether their field array needed the exact DOM compatibility path.
    template <std::size_t FieldCount>
    struct SelectedFieldSelection final {
        /// Values in the requested source-column order; absent or sparse fields remain null.
        std::array<Json, FieldCount> values{};
        /// True when the bounded byte scanner selected values without the general SAX parser.
        bool used_fast_path{};
        /// True when a valid but unusual field value required the established DOM selector.
        bool used_dom_fallback{};
    };

    /// Skips unrequested typed-field values without creating SAX events or temporary JSON strings.
    ///
    /// The database reader emits compact, validated JSON field arrays. Large GZF function rows contain provenance
    /// values that are copied unchanged later, so reparsing every nested scalar through SAX is wasted work. This
    /// scanner extracts only selected primitive values and hands unusual shapes back to the established SAX/DOM
    /// path before any partial result can escape.
    /// @tparam FieldCount Number of persisted column names required by the caller.
    template <std::size_t FieldCount>
    class SelectedFieldJsonScanner final {
    public:
        /// Selects requested columns from the standard GZF field-array shape.
        /// @param fields_json Compact validated typed-field JSON emitted by the GZF database reader.
        /// @param names Exact source column names whose primitive values should be retained.
        /// @return Selected values on the fast path, or no value when SAX should handle this row.
        [[nodiscard]] static std::optional<std::array<Json, FieldCount>> select(
            std::string_view fields_json, const std::array<std::string_view, FieldCount>& names) {
            SelectedFieldJsonScanner scanner{fields_json, names};
            if (!scanner.read_array())
                return std::nullopt;
            return std::move(scanner.values_);
        }

    private:
        /// Binds one validated source view and the small set of names needed by the caller.
        /// @param fields_json Compact JSON field array that remains alive for this scan.
        /// @param names Requested column labels whose first occurrences are selected.
        SelectedFieldJsonScanner(std::string_view fields_json,
                                 const std::array<std::string_view, FieldCount>& names)
            : fields_json_(fields_json), names_(names) {}

        /// Reads the root array and rejects trailing or structurally unusual content for the compatibility parser.
        /// @return True when every root item is a standard field object and the input is fully consumed.
        [[nodiscard]] bool read_array() {
            skip_whitespace();
            if (!consume('['))
                return false;
            skip_whitespace();
            if (consume(']')) {
                skip_whitespace();
                return position_ == fields_json_.size();
            }
            for (;;) {
                if (!read_field_object())
                    return false;
                skip_whitespace();
                if (consume(']'))
                    break;
                if (!consume(','))
                    return false;
                skip_whitespace();
            }
            skip_whitespace();
            return position_ == fields_json_.size();
        }

        /// Reads one standard GZF field object while preserving first-column and first-value semantics.
        /// @return True for a supported object shape; false delegates the complete row to SAX.
        [[nodiscard]] bool read_field_object() {
            if (!consume('{'))
                return false;
            skip_whitespace();
            if (consume('}'))
                return true;

            bool name_seen{};
            bool value_seen{};
            std::size_t selected_field{FieldCount};
            for (;;) {
                std::string_view property;
                if (!read_unescaped_string(property))
                    return false;
                skip_whitespace();
                if (!consume(':'))
                    return false;
                skip_whitespace();

                if (property == "name") {
                    if (name_seen || value_seen)
                        return false;
                    name_seen = true;
                    std::string_view field_name;
                    if (!read_unescaped_string(field_name))
                        return false;
                    selected_field = select_column(field_name);
                } else if (property == "value") {
                    if (!name_seen || value_seen)
                        return false;
                    value_seen = true;
                    if (selected_field != FieldCount && !value_value_seen_[selected_field]) {
                        Json selected_value;
                        if (!read_selected_scalar(selected_value))
                            return false;
                        values_[selected_field] = std::move(selected_value);
                        value_value_seen_[selected_field] = true;
                    } else if (!skip_value()) {
                        return false;
                    }
                } else if (!skip_value()) {
                    return false;
                }

                skip_whitespace();
                if (consume('}'))
                    return true;
                if (!consume(','))
                    return false;
                skip_whitespace();
            }
        }

        /// Reads a JSON string without escapes, leaving uncommon escaped keys to the general parser.
        /// @param value Receives a view of the decoded ASCII key or field label.
        /// @return True when one complete unescaped JSON string was consumed.
        [[nodiscard]] bool read_unescaped_string(std::string_view& value) {
            if (!consume('"'))
                return false;
            const auto begin = position_;
            while (position_ < fields_json_.size()) {
                const auto character = fields_json_[position_];
                if (character == '\\')
                    return false;
                if (character == '"') {
                    value = fields_json_.substr(begin, position_ - begin);
                    ++position_;
                    return true;
                }
                ++position_;
            }
            return false;
        }

        /// Skips one JSON value by scanning strings and balancing nested containers without constructing a DOM.
        /// @return True after one token is consumed, or false for an incomplete value.
        [[nodiscard]] bool skip_value() {
            if (position_ >= fields_json_.size())
                return false;
            const auto first = fields_json_[position_];
            if (first == '"') {
                bool escaped{};
                ++position_;
                while (position_ < fields_json_.size()) {
                    const auto character = fields_json_[position_++];
                    if (escaped) {
                        escaped = false;
                    } else if (character == '\\') {
                        escaped = true;
                    } else if (character == '"') {
                        return true;
                    }
                }
                return false;
            }
            if (first == '{' || first == '[') {
                std::size_t nesting{};
                bool in_string{};
                bool escaped{};
                for (; position_ < fields_json_.size(); ++position_) {
                    const auto character = fields_json_[position_];
                    if (in_string) {
                        if (escaped)
                            escaped = false;
                        else if (character == '\\')
                            escaped = true;
                        else if (character == '"')
                            in_string = false;
                        continue;
                    }
                    if (character == '"') {
                        in_string = true;
                    } else if (character == '{' || character == '[') {
                        ++nesting;
                    } else if (character == '}' || character == ']') {
                        if (nesting == 0U)
                            return false;
                        if (--nesting == 0U) {
                            ++position_;
                            return true;
                        }
                    }
                }
                return false;
            }

            const auto begin = position_;
            while (position_ < fields_json_.size()) {
                const auto character = fields_json_[position_];
                if (is_whitespace(character) || character == ',' || character == ']' || character == '}')
                    break;
                ++position_;
            }
            return position_ != begin;
        }

        /// Reads one primitive or a one-element primitive array, matching the existing SAX normalization contract.
        /// @param value Receives the parsed scalar with the same JSON type as the compatibility path.
        /// @return True for a valid supported scalar; complex values use SAX/DOM compatibility handling.
        [[nodiscard]] bool read_selected_scalar(Json& value) {
            if (position_ >= fields_json_.size())
                return false;
            if (fields_json_[position_] == '[') {
                ++position_;
                skip_whitespace();
                if (position_ >= fields_json_.size() || fields_json_[position_] == ']')
                    return false;
                const auto begin = position_;
                if (!skip_value())
                    return false;
                const auto end = position_;
                skip_whitespace();
                if (!consume(']'))
                    return false;
                return parse_scalar(fields_json_.substr(begin, end - begin), value);
            }
            const auto begin = position_;
            if (!skip_value())
                return false;
            return parse_scalar(fields_json_.substr(begin, position_ - begin), value);
        }

        /// Converts one JSON primitive without initializing the general SAX parser.
        /// @param token Exact primitive bytes selected from the validated source row.
        /// @param value Receives the typed JSON scalar.
        /// @return True for a fully valid string, boolean, null, or number.
        [[nodiscard]] static bool parse_scalar(std::string_view token, Json& value) {
            if (token.empty())
                return false;
            if (token.front() == '"') {
                if (token.size() < 2U || token.back() != '"')
                    return false;
                const auto content = token.substr(1U, token.size() - 2U);
                if (content.find('\\') == std::string_view::npos) {
                    value = std::string{content};
                    return true;
                }
                auto parsed = Json::parse(token.begin(), token.end(), nullptr, false);
                if (parsed.is_discarded() || !parsed.is_string())
                    return false;
                value = std::move(parsed);
                return true;
            }
            if (token == "null") {
                value = nullptr;
                return true;
            }
            if (token == "true") {
                value = true;
                return true;
            }
            if (token == "false") {
                value = false;
                return true;
            }
            if (token.find_first_of(".eE") != std::string_view::npos) {
                double number{};
                const auto [end, error] = std::from_chars(
                    token.data(), token.data() + token.size(), number, std::chars_format::general);
                if (error != std::errc{} || end != token.data() + token.size())
                    return false;
                value = number;
                return true;
            }
            if (token.front() == '-') {
                std::int64_t number{};
                const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), number);
                if (error != std::errc{} || end != token.data() + token.size())
                    return false;
                value = number;
                return true;
            }
            std::uint64_t number{};
            const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), number);
            if (error != std::errc{} || end != token.data() + token.size())
                return false;
            value = number;
            return true;
        }

        /// Marks the first matching field label so duplicate source columns cannot replace it.
        /// @param field_name Decoded, unescaped source field label.
        /// @return Matching caller slot, or FieldCount when the source column is not requested.
        [[nodiscard]] std::size_t select_column(std::string_view field_name) {
            for (std::size_t index{}; index < FieldCount; ++index) {
                if (!column_seen_[index] && names_[index] == field_name) {
                    column_seen_[index] = true;
                    return index;
                }
            }
            return FieldCount;
        }

        /// Advances past JSON's four whitespace characters without creating temporary strings.
        void skip_whitespace() noexcept {
            while (position_ < fields_json_.size() && is_whitespace(fields_json_[position_]))
                ++position_;
        }

        /// Consumes one expected punctuation character at the current cursor.
        /// @param character Expected JSON punctuation.
        /// @return True when the input contains that character at the cursor.
        [[nodiscard]] bool consume(char character) noexcept {
            if (position_ >= fields_json_.size() || fields_json_[position_] != character)
                return false;
            ++position_;
            return true;
        }

        /// Recognizes only JSON's ASCII whitespace so parsing is locale-independent.
        /// @param character Candidate source byte.
        /// @return True for space, tab, carriage return, or line feed.
        [[nodiscard]] static bool is_whitespace(char character) noexcept {
            return character == ' ' || character == '\t' || character == '\r' || character == '\n';
        }

        /// Compact validated field-array bytes supplied by the database reader for this call.
        std::string_view fields_json_;
        /// Ordered source column names whose first matching values should be captured.
        std::array<std::string_view, FieldCount> names_;
        /// One typed scalar per requested source column; absent fields remain null.
        std::array<Json, FieldCount> values_{};
        /// Prevents later duplicate source columns from replacing the first one.
        std::array<bool, FieldCount> column_seen_{};
        /// Prevents later duplicate value properties from replacing the first one.
        std::array<bool, FieldCount> value_value_seen_{};
        /// Current byte cursor, advanced only while source views are valid.
        std::size_t position_{};
    };

    /// Scans requested scalar fields directly and preserves the exact fallback for uncommon JSON value shapes.
    ///
    /// The byte scanner handles standard GZF rows first; SAX and DOM remain the compatibility paths for unusual
    /// selected values. The existing parser still owns malformed-row diagnostics and no partial scan escapes.
    /// @tparam FieldCount Number of persisted column names required by the caller.
    /// @param fields_json Compact typed-field JSON emitted by the GZF database reader.
    /// @param names Exact source column names whose values should be retained.
    /// @param record_key Source row key used to identify malformed field arrays.
    /// @return Selected values and path markers, or the existing malformed-source diagnostic.
    template <std::size_t FieldCount>
    [[nodiscard]] static core::Result<SelectedFieldSelection<FieldCount>> selected_field_values(
        std::string_view fields_json, const std::array<std::string_view, FieldCount>& names,
        std::string_view record_key) {
        if (auto values = SelectedFieldJsonScanner<FieldCount>::select(fields_json, names))
            return SelectedFieldSelection<FieldCount>{std::move(*values), true, false};

        SelectedFieldValuesSax<FieldCount> sax{names};
        const bool parsed = Json::sax_parse(fields_json.begin(), fields_json.end(), &sax);
        if (parsed && sax.complete()) {
            SelectedFieldSelection<FieldCount> result{sax.values(), false, false};
            for (auto& value : result.values) {
                if (value.is_array() && value.size() == 1U)
                    value = std::move(value.front());
            }
            return result;
        }

        const auto fields = parsed_fields(fields_json, record_key);
        if (!fields)
            return std::unexpected(fields.error());
        const auto selected = select_field_values(*fields, names);
        SelectedFieldSelection<FieldCount> result;
        result.used_fast_path = false;
        result.used_dom_fallback = true;
        for (std::size_t index{}; index < FieldCount; ++index) {
            if (selected[index] != nullptr)
                result.values[index] = *selected[index];
        }
        return result;
    }

    /// Appends a UTF-8 string as one JSON string value without building a temporary JSON DOM.
    /// @param output Destination payload buffer that owns the escaped bytes after this call.
    /// @param value Valid UTF-8 text from the decoded GZF source or normalized ReCode model.
    /// @throws std::bad_alloc when the destination cannot grow to hold the escaped value.
    static void append_json_string(std::string& output, std::string_view value) {
        constexpr std::string_view hex_digits{"0123456789abcdef"};
        output.push_back('"');
        for (const auto character : value) {
            const auto byte = static_cast<unsigned char>(character);
            switch (byte) {
            case '"':
                output.append("\\\"");
                break;
            case '\\':
                output.append("\\\\");
                break;
            case '\b':
                output.append("\\b");
                break;
            case '\f':
                output.append("\\f");
                break;
            case '\n':
                output.append("\\n");
                break;
            case '\r':
                output.append("\\r");
                break;
            case '\t':
                output.append("\\t");
                break;
            default:
                if (byte < 0x20U) {
                    output.append("\\u00");
                    output.push_back(hex_digits[byte >> 4U]);
                    output.push_back(hex_digits[byte & 0x0fU]);
                } else {
                    // GZF strings were already validated by the JSON reader; retaining UTF-8 bytes avoids re-encoding.
                    output.push_back(character);
                }
                break;
            }
        }
        output.push_back('"');
    }

    /// Appends an unsigned JSON integer using a stack buffer so each imported function avoids a temporary string.
    /// @param output Destination payload buffer that receives the decimal digits.
    /// @param value Nonnegative schema version or source parameter ordinal.
    /// @throws std::runtime_error only if the fixed decimal conversion buffer is unexpectedly insufficient.
    static void append_json_unsigned(std::string& output, std::uint64_t value) {
        std::array<char, 32U> digits{};
        const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), value);
        if (error != std::errc{})
            throw std::runtime_error("Unable to serialize a normalized GZF function integer");
        output.append(digits.data(), end);
    }

    /// Appends one signed offset as canonical JSON digits without allocating an intermediate string.
    /// @param output Destination payload buffer receiving the decimal representation.
    /// @param value Signed memory offset retained by a normalized reference.
    /// @throws std::runtime_error only if the fixed decimal conversion buffer is unexpectedly insufficient.
    static void append_json_signed(std::string& output, std::int64_t value) {
        std::array<char, 32U> digits{};
        const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), value);
        if (error != std::errc{})
            throw std::runtime_error("Unable to serialize a normalized GZF reference offset");
        output.append(digits.data(), end);
    }

    /// Builds one common function from one streamed Function Data row and bounded indexed lookups.
    /// @param function Saved Function Data row keyed by the primary function symbol ID.
    /// @param symbol_fields_json Matched Symbols row fields that supply the source name, address, and namespace.
    /// @param address_decoder Decoder for AddressMapDB relative and absolute encodings.
    /// @param source_index Disk-backed source and function-range index used to resolve only this function's joins.
    /// @param data_type_lookup Immutable catalog already built for high-volume Data normalization.
    /// @param type_lookup_hits Atomic counter for function signature IDs resolved from the complete type catalog.
    /// @param type_lookup_catalog_misses Atomic counter for unknown IDs resolved by a complete table scan.
    /// @param type_lookup_fallbacks Atomic counter for signature IDs absent from the bounded catalog.
    /// @param field_dom_fallbacks Atomic counter for unusual selected field shapes parsed through the exact DOM path.
    /// @param calling_convention_lookup Small immutable map of saved convention IDs to their Ghidra names.
    /// @param convention_lookup_hits Atomic counter for convention IDs resolved without a SQLite query.
    /// @param convention_lookup_catalog_misses Atomic counter for absent IDs resolved by a complete convention scan.
    /// @param convention_lookup_fallbacks Atomic counter for IDs absent from the bounded convention map.
    /// @return Versioned common function payload with the source records and workspace fields.
    [[nodiscard]] static core::Result<MigrationEntity> build_function_entity(
        const GzfDatabaseRecord& function, std::string_view symbol_fields_json,
        const GzfProgramAddressDecoder& address_decoder,
        SourceRecordIndex& source_index, const GzfDataTypeLookup& data_type_lookup,
        std::atomic<std::uint64_t>& type_lookup_hits,
        std::atomic<std::uint64_t>& type_lookup_catalog_misses,
        std::atomic<std::uint64_t>& type_lookup_fallbacks,
        std::atomic<std::uint64_t>& field_dom_fallbacks,
        const GzfCallingConventionLookup& calling_convention_lookup,
        std::atomic<std::uint64_t>& convention_lookup_hits,
        std::atomic<std::uint64_t>& convention_lookup_catalog_misses,
        std::atomic<std::uint64_t>& convention_lookup_fallbacks,
        const core::EntityNamespaceInferencePlan& entity_namespace_plan) {
        static constexpr std::array<std::string_view, 4U> symbol_field_names{
            "Name", "Address", "Namespace", "Flags"};
        static constexpr std::array<std::string_view, 3U> function_field_names{
            "Flags", "Return DataType ID", "Calling Convention ID"};
        const auto selected_function_fields = selected_field_values(
            function.fields_json, function_field_names, function.key);
        if (!selected_function_fields)
            return std::unexpected(selected_function_fields.error());
        const auto selected_symbol_fields =
            selected_field_values(symbol_fields_json, symbol_field_names, function.key);
        if (!selected_symbol_fields)
            return std::unexpected(selected_symbol_fields.error());
        field_dom_fallbacks.fetch_add(
            static_cast<std::uint64_t>(selected_function_fields->used_dom_fallback) +
                static_cast<std::uint64_t>(selected_symbol_fields->used_dom_fallback),
            std::memory_order_relaxed);
        const auto& name = selected_symbol_fields->values[0U];
        const auto& address_value = selected_symbol_fields->values[1U];
        const auto& namespace_value = selected_symbol_fields->values[2U];
        const auto& symbol_flags_value = selected_symbol_fields->values[3U];
        const auto symbol_source_flags = unsigned_value(symbol_flags_value).value_or(0U);
        const bool imported_function = ghidra_symbol_source_name(symbol_source_flags) == "IMPORTED";
        const auto address = unsigned_value(address_value);
        if (!address)
            return std::unexpected(record_error(
                "A GZF function has no usable Symbol entry address", "Function Data", function.key));
        const auto source_entry = address_decoder.decode(*address);
        const bool external_function = !source_entry.starts_with("0x");
        auto entry = source_entry;
        if (external_function) {
            const auto function_name = name.is_string() ? name.get<std::string>() : std::string{};
            const auto namespace_id = unsigned_value(namespace_value);
            const auto namespace_key = namespace_id ? std::to_string(*namespace_id) : std::string{};
            const auto iat_key = source_index.external_iat_address(
                std::to_string(*address), function_name, namespace_key);
            if (!iat_key)
                return std::unexpected(iat_key.error());
            if (!*iat_key && imported_function)
                return std::unexpected(record_error(
                    "Ghidra provided no IAT address for the imported function", "Function Data", function.key));
            if (*iat_key) {
                std::uint64_t iat_address{};
                const auto& key_text = **iat_key;
                const auto [end, error] =
                    std::from_chars(key_text.data(), key_text.data() + key_text.size(), iat_address);
                if (error != std::errc{} || end != key_text.data() + key_text.size())
                    return std::unexpected(record_error(
                        "A GZF external function maps to an invalid IAT address", "Function Data", function.key));
                entry = address_decoder.decode(iat_address);
            }
        }
        auto function_name = name.is_string() ? name.get<std::string>() : std::string{};
        const bool has_source_name = !function_name.empty();
        if (function_name.empty()) {
            // A few saved FUNCTION symbols have no serialized name but a valid entry address. Preserve them with
            // Ghidra's conventional analysis-name pattern rather than aborting an otherwise valid project import.
            function_name = external_function ? "FUN_" + function.key : "FUN_" + entry.substr(2U);
        }
        const auto namespace_id = unsigned_value(namespace_value);
        const auto function_namespace = namespace_id
                                            ? resolve_namespace_path(source_index, *namespace_id)
                                            : core::Result<std::string>{std::string{}};
        if (!function_namespace)
            return std::unexpected(function_namespace.error());
        const bool infer_function_name = has_source_name && ghidra_symbol_source_name(symbol_source_flags) != "DEFAULT";
        const auto inferred_function = entity_namespace_plan.apply(
            infer_function_name ? std::string_view{function_name} : std::string_view{}, *function_namespace);
        if (infer_function_name)
            function_name = inferred_function.name;
        const auto function_namespace_name = inferred_function.namespace_name;
        const auto& function_flags_value = selected_function_fields->values[0U];
        const auto& return_type_value = selected_function_fields->values[1U];
        const auto& calling_convention_value = selected_function_fields->values[2U];
        const auto function_flags = unsigned_value(function_flags_value).value_or(0U);
        std::optional<std::uint64_t> thunk_target_function_id;
        if (source_index.function_thunk_targets_complete()) {
            thunk_target_function_id = source_index.cached_function_thunk_target(function.key);
        } else {
            const auto thunk_row = source_index.find_record("Thunk Functions", function.key);
            if (!thunk_row)
                return std::unexpected(thunk_row.error());
            if (*thunk_row) {
                static constexpr std::array<std::string_view, 1U> thunk_field_names{"Linked Function ID"};
                const auto selected_thunk_fields = selected_field_values(
                    (**thunk_row).fields_json, thunk_field_names, function.key);
                if (!selected_thunk_fields)
                    return std::unexpected(selected_thunk_fields.error());
                const auto target_id = unsigned_value(selected_thunk_fields->values.front());
                if (!target_id)
                    return std::unexpected(record_error(
                        "A GZF thunk has no linked function identity", "Thunk Functions", function.key));
                if (*target_id != std::numeric_limits<std::uint64_t>::max())
                    thunk_target_function_id = *target_id;
            }
        }
        std::optional<std::string> thunk_target_entry;
        if (thunk_target_function_id) {
            const auto target_symbol_id =
                std::to_string(std::bit_cast<std::int64_t>(*thunk_target_function_id));
            const std::string* target_symbol_fields = source_index.cached_function_symbol_fields(target_symbol_id);
            std::optional<std::string> owned_target_symbol_fields;
            if (target_symbol_fields == nullptr) {
                const auto target_symbol = source_index.find_record("Symbols", target_symbol_id);
                if (!target_symbol)
                    return std::unexpected(target_symbol.error());
                if (!*target_symbol)
                    return std::unexpected(record_error(
                        "A GZF thunk references a missing target function symbol", "Thunk Functions", function.key));
                owned_target_symbol_fields = std::move((**target_symbol).fields_json);
                target_symbol_fields = &*owned_target_symbol_fields;
            }
            const auto target_address = unsigned_value(field_value(*target_symbol_fields, "Address"));
            if (!target_address)
                return std::unexpected(record_error(
                    "A GZF thunk target function has no usable entry address", "Thunk Functions", function.key));
            thunk_target_entry = address_decoder.decode(*target_address);
            if (!thunk_target_entry->starts_with("0x")) {
                const auto target_name_value = field_value(*target_symbol_fields, "Name");
                const auto target_name = target_name_value.is_string()
                                              ? target_name_value.get<std::string>()
                                              : std::string{};
                const auto target_namespace_id = unsigned_value(field_value(*target_symbol_fields, "Namespace"));
                const auto target_namespace_key = target_namespace_id
                                                      ? std::to_string(*target_namespace_id)
                                                      : std::string{};
                const auto iat_key = source_index.external_iat_address(
                    std::to_string(*target_address), target_name, target_namespace_key);
                if (!iat_key)
                    return std::unexpected(iat_key.error());
                const auto target_symbol_flags =
                    unsigned_value(field_value(*target_symbol_fields, "Flags")).value_or(0U);
                if (!*iat_key && ghidra_symbol_source_name(target_symbol_flags) == "IMPORTED")
                    return std::unexpected(record_error(
                        "Ghidra provided no IAT address for the imported thunk target",
                        "Function Data", function.key));
                if (*iat_key) {
                    std::uint64_t iat_address{};
                    const auto& key_text = **iat_key;
                    const auto [end, error] =
                        std::from_chars(key_text.data(), key_text.data() + key_text.size(), iat_address);
                    if (error != std::errc{} || end != key_text.data() + key_text.size())
                        return std::unexpected(record_error(
                            "A GZF external thunk target maps to an invalid IAT address", "Function Data", function.key));
                    thunk_target_entry = address_decoder.decode(iat_address);
                }
            }
        }
        /// Holds signature values directly so normalization does not allocate one JSON map per parameter.
        struct ImportedParameter final {
            /// Zero-based source ordinal used to restore the signature's declared argument order.
            std::uint32_t ordinal{};
            /// Stable common model ID serialized after source order has been restored.
            std::string id;
            /// User-facing source parameter name, or a deterministic fallback for unnamed parameters.
            std::string name;
            /// Canonical ReCode datatype identity resolved from the source manager tables.
            std::string type_id;
            /// Optional Ghidra parameter comment retained in the common function signature.
            std::string comment;
            /// Source symbol key breaks malformed duplicate-ordinal ties deterministically.
            std::string source_key;
        };
        std::vector<ImportedParameter> parameters;
        const auto read_parameters = source_index.for_each_function_parameter_record(
            function.key, [&](const GzfDatabaseRecord& parameter) -> core::Result<void> {
                static constexpr std::array<std::string_view, 5U> parameter_field_names{
                    "Datatype", "Data Type ID", "Variable Offset", "Name", "Comment"};
                const auto selected_parameter_fields = selected_field_values(
                    parameter.fields_json, parameter_field_names, parameter.key);
                if (!selected_parameter_fields)
                    return std::unexpected(selected_parameter_fields.error());
                if (selected_parameter_fields->used_dom_fallback)
                    field_dom_fallbacks.fetch_add(1U, std::memory_order_relaxed);
                const auto& datatype_value = selected_parameter_fields->values[0U];
                const auto& alternate_datatype_value = selected_parameter_fields->values[1U];
                const auto source_type_id = unsigned_value(datatype_value)
                                                .value_or(unsigned_value(alternate_datatype_value).value_or(0U));
                if (source_type_id == 0U)
                    return std::unexpected(record_error(
                        "A GZF function parameter has no saved datatype identity", "Symbols", parameter.key));
                const auto canonical_type = function_type_identity(
                    source_index, data_type_lookup, source_type_id, type_lookup_hits,
                    type_lookup_catalog_misses, type_lookup_fallbacks);
                if (!canonical_type)
                    return std::unexpected(canonical_type.error());

                const auto& ordinal_field = selected_parameter_fields->values[2U];
                const auto ordinal_value = unsigned_value(ordinal_field);
                const auto ordinal = static_cast<std::uint32_t>(std::min<std::uint64_t>(
                    ordinal_value.value_or(static_cast<std::uint64_t>(parameters.size())), 0xffffffffU));
                const auto& raw_name = selected_parameter_fields->values[3U];
                const auto& comment = selected_parameter_fields->values[4U];
                auto parameter_name = raw_name.is_string() ? raw_name.get<std::string>() : std::string{};
                if (parameter_name.empty())
                    parameter_name = "param_" + std::to_string(ordinal + 1U);
                auto parameter_comment = comment.is_string() ? comment.get<std::string>() : std::string{};
                parameters.push_back(ImportedParameter{
                    ordinal, "ghidra.parameter." + parameter.key, std::move(parameter_name),
                    std::move(*canonical_type), std::move(parameter_comment),
                    parameter.key});
                return {};
            });
        if (!read_parameters)
            return std::unexpected(read_parameters.error());

        // Ghidra stores method receiver typing outside the ordinary parameter rows. Rebuild it only when the saved
        // convention, namespace, class descriptor, and a matching pointer datatype all agree.
        const auto calling_convention_id = unsigned_value(calling_convention_value);
        std::string calling_convention;
        if (calling_convention_id) {
            if (const auto cached = calling_convention_lookup.entries.find(*calling_convention_id);
                cached != calling_convention_lookup.entries.end()) {
                convention_lookup_hits.fetch_add(1U, std::memory_order_relaxed);
                calling_convention = cached->second;
            } else if (calling_convention_lookup.complete) {
                // The complete source table proves this ID has no saved convention; Ghidra's unresolved convention
                // behavior is the empty spelling, so a negative SQLite probe is unnecessary.
                convention_lookup_catalog_misses.fetch_add(1U, std::memory_order_relaxed);
            } else {
                convention_lookup_fallbacks.fetch_add(1U, std::memory_order_relaxed);
                const auto convention =
                    source_index.find_record("Calling Conventions", std::to_string(*calling_convention_id));
                if (!convention)
                    return std::unexpected(convention.error());
                if (*convention) {
                    const auto convention_name = field_value((**convention).fields_json, "Name");
                    if (convention_name.is_string())
                        calling_convention = convention_name.get<std::string>();
                }
            }
        }
        bool this_call{};
        if (calling_convention == "__thiscall" && !function_namespace->empty()) {
            const auto receiver_type = member_receiver_pointer_type(source_index, *function_namespace);
            if (!receiver_type)
                return std::unexpected(receiver_type.error());
            const bool has_receiver = std::ranges::any_of(parameters, [](const ImportedParameter& parameter) {
                return parameter.name == "this";
            });
            if (*receiver_type && !has_receiver) {
                // Thiscall's receiver occupies the first Windows x64 argument slot; shift saved explicit ordinals so
                // the decompiler binds source parameter 1 to RDX and parameter 2 to R8 as the original method does.
                for (auto& parameter : parameters) {
                    if (parameter.ordinal != std::numeric_limits<std::uint32_t>::max())
                        ++parameter.ordinal;
                }
                parameters.push_back(ImportedParameter{
                    0U, "ghidra.parameter.this." + function.key, "this", **receiver_type, "",
                    function.key + ":this"});
                this_call = true;
            }
        }
        std::ranges::sort(parameters, [](const ImportedParameter& left, const ImportedParameter& right) {
            return std::tie(left.ordinal, left.source_key) < std::tie(right.ordinal, right.source_key);
        });
        std::string parameter_models;
        if (parameters.size() > (parameter_models.max_size() - 2U) / 112U)
            return std::unexpected(record_error(
                "A normalized GZF function parameter list exceeds the supported size", "Function Data",
                function.key));
        parameter_models.reserve(parameters.size() * 112U + 2U);
        parameter_models.push_back('[');
        for (std::size_t index{}; index < parameters.size(); ++index) {
            const auto& parameter = parameters[index];
            if (index != 0U)
                parameter_models.push_back(',');
            parameter_models.append("{\"id\":");
            append_json_string(parameter_models, parameter.id);
            parameter_models.append(",\"name\":");
            append_json_string(parameter_models, parameter.name);
            parameter_models.append(",\"type_id\":");
            append_json_string(parameter_models, parameter.type_id);
            parameter_models.append(",\"ordinal\":");
            append_json_unsigned(parameter_models, parameter.ordinal);
            parameter_models.append(",\"storage\":\"\",\"indirect\":false,\"comment\":");
            append_json_string(parameter_models, parameter.comment);
            parameter_models.push_back('}');
        }
        parameter_models.push_back(']');

        // Keep only this function's ranges resident; all other ranges remain in the scratch index.
        std::string range_values;
        range_values.reserve(64U);
        range_values.push_back('[');
        bool first_range = true;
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
                if (!first_range)
                    range_values.push_back(',');
                first_range = false;
                range_values.append("{\"start\":");
                append_json_string(range_values, address_decoder.decode(static_cast<std::uint64_t>(*start)));
                range_values.append(",\"end\":");
                append_json_string(range_values, address_decoder.decode(end));
                range_values.push_back('}');
                return {};
            });
        if (!read_ranges)
            return std::unexpected(read_ranges.error());
        range_values.push_back(']');
        const auto return_type_id = unsigned_value(return_type_value);
        std::optional<std::string> canonical_return_type;
        // Ghidra persists DataType.DEFAULT with the sentinel ID 0 when a function has no authoritative return type.
        // It is not a real datatype row: publishing it as `ghidra.type.0` turns an inferred prototype into a fixed
        // unknown type and prevents the native decompiler from recovering the function's actual return and inputs.
        if (return_type_id && *return_type_id != 0U) {
            const auto resolved_return_type = function_type_identity(
                source_index, data_type_lookup, *return_type_id, type_lookup_hits,
                type_lookup_catalog_misses, type_lookup_fallbacks);
            if (!resolved_return_type)
                return std::unexpected(resolved_return_type.error());
            canonical_return_type = *resolved_return_type;
        }

        std::string payload_json;
        payload_json.reserve(768U);
        payload_json.append("{\"schema_version\":1,\"name\":");
        append_json_string(payload_json, function_name);
        payload_json.append(",\"entry\":");
        append_json_string(payload_json, entry);
        payload_json.append(",\"namespace\":");
        append_json_string(payload_json, function_namespace_name);
        payload_json.append(",\"body_ranges\":");
        payload_json.append(range_values);
        payload_json.append(",\"external\":");
        payload_json.append(external_function ? "true" : "false");
        payload_json.append(",\"no_return\":");
        payload_json.append((function_flags & 0x04U) != 0U ? "true" : "false");
        payload_json.append(",\"this_call\":");
        payload_json.append(this_call ? "true" : "false");
        payload_json.append(",\"variadic\":");
        payload_json.append((function_flags & 0x01U) != 0U ? "true" : "false");
        payload_json.append(",\"inline_hint\":");
        payload_json.append((function_flags & 0x02U) != 0U ? "true" : "false");
        payload_json.append(",\"parameters\":");
        payload_json.append(parameter_models);
        payload_json.append(",\"source_function_id\":");
        append_json_string(payload_json, function.key);
        if (thunk_target_entry) {
            payload_json.append(",\"thunk_target\":");
            append_json_string(payload_json, *thunk_target_entry);
        }
        if (canonical_return_type) {
            payload_json.append(",\"return_type_id\":");
            append_json_string(payload_json, *canonical_return_type);
        }
        if (!calling_convention.empty()) {
            payload_json.append(",\"calling_convention\":");
            append_json_string(payload_json, calling_convention);
        }
        // Function Data and Symbols source arrays are only inputs to the canonical mapping above. The downstream
        // project importer ignores the raw arrays, so retaining them here needlessly multiplies JSON bytes and
        // normalization work across every streamed function.
        payload_json.push_back('}');
        return MigrationEntity{"function", "function:" + entry + ":" + function.key, std::move(payload_json)};
    }

    /// Resolves one namespace chain through primary-key lookups instead of an in-memory symbol-to-path map.
    /// @param source_index Disk-backed row index containing the Symbols manager table.
    /// @param namespace_id Decimal Ghidra Symbol ID naming the parent namespace, or zero for the global namespace.
    /// @return `::`-joined namespace path, empty for global/missing/non-namespace parents, or an index diagnostic.
    [[nodiscard]] static core::Result<std::string> resolve_namespace_path(
        SourceRecordIndex& source_index, std::uint64_t namespace_id) {
        if (const auto cached = source_index.cached_namespace_path(namespace_id); cached)
            return *cached;
        std::vector<std::string> components;
        std::set<std::string> visited;
        std::string current{std::to_string(namespace_id)};
        while (current != "0") {
            if (visited.size() >= maximum_relationship_depth)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "A GZF namespace parent chain exceeds the supported depth",
                    "Flatten unusually deep source namespaces in Ghidra and retry the migration."));
            if (!visited.insert(current).second) {
                source_index.cache_namespace_path(namespace_id, {});
                return std::string{};
            }
            const auto row = source_index.find_record("Symbols", current);
            if (!row)
                return std::unexpected(row.error());
            if (!*row) {
                source_index.cache_namespace_path(namespace_id, {});
                return std::string{};
            }
            const auto type = field_value((**row).fields_json, "Symbol Type");
            const auto name = field_value((**row).fields_json, "Name");
            const auto parent_id = unsigned_value(field_value((**row).fields_json, "Namespace"));
            // Ghidra stores imported functions beneath a Library namespace (SymbolType.LIBRARY, ID 1).
            // Preserve that component in the canonical namespace path instead of dropping the DLL identity; ordinary
            // namespaces and classes remain IDs 3 and 4. This lets source generation distinguish same-named exports
            // from different libraries without joining imports by name alone.
            if (!type.is_number_integer() || (type.get<std::int64_t>() != 1 && type.get<std::int64_t>() != 3 &&
                                              type.get<std::int64_t>() != 4) ||
                !name.is_string() || name.get<std::string>().empty() || !parent_id) {
                source_index.cache_namespace_path(namespace_id, {});
                return std::string{};
            }
            components.push_back(name.get<std::string>());
            current = std::to_string(*parent_id);
        }
        std::string path;
        for (auto component = components.rbegin(); component != components.rend(); ++component) {
            if (!path.empty())
                path += "::";
            path += *component;
        }
        source_index.cache_namespace_path(namespace_id, path);
        return path;
    }

    /// Builds the common instruction model directly, avoiding a JSON dump and parse for every source instruction.
    /// @param row Saved Instructions-table row with its prototype identity.
    /// @param input Address and bounded bytes already decoded by the owning source-scan thread.
    /// @param instruction_decoder Worker-owned Sleigh decoder and source processor context.
    /// @param instruction_prototypes Bounded prototype-byte cache populated before instruction extraction.
    /// @param source_index Worker-safe fallback lookup for prototypes omitted from the cache.
    /// @return Canonical instruction with the same fields produced by the legacy JSON promotion path.
    [[nodiscard]] static core::Result<core::Instruction> build_instruction_snapshot(
        const GzfDatabaseRecord& row, const GzfInstructionInput& input,
        const GzfInstructionDecoder& instruction_decoder,
        const GzfInstructionPrototypeCache& instruction_prototypes, SourceRecordIndex& source_index) {
        const auto prototype_id = field_value(row.fields_json, "Proto ID");
        if (!prototype_id.is_number_integer())
            return std::unexpected(record_error(
                "A saved Ghidra instruction has no prototype ID", "Instructions", row.key));
        const auto prototype_key = std::to_string(prototype_id.get<std::int64_t>());
        std::vector<std::uint8_t> fallback_prototype_bytes;
        const std::vector<std::uint8_t>* prototype_bytes{};
        if (const auto cached = instruction_prototypes.bytes_by_id.find(prototype_key);
            cached != instruction_prototypes.bytes_by_id.end()) {
            prototype_bytes = &cached->second;
        } else {
            const auto prototype = source_index.find_record_from_worker("Prototypes", prototype_key);
            if (!prototype)
                return std::unexpected(prototype.error());
            if (!*prototype)
                return std::unexpected(record_error(
                    "A saved Ghidra instruction references a missing prototype", "Instructions", row.key));
            const auto decoded = binary_field_bytes(field_value((**prototype).fields_json, "Bytes"));
            if (decoded)
                fallback_prototype_bytes = *decoded;
            prototype_bytes = &fallback_prototype_bytes;
        }
        if (prototype_bytes->empty() || prototype_bytes->size() > GzfInstructionBytes::capacity)
            return std::unexpected(record_error(
                "A saved Ghidra instruction prototype has invalid instruction bytes", "Instructions", row.key));

        const auto exact_memory_bytes = input.memory_bytes.view();
        const bool has_exact_memory_bytes = !exact_memory_bytes.empty();
        const auto initial_bytes = has_exact_memory_bytes
                                       ? exact_memory_bytes
                                       : std::span<const std::uint8_t>{*prototype_bytes};
        const auto initial_length = std::min(prototype_bytes->size(), initial_bytes.size());
        if (initial_length == 0U)
            return std::unexpected(record_error(
                "A saved Ghidra instruction has no usable prototype or memory bytes", "Instructions", row.key));

        core::Instruction instruction;
        instruction.key.address = input.address;
        instruction.key.entity = core::EntityId{core::make_identifier(
            "instruction-" + input.address.space.name(), input.address.offset)};
        instruction.length = initial_length;
        std::vector<std::uint8_t> owned_initial_bytes(
            initial_bytes.begin(), initial_bytes.begin() + static_cast<std::ptrdiff_t>(initial_length));
        instruction.bytes = core::Bytes{std::move(owned_initial_bytes)};
        instruction.mnemonic = "UNKNOWN";
        instruction.architecture = "unknown";
        instruction.provenance = "ghidra_gzf";
        instruction.assembly = instruction.mnemonic;
        instruction.flow.kind = core::FlowKind::none;
        instruction.flow.has_fallthrough = true;

        if (instruction_decoder.decoder && input.address.space == "ram") {
            auto decoded = instruction_decoder.decoder->decode(
                input.address.offset, initial_bytes, instruction_decoder.context);
            if (decoded) {
                instruction.length = decoded->length;
                instruction.bytes = core::Bytes{std::move(decoded->bytes)};
                instruction.mnemonic = std::move(decoded->mnemonic);
                instruction.assembly = instruction.mnemonic;
                instruction.operands.reserve(decoded->operands.size());
                for (auto& decoded_operand : decoded->operands) {
                    core::InstructionOperand operand;
                    operand.text = std::move(decoded_operand.text);
                    instruction.assembly.append(instruction.operands.empty() ? " " : ", ");
                    instruction.assembly.append(operand.text);
                    instruction.operands.push_back(std::move(operand));
                }
                instruction.flow.kind = canonical_flow_kind(decoded->flow.kind);
                instruction.flow.has_fallthrough = instruction.flow.kind != core::FlowKind::branch &&
                                                   instruction.flow.kind != core::FlowKind::indirect_branch &&
                                                   instruction.flow.kind != core::FlowKind::return_op;
                instruction.flow.terminal = !instruction.flow.has_fallthrough;
                // Prototype bytes are templates; only exact saved memory bytes may yield an address-specific edge.
                if (has_exact_memory_bytes && decoded->flow.target && decoded->flow.target->space == "ram")
                    instruction.flow.target = core::Address{
                        core::AddressSpaceId{"ram"}, decoded->flow.target->offset};
            }
        }
        return instruction;
    }

    /// Builds a source-row payload with its versioned schema fields and a decoded manager address when applicable.
    /// @param table MasterTable schema descriptor for the row.
    /// @param row Serialized row from the native DB reader.
    /// @param address_decoder Saved Program address map decoder.
    /// @param source_index Disk-backed primary-key index for datatype, prototype, and namespace joins.
    /// @param instruction_decoder Optional native decoder for exact saved memory bytes and language context.
    /// @param builtin_type_widths ABI widths from the source Program, used when built-in rows omit their lengths.
    /// @return Common payload object with lossless typed source columns, or a malformed-field diagnostic.
    [[nodiscard]] static core::Result<Json> build_record_payload(
        const GzfTableDescriptor& table, const GzfDatabaseRecord& row,
        const GzfProgramAddressDecoder& address_decoder,
        SourceRecordIndex& source_index, const GzfInstructionDecoder& instruction_decoder,
        const GzfBuiltinTypeWidths& builtin_type_widths,
        const GzfInstructionPrototypeCache& instruction_prototypes,
        const GzfDataTypeLookup* data_type_lookup = nullptr,
        const GzfInstructionBytes* prefetched_instruction_bytes = nullptr,
        const core::EntityNamespaceInferencePlan* entity_namespace_plan = nullptr,
        const std::unordered_map<std::uint64_t, std::uint64_t>* nested_composite_type_category_ids = nullptr) {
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
                const auto cached = data_type_lookup == nullptr ? GzfDataTypeLookup::Entries::const_iterator{}
                                                                 : data_type_lookup->entries.find(*type_id);
                if (data_type_lookup != nullptr && cached != data_type_lookup->entries.end()) {
                    payload["data_type_id"] = cached->second.canonical_identity;
                    payload["byte_length"] = cached->second.byte_length;
                    if (cached->second.source_name)
                        payload["data_type_name"] = *cached->second.source_name;
                    else if (cached->second.source_name_requires_lookup) {
                        const auto type_name = source_type_name(source_index, *type_id);
                        if (!type_name)
                            return std::unexpected(type_name.error());
                        if (*type_name)
                            payload["data_type_name"] = **type_name;
                    }
                } else {
                    const auto canonical = resolved_data_type_identity(source_index, data_type_lookup, *type_id);
                    if (!canonical)
                        return std::unexpected(canonical.error());
                    payload["data_type_id"] = *canonical;
                    // The runtime can still render an uncached type from its canonical imported descriptor.
                    payload["byte_length"] = 0U;
                    const auto type_name = source_type_name(source_index, *type_id);
                    if (!type_name)
                        return std::unexpected(type_name.error());
                    if (*type_name)
                        payload["data_type_name"] = **type_name;
                }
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
            const auto namespace_path = resolve_namespace_path(source_index, *namespace_id);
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
            // Import pointer labels represent address-backed globals even when Ghidra saved the row as LABEL.
            // Keeping them as GLOBAL_VAR makes them searchable through the ordinary global-symbol projection.
            payload["symbol_type"] = has_source_name && name.get_ref<const std::string&>().starts_with("__imp_")
                                          ? "GLOBAL_VAR"
                                          : type_name;
            payload["source"] = ghidra_symbol_source_name(*flags);
            payload["primary"] = !primary.is_null();
            payload["external"] = address != payload.end() && address->is_string() &&
                                   !address->get_ref<const std::string&>().starts_with("0x");
            const auto data_address_id = unsigned_value(field_value(row.fields_json, "Address"));
            if ((*symbol_type_id == 0U || *symbol_type_id == 8U) && has_source_name && data_address_id) {
                const auto signed_address = std::bit_cast<std::int64_t>(*data_address_id);
                const auto data_type = source_index.find_symbol_data_type(std::to_string(signed_address));
                if (!data_type)
                    return std::unexpected(data_type.error());
                if (*data_type)
                    payload["data_type_id"] = **data_type;
            }
        }
        if (entity_kind(table.name) == "data_type") {
            const auto model = build_data_type_model(
                table.name, row, source_index, builtin_type_widths, data_type_lookup, entity_namespace_plan,
                nested_composite_type_category_ids);
            if (!model)
                return std::unexpected(model.error());
            payload["model"] = *model;
        }
        if (table.name == "Instructions") {
            const auto prototype_id = field_value(row.fields_json, "Proto ID");
            if (!prototype_id.is_number_integer())
                return std::unexpected(record_error(
                    "A saved Ghidra instruction has no prototype ID", table.name, row.key));
            const auto prototype_key = std::to_string(prototype_id.get<std::int64_t>());
            std::vector<std::uint8_t> fallback_prototype_bytes;
            const std::vector<std::uint8_t>* prototype_bytes{};
            if (const auto cached = instruction_prototypes.bytes_by_id.find(prototype_key);
                cached != instruction_prototypes.bytes_by_id.end()) {
                prototype_bytes = &cached->second;
            } else {
                const auto prototype = source_index.find_record_from_worker("Prototypes", prototype_key);
                if (!prototype)
                    return std::unexpected(prototype.error());
                if (!*prototype)
                    return std::unexpected(record_error(
                        "A saved Ghidra instruction references a missing prototype", table.name, row.key));
                const auto decoded = binary_field_bytes(field_value((**prototype).fields_json, "Bytes"));
                if (decoded)
                    fallback_prototype_bytes = *decoded;
                prototype_bytes = &fallback_prototype_bytes;
            }
            if (prototype_bytes->empty() || prototype_bytes->size() > 16U)
                return std::unexpected(record_error(
                    "A saved Ghidra instruction prototype has invalid instruction bytes", table.name, row.key));
            // Prototype rows are emitted once as instruction_prototype entities; this stable link avoids copying the
            // full prototype schema into every instruction while retaining the complete source record in the snapshot.
            payload["prototype_id"] = prototype_key;

            const auto encoded_address = parse_signed_key(row.key);
            if (!encoded_address)
                return std::unexpected(record_error(
                    "A saved Ghidra instruction has a nonnumeric address key", table.name, row.key));
            const auto decoded_address = address_decoder.decode(static_cast<std::uint64_t>(*encoded_address));
            const auto address_offset = parse_default_space_address(decoded_address);
            GzfInstructionBytes owned_instruction_bytes;
            const GzfInstructionBytes* instruction_bytes = prefetched_instruction_bytes;
            if (instruction_bytes == nullptr && address_offset) {
                auto sampled = source_index.instruction_bytes_at(*address_offset);
                if (!sampled)
                    return std::unexpected(sampled.error());
                owned_instruction_bytes = std::move(*sampled);
                instruction_bytes = &owned_instruction_bytes;
            }
            const auto exact_memory_bytes = instruction_bytes == nullptr
                                                ? std::span<const std::uint8_t>{}
                                                : instruction_bytes->view();
            const bool has_exact_memory_bytes = !exact_memory_bytes.empty();
            const auto prototype_span = std::span<const std::uint8_t>{*prototype_bytes};
            const auto initial_bytes = has_exact_memory_bytes ? exact_memory_bytes : prototype_span;
            const auto initial_length = std::min(prototype_bytes->size(), initial_bytes.size());
            payload["length"] = initial_length;
            payload["bytes_hex"] = hexadecimal_bytes(initial_bytes.first(initial_length));
            payload["mnemonic"] = "UNKNOWN";
            payload["operands"] = Json::array();
            payload["flow_type"] = "FALL_THROUGH";
            payload["decode_status"] = has_exact_memory_bytes ? "memory_bytes_only" : "prototype_bytes_only";

            if (instruction_decoder.decoder && address_offset && initial_length != 0U) {
                const auto decoded = instruction_decoder.decoder->decode(
                    *address_offset, initial_bytes.first(initial_bytes.size()), instruction_decoder.context);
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
                    // Prototype bytes are instruction templates: their embedded relative displacement is not the
                    // saved program's address-specific operand. Never derive a control-flow edge from that template.
                    if (has_exact_memory_bytes && decoded->flow.target && decoded->flow.target->space == "ram")
                        payload["flow_target"] = "0x" + hexadecimal(decoded->flow.target->offset);
                    payload["decode_status"] = "decoded";
                } else {
                    payload["decode_status"] = has_exact_memory_bytes ? "memory_bytes_only"
                                                                         : "prototype_bytes_only";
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

    /// Selects the source SLA and prepares the architecture context for one GZF instruction worker.
    /// @param language_id Persisted Ghidra language ID from the Program properties.
    /// @param runtime_sharing Shared mode avoids duplicate tables; isolated mode prevents peer workers from sharing a lock.
    /// @return Optional decoder setup; unsupported languages retain their saved bytes and manager fields.
    [[nodiscard]] static GzfInstructionDecoder create_instruction_decoder(
        std::string_view language_id,
        sleigh_runtime::DecoderRuntimeSharing runtime_sharing = sleigh_runtime::DecoderRuntimeSharing::shared) {
        GzfInstructionDecoder result;
        try {
            if (language_id == "x86:LE:64:default") {
                result.decoder = std::make_unique<sleigh_runtime::Decoder>("x86-64.sla", runtime_sharing);
                result.context = sleigh_runtime::ProcessorContext{{{"addrsize", 2}, {"opsize", 1},
                                                                    {"rexprefix", 0}, {"longMode", 1}}};
            } else if (language_id.starts_with("ARM:LE:32:")) {
                result.decoder = std::make_unique<sleigh_runtime::Decoder>("ARM8_le.sla", runtime_sharing);
            }
        } catch (const std::exception&) {
            // A missing local SLA must not make a valid source database unreadable; raw prototype bytes remain intact.
            result.decoder.reset();
        }
        return result;
    }

    /// Limits parallel instruction decode to large tables and languages with bundled SLA coverage.
    /// @param instruction_count Persisted Ghidra instruction row count available for extraction.
    /// @param language_id Source Program language identity.
    /// @return Up to fifteen isolated runtimes for supported large imports, or one for small or unsupported programs.
    [[nodiscard]] static std::size_t recommended_instruction_worker_count(
        std::uint64_t instruction_count, std::string_view language_id) {
        constexpr std::uint64_t parallel_threshold{4'096U};
        if (instruction_count < parallel_threshold ||
            (language_id != "x86:LE:64:default" && !language_id.starts_with("ARM:LE:32:")))
            return 1U;

        const auto available_threads = std::thread::hardware_concurrency();
        if (available_threads <= 2U)
            return 1U;
        return std::min(maximum_instruction_decode_workers,
                        static_cast<std::size_t>(available_threads - 1U));
    }

    /// Limits independent Function Data joins to large imports and reserves CPU capacity for archive and RPC work.
    /// @param function_count Saved Function Data rows expected from the source database.
    /// @return Up to twelve workers for large imports, or one for small imports or hosts with at most two threads.
    [[nodiscard]] static std::size_t recommended_function_worker_count(std::uint64_t function_count) {
        constexpr std::uint64_t parallel_threshold{256U};
        if (function_count < parallel_threshold)
            return 1U;
        const auto available_threads = std::thread::hardware_concurrency();
        if (available_threads <= 2U)
            return 1U;
        return std::min(maximum_function_transform_workers, static_cast<std::size_t>(available_threads - 1U));
    }

    /// Enables parallel edge serialization only when a source program has enough references to amortize batch barriers.
    /// @param reference_count Exact logical FROM REFS cardinality counted before extraction.
    /// @return Up to eight workers for large tables, or one for small imports and CPU-constrained hosts.
    [[nodiscard]] static std::size_t recommended_reference_worker_count(std::uint64_t reference_count) {
        constexpr std::uint64_t parallel_threshold{4'096U};
        if (reference_count < parallel_threshold)
            return 1U;
        const auto available_threads = std::thread::hardware_concurrency();
        if (available_threads <= 2U)
            return 1U;
        return std::min(maximum_reference_transform_workers, static_cast<std::size_t>(available_threads - 1U));
    }

    /// Limits parallel normalization to Data tables large enough to amortize worker setup and batch synchronization.
    /// @param data_row_count Persisted Ghidra defined-data row count.
    /// @return Bounded worker count, or one for small tables and hosts with at most two hardware threads.
    [[nodiscard]] static std::size_t recommended_data_worker_count(std::uint64_t data_row_count) {
        constexpr std::uint64_t parallel_threshold{2'048U};
        if (data_row_count < parallel_threshold)
            return 1U;
        const auto available_threads = std::thread::hardware_concurrency();
        if (available_threads <= 2U)
            return 1U;
        return std::min(maximum_source_transform_workers, static_cast<std::size_t>(available_threads - 1U));
    }

    /// Parallelizes expensive datatype graph joins only for source tables large enough to amortize worker setup.
    /// @param type_row_count Number of rows in the current datatype manager table.
    /// @return Up to eight bounded readers for tables with at least 512 rows, or one for smaller/limited hosts.
    [[nodiscard]] static std::size_t recommended_data_type_worker_count(std::uint64_t type_row_count) {
        constexpr std::uint64_t parallel_threshold{512U};
        if (type_row_count < parallel_threshold)
            return 1U;
        const auto available_threads = std::thread::hardware_concurrency();
        if (available_threads <= 2U)
            return 1U;
        return std::min(maximum_source_transform_workers, static_cast<std::size_t>(available_threads - 1U));
    }

    /// Parallelizes opaque GZF row decoding only when a table can amortize worker and bounded-batch setup.
    /// @param source_row_count Number of rows in a generic database-record or reference-storage table.
    /// @return Up to eight decoders for tables with at least 2,048 rows, or one for small/limited hosts.
    [[nodiscard]] static std::size_t recommended_raw_record_worker_count(std::uint64_t source_row_count) {
        constexpr std::uint64_t parallel_threshold{2'048U};
        if (source_row_count < parallel_threshold)
            return 1U;
        const auto available_threads = std::thread::hardware_concurrency();
        if (available_threads <= 2U)
            return 1U;
        return std::min(maximum_source_transform_workers, static_cast<std::size_t>(available_threads - 1U));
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

    /// Maps Sleigh's flow classification to the equivalent canonical listing classification.
    /// @param kind Flow class returned by the worker-owned Sleigh decoder.
    /// @return The value previously recovered from the provider-neutral flow-type label.
    [[nodiscard]] static core::FlowKind canonical_flow_kind(sleigh_runtime::FlowKind kind) noexcept {
        switch (kind) {
        case sleigh_runtime::FlowKind::none:
            return core::FlowKind::none;
        case sleigh_runtime::FlowKind::branch:
            return core::FlowKind::branch;
        case sleigh_runtime::FlowKind::conditional_branch:
            return core::FlowKind::conditional_branch;
        case sleigh_runtime::FlowKind::conditional_call:
        case sleigh_runtime::FlowKind::call:
            // The established migration schema maps both source labels to the common `call` value.
            return core::FlowKind::call;
        case sleigh_runtime::FlowKind::indirect_branch:
            return core::FlowKind::indirect_branch;
        case sleigh_runtime::FlowKind::indirect_call:
            return core::FlowKind::indirect_call;
        case sleigh_runtime::FlowKind::return_op:
            return core::FlowKind::return_op;
        }
        return core::FlowKind::none;
    }

    /// Validates a compact decoded field array before exposing its typed field values to an entity mapper.
    /// @param fields_json JSON array emitted by GzfDatabaseReader for one primary record.
    /// @param record_key Source record key used to identify malformed arrays in diagnostics.
    /// @return Parsed JSON array or a structural source-record diagnostic.
    [[nodiscard]] static core::Result<Json> parsed_fields(std::string_view fields_json, std::string_view record_key) {
        auto fields = Json::parse(fields_json, nullptr, false);
        if (!fields.is_array())
            return std::unexpected(record_error("A GZF record's decoded fields are not an array", {}, record_key));
        return fields;
    }

    /// Validates and parses one native record using its key to retain source provenance in a malformed-row error.
    /// @param record Native DB row whose decoded field array is being checked.
    /// @return Parsed JSON array or a structural source-record diagnostic.
    [[nodiscard]] static core::Result<Json> parsed_fields(const GzfDatabaseRecord& record) {
        return parsed_fields(record.fields_json, record.key);
    }

    /// Emits one entity and advances the same progress family only after the destination sink accepts it.
    /// @param entity Common entity record to persist.
    /// @param accept Caller-owned project snapshot sink.
    /// @param progress Counter that publishes aggregate-only progress updates.
    /// @return Success or the exact error returned by the entity sink.
    [[nodiscard]] static core::Result<void> emit(
        MigrationEntity entity, const MigrationEntityHandler& accept, ProgressTracker& progress) {
        const auto record_count = static_cast<std::uint64_t>(entity.record_count());
        const auto kind = progress.retain_kind(entity.kind);
        const auto result = accept(std::move(entity));
        if (!result)
            return std::unexpected(result.error());
        progress.accepted(kind, record_count);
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
        if (!inspection.source_snapshot_id.empty())
            return inspection.source_snapshot_id;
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
