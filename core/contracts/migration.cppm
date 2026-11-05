// Module purpose: This module defines provider-neutral source migration contracts so individual importers can accept
// files or directories, validate their own format, and stream common project entities without coupling callers to a
// source application's storage model.
export module recode.core.contracts.migration;

import std;
import recode.core.diagnostics;
import recode.core.instruction;
import recode.core.memory_region;
import recode.core.operand;
import recode.core.pcode;
import recode.core.reference;
import recode.core.storage_location;

export namespace recode::core::contracts {

/// Maximum source rows a provider may carry in one typed reference envelope.
inline constexpr std::size_t maximum_migration_reference_batch_rows{2'048U};

/// Maximum source instruction rows a provider may carry in one typed migration envelope.
inline constexpr std::size_t maximum_migration_instruction_batch_rows{8'192U};

/// Identifies whether a migration source resolves to one file or a directory tree.
enum class MigrationSourceKind : std::uint8_t {
    /// A single file such as a packed database or archive.
    file,
    /// A directory tree such as an unpacked project folder.
    directory
};

/// Names one user-selected source location without imposing a format-specific extension or container rule.
struct MigrationSource final {
    /// Absolute or caller-relative path to the file or directory being inspected.
    std::filesystem::path path;
};

/// Describes a format offered by one registered migration provider.
struct MigrationFormat final {
    /// Stable lowercase identity used in configuration and RPC requests.
    std::string id;
    /// Human-readable program and format label shown to the user.
    std::string display_name;
    /// Source kinds accepted by this format implementation.
    std::vector<MigrationSourceKind> source_kinds;
    /// Optional filename suffix hints for file pickers; validation remains content-aware.
    std::vector<std::string> extension_hints;
};

/// Reports the result of checking that a chosen path belongs to a selected migration format.
struct MigrationSourceInspection final {
    /// Format descriptor that accepted or rejected the selected source.
    MigrationFormat format;
    /// Canonical source path after filesystem validation.
    std::filesystem::path path;
    /// Detected file or directory kind.
    MigrationSourceKind source_kind{MigrationSourceKind::file};
    /// Display-safe source name used in project metadata and progress messages.
    std::string source_name;
    /// Physical source size when the source is one file; zero for a directory or unavailable size.
    std::uint64_t source_size_bytes{};
    /// Stable provider snapshot identity available before extraction when the format can compute one.
    /// The final manifest must report this identity unchanged so streamed imports can publish deterministic records.
    std::string source_snapshot_id;
    /// Provider-neutral JSON object containing format-specific metadata that downstream import can retain.
    std::string metadata_json{"{}"};
};

/// Represents one normalized entity extracted from any supported migration source.
struct MigrationMemoryRegion final {
    /// Generic mapped-memory facts emitted by a source importer.
    MemoryRegion region;
    /// Initialized bytes covering the complete inclusive region range.
    std::vector<std::uint8_t> bytes;
};

/// Represents one normalized entity extracted from any supported migration source.
struct MigrationEntity final {
    /// Stable entity family such as `function`, `symbol`, `memory_block`, or `bookmark`.
    std::string kind;
    /// Stable source identity scoped to the original source snapshot.
    std::string source_id;
    /// Versioned common entity record encoded by the provider as one valid UTF-8 JSON object.
    std::string payload_json;
    /// Optional bounded typed batch for high-cardinality references, avoiding one JSON envelope per row.
    /// Ordinary single-record providers leave this empty and continue to use `payload_json`.
    std::vector<Reference> reference_batch;
    /// Optional bounded typed instruction batch, avoiding per-instruction JSON encode/decode round trips.
    /// Ordinary single-record providers leave this empty and continue to use `payload_json`.
    std::vector<Instruction> instruction_batch;
    /// Optional initialized memory range that avoids hex expansion and JSON parsing in high-volume imports.
    std::optional<MigrationMemoryRegion> memory_region;

    /// Returns the logical source records represented by this envelope.
    [[nodiscard]] std::size_t record_count() const noexcept {
        if (!reference_batch.empty())
            return reference_batch.size();
        return instruction_batch.empty() ? 1U : instruction_batch.size();
    }

    /// Returns a conservative owned-memory estimate used by bounded producer/consumer queues.
    [[nodiscard]] std::size_t accounted_bytes() const noexcept {
        std::size_t total{sizeof(*this)};
        const auto add = [&total](std::size_t bytes) {
            total = bytes > std::numeric_limits<std::size_t>::max() - total
                        ? std::numeric_limits<std::size_t>::max()
                        : total + bytes;
        };
        add(kind.capacity());
        add(source_id.capacity());
        add(payload_json.capacity());
        if (reference_batch.capacity() > std::numeric_limits<std::size_t>::max() / sizeof(Reference))
            return std::numeric_limits<std::size_t>::max();
        add(reference_batch.capacity() * sizeof(Reference));
        for (const auto& reference : reference_batch) {
            add(reference.id.value().capacity());
            add(reference.source.space.name().capacity());
            add(reference.provenance.capacity());
            add(reference.location_name.capacity());
            if (reference.target)
                add(reference.target->space.name().capacity());
            if (reference.target_entity)
                add(reference.target_entity->value().capacity());
        }
        if (instruction_batch.capacity() > std::numeric_limits<std::size_t>::max() / sizeof(Instruction))
            return std::numeric_limits<std::size_t>::max();
        add(instruction_batch.capacity() * sizeof(Instruction));
        if (memory_region) {
            add(memory_region->region.id.value().capacity());
            add(memory_region->region.range.start.space.name().capacity());
            add(memory_region->region.range.end.space.name().capacity());
            add(memory_region->region.name.capacity());
            add(memory_region->region.provenance.capacity());
            add(memory_region->bytes.capacity());
        }
        const auto add_product = [&add](std::size_t count, std::size_t item_size) {
            if (item_size != 0U && count > std::numeric_limits<std::size_t>::max() / item_size) {
                add(std::numeric_limits<std::size_t>::max());
                return;
            }
            add(count * item_size);
        };
        const auto add_location = [&add](const StorageLocation& location) {
            add(location.space.name().capacity());
        };
        for (const auto& instruction : instruction_batch) {
            add(instruction.key.entity.value().capacity());
            add(instruction.key.address.space.name().capacity());
            add(instruction.bytes.values().capacity());
            add(instruction.mnemonic.capacity());
            add(instruction.assembly.capacity());
            add_product(instruction.operands.capacity(), sizeof(InstructionOperand));
            add(instruction.instruction_mask.capacity());
            add(instruction.architecture.capacity());
            add(instruction.provenance.capacity());
            add(instruction.pcode.instruction.space.name().capacity());
            add_product(instruction.pcode.operations.capacity(), sizeof(PcodeOp));
            for (const auto& operand : instruction.operands) {
                add(operand.text.capacity());
                add(operand.value_mask.capacity());
                add_product(operand.objects.capacity(), sizeof(OperandObject));
                if (operand.address)
                    add(operand.address->space.name().capacity());
                if (operand.register_value) {
                    add(operand.register_value->name.capacity());
                    add_location(operand.register_value->storage);
                    add(operand.register_value->display_name.capacity());
                    if (operand.register_value->parent)
                        add(operand.register_value->parent->capacity());
                }
            }
            for (const auto& operation : instruction.pcode.operations) {
                if (operation.output)
                    add_location(*operation.output);
                add_product(operation.inputs.capacity(), sizeof(StorageLocation));
                for (const auto& input : operation.inputs)
                    add_location(input);
                if (operation.memory_space)
                    add(operation.memory_space->name().capacity());
            }
            if (instruction.flow.target)
                add(instruction.flow.target->space.name().capacity());
            if (instruction.flow.indirect_target)
                add_location(*instruction.flow.indirect_target);
        }
        return total;
    }
};

/// Describes one entity family and its source-side cardinality for a migration result or progress view.
struct MigrationEntityProgress final {
    /// Stable normalized entity family emitted by the migration provider.
    std::string kind;
    /// Human-readable entity family shown in the progress view.
    std::string display_name;
    /// Number of entities already extracted or committed for this family.
    std::uint64_t completed{};
    /// Total number of entities expected for this family when known.
    std::uint64_t total{};
    /// Whether this family is currently running or has reached a terminal state.
    bool complete{};
};

/// Carries a bounded migration progress snapshot suitable for local RPC notification delivery.
struct MigrationProgressSnapshot final {
    /// Stable phase identifier such as validation, extraction, persistence, or projection.
    std::string phase;
    /// Short user-facing explanation of the current migration step.
    std::string message;
    /// Normalized entity family currently being processed, or empty between families.
    std::string active_kind;
    /// Completed work units across all phases used to derive an overall percentage.
    std::uint64_t completed_work{};
    /// Total work units across all phases; a zero total means the percentage is indeterminate.
    std::uint64_t total_work{};
    /// Current count and completion status for every family already discovered.
    std::vector<MigrationEntityProgress> entities;
    /// Counts already committed through the destination event log and SQLite projection.
    std::vector<MigrationEntityProgress> projection_entities;
};

/// Holds the final source identity and entity counts reported by a migration provider.
struct MigrationManifest final {
    /// Stable format identity that produced this snapshot.
    std::string format_id;
    /// Normalized source location reported by the provider.
    std::filesystem::path source_path;
    /// Digest or provider identity for the exact source snapshot when available.
    std::string source_snapshot_id;
    /// Provider-neutral JSON object containing program identity and supported metadata.
    std::string metadata_json{"{}"};
    /// Count of each normalized entity family emitted by the provider.
    std::vector<MigrationEntityProgress> entities;
};

/// Pulls the next normalized entity from a bounded provider stream; an empty optional marks successful end-of-stream.
using MigrationEntityReader = std::function<Result<std::optional<MigrationEntity>>() >;

/// Reads the latest bounded extraction counters while a destination consumes the stream concurrently.
using MigrationEntityProgressReader = std::function<std::vector<MigrationEntityProgress>()>;

/// Consumes one extracted record and returns a project-layer diagnostic when it cannot be retained.
using MigrationEntityHandler = std::function<Result<void>(MigrationEntity)>;

/// Receives bounded progress snapshots while format inspection, extraction, and migration work proceeds.
using MigrationProgressHandler = std::function<void(const MigrationProgressSnapshot&)>;

/// Defines the reusable boundary implemented by every source-application migration provider.
class IProjectMigrator {
public:
    /// Releases a provider through its implementation-defined lifetime boundary.
    virtual ~IProjectMigrator() = default;

    /// Returns the stable format identity and source-selection hints exposed by this provider.
    /// @return Format metadata safe for a catalog or selector; no source file contents are included.
    [[nodiscard]] virtual MigrationFormat format() const = 0;

    /// Validates a file or folder against this provider's source format before extraction begins.
    /// @param source User-selected filesystem path; the provider must reject missing paths and wrong formats.
    /// @return Canonical source metadata or a structured diagnostic that explains the mismatch.
    [[nodiscard]] virtual Result<MigrationSourceInspection> validate(const MigrationSource& source) const = 0;

    /// Extracts a consistent source snapshot into the common entity envelope without owning project persistence.
    /// @param source Validated source location to inspect and extract.
    /// @param accept Called once for each normalized entity; returning an error stops extraction.
    /// @param report Receives bounded progress updates; a missing callback disables progress delivery.
    /// @return Snapshot identity and entity counts, or the first format, extraction, cancellation, or sink error.
    [[nodiscard]] virtual Result<MigrationManifest>
    extract(const MigrationSource& source, const MigrationEntityHandler& accept,
            const MigrationProgressHandler& report = {}) const = 0;

    /// Extracts a source whose format and filesystem identity were already validated by this provider.
    /// @param inspection Canonical source metadata returned by validate for this provider's format.
    /// @param accept Called once per normalized entity; returning an error stops extraction.
    /// @param report Receives bounded stage and entity-family updates during extraction.
    /// @return Snapshot identity and exact entity totals, or the first extraction or sink error. Providers may override
    /// this overload to reuse expensive validation metadata; the default preserves compatibility by validating again.
    [[nodiscard]] virtual Result<MigrationManifest>
    extract(const MigrationSourceInspection& inspection, const MigrationEntityHandler& accept,
            const MigrationProgressHandler& report = {}) const {
        return extract(MigrationSource{inspection.path}, accept, report);
    }
};

} // namespace recode::core::contracts
