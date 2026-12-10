// Module purpose: This module builds one immutable, prototype-independent graph from a canonical Low P-code function
// snapshot. It preserves instruction origins, digest-only source-byte coverage, exact CFG edge slots, sparse storage
// entries, call-effect barriers, memory-access provenance, and local path guards before the graph enters the virtual
// project-wide service. Capturing byte provenance here is required because this builder is the last layer that owns
// the provider's decoded instruction encodings; downstream semantic models retain digests and mapped ranges only.
export module recode.service.global_dfg.builder;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.flow;
import recode.core.function;
import recode.core.digest;
import recode.core.instruction;
import recode.core.pcode;
import recode.core.pcode_opcode;
import recode.core.storage_location;
import recode.core.contracts.global_dfg;
import recode.observability.telemetry;

namespace recode::services::global_dfg::detail {

using recode::core::Address;
using recode::core::DiagnosticCode;
using recode::core::Error;
using recode::core::FlowKind;
using recode::core::FunctionKey;
using recode::core::sha256_digest_hex;
using recode::core::Instruction;
using recode::core::PcodeOpcode;
using recode::core::PcodeOp;
using recode::core::Result;
using recode::core::StorageLocation;
using namespace recode::core::contracts;
namespace telemetry = recode::observability::telemetry;

/// Appends a length-prefixed source-body component so adjacent byte and metadata fields cannot alias.
/// @param destination Canonical source-body bytes being assembled.
/// @param value Exact text or binary component to append.
void append_source_body_component(std::string& destination, std::string_view value) {
    destination.append(std::to_string(value.size()));
    destination.push_back(':');
    destination.append(value);
}

/// Encodes an unsigned source-body coordinate with the builder's invariant decimal representation.
/// @param destination Canonical source-body bytes being assembled.
/// @param value Integer coordinate or count to append.
void append_source_body_integer(std::string& destination, std::uint64_t value) {
    const auto encoded = std::to_string(value);
    append_source_body_component(destination, encoded);
}

/// Names an instruction location relative to its function entry when possible, retaining an explicit absolute fallback.
/// @param destination Canonical source-body bytes being assembled.
/// @param entry Owning function entry used as the preferred coordinate origin.
/// @param instruction Address of one in-scope decoded instruction.
void append_source_body_coordinate(std::string& destination, const Address& entry, const Address& instruction) {
    if (entry.space == instruction.space && instruction.offset >= entry.offset) {
        append_source_body_component(destination, "function-relative");
        append_source_body_integer(destination, instruction.offset - entry.offset);
        return;
    }
    append_source_body_component(destination, "absolute-address");
    append_source_body_component(destination, instruction.space.name());
    append_source_body_integer(destination, instruction.offset);
}

/// Appends exact decoder facts for one instruction without retaining the raw encoding in the graph.
/// @param destination Canonical source-body bytes being assembled.
/// @param entry Owning function entry used to normalize the instruction location.
/// @param instruction Exact instruction snapshot selected by the graph builder.
void append_source_instruction_material(std::string& destination, const Address& entry,
                                        const Instruction& instruction) {
    append_source_body_coordinate(destination, entry, instruction.key.address);
    append_source_body_integer(destination, instruction.length);
    append_source_body_component(destination, instruction.architecture);
    append_source_body_integer(destination, instruction.instruction_mask.size());
    if (!instruction.instruction_mask.empty()) {
        const auto* mask = reinterpret_cast<const char*>(instruction.instruction_mask.data());
        append_source_body_component(destination, std::string_view{mask, instruction.instruction_mask.size()});
    }
    append_source_body_integer(destination, instruction.bytes.size());
    if (!instruction.bytes.empty()) {
        const auto bytes = instruction.bytes.view();
        const auto* raw = reinterpret_cast<const char*>(bytes.data());
        append_source_body_component(destination, std::string_view{raw, bytes.size()});
    }
}

/// Creates a compact digest label for exact source bytes without preserving the decoded byte vector.
/// @param domain Versioned source-body content domain separating manifests from exact range payloads.
/// @param canonical Length-framed metadata and source bytes whose digest is being retained.
/// @return Full SHA-256 identifier suitable for persistent provenance and content comparisons.
[[nodiscard]] std::string source_body_digest(std::string_view domain, std::string_view canonical) {
    return std::string{domain} + sha256_digest_hex(canonical);
}

/// Produces a stable text key for an address-space-qualified storage slice.
/// @param storage Storage slice whose exact space, offset, and width identify an analysis location.
/// @return Canonical key used only for deterministic local indexes and memoization.
[[nodiscard]] std::string storage_key(const StorageLocation& storage) {
    return storage.space.name() + ":" + std::to_string(storage.offset) + ":" + std::to_string(storage.size);
}

/// Produces a stable text key for an address without relying on process-local object identity.
/// @param address Address-space-qualified machine address to index.
/// @return Canonical key used by the builder's instruction and block indexes.
[[nodiscard]] std::string address_key(const Address& address) {
    return address.space.name() + ":" + std::to_string(address.offset);
}

/// Detects physical byte-range overlap without assuming a processor-specific partial-register write rule.
/// @param first First address-space-qualified machine-storage slice.
/// @param second Second address-space-qualified machine-storage slice queried by SSA construction.
/// @return True when the slices overlap; arithmetic overflow is conservatively treated as overlap.
[[nodiscard]] bool storage_slices_overlap(const StorageLocation& first, const StorageLocation& second) {
    if (first.space != second.space)
        return false;
    const auto first_end = first.offset + first.size;
    const auto second_end = second.offset + second.size;
    if (first_end < first.offset || second_end < second.offset)
        return true;
    return first.offset < second_end && second.offset < first_end;
}

/// Checks whether one byte slice wholly overwrites another slice in the same space.
/// @param output Storage slice written by the later Low P-code operation.
/// @param demanded Storage slice whose post-call value is being tracked.
/// @return True when every demanded byte is replaced and interval arithmetic is representable.
[[nodiscard]] bool storage_slice_contains(const StorageLocation& output, const StorageLocation& demanded) {
    if (output.space != demanded.space || output.offset > demanded.offset)
        return false;
    const auto output_end = output.offset + output.size;
    const auto demanded_end = demanded.offset + demanded.size;
    return output_end >= output.offset && demanded_end >= demanded.offset && output_end >= demanded_end;
}

/// Reports whether a Low P-code storage slice denotes an immediate bit-vector.
/// @param storage P-code storage to classify.
/// @return True only for the constant address space.
[[nodiscard]] bool is_constant(const StorageLocation& storage) {
    return storage.space.name() == "const";
}

/// Reports whether an undefined P-code input is a genuine machine-state entry candidate.
/// @param storage Undefined input storage to classify.
/// @return False for constants, unique temporaries, and native bookkeeping spaces.
[[nodiscard]] bool is_machine_storage(const StorageLocation& storage) {
    const auto& name = storage.space.name();
    return name != "const" && name != "unique" && name != "iop" && name != "fspec";
}

/// Represents one instruction plus its stable position in the sorted function input.
struct OrderedInstruction final {
    /// Borrowed canonical instruction retained by the input for the builder lifetime.
    const Instruction* instruction{};
    /// Zero-based deterministic position after in-scope instructions are sorted by address.
    std::size_t sorted_index{};
};

/// Represents an operation position in its containing block for data-flow construction.
struct OperationPosition final {
    /// Stable block identity that owns the operation.
    GlobalDfgId block{};
    /// Position in the block's ordered operation list.
    std::size_t block_ordinal{};
    /// Position in the graph-wide operation vector.
    std::size_t graph_ordinal{};
};

/// Builds a portable function graph from its raw Low P-code and decoded instruction flow.
class LocalGraphBuilder final {
public:
    /// Captures one immutable function snapshot and the exact callee facts that affect its normal call continuations.
    /// @param input Function body, decoded instructions, and optional architecture ABI profiles.
    /// @param known_no_return_entry_keys Closed entry keys whose installed function facts prove no normal return.
    /// @param added_no_return_entry_keys Entries newly proven no-return in this publication.
    /// @param removed_no_return_entry_keys Entries whose no-return proof is removed in this publication.
    /// @param stage_telemetry_enabled Whether this graph owns detailed stage telemetry rather than an aggregate batch span.
    explicit LocalGraphBuilder(const GlobalDfgFunctionInput& input,
                               const std::unordered_set<std::string>& known_no_return_entry_keys = {},
                               const std::unordered_set<std::string>& added_no_return_entry_keys = {},
                               const std::unordered_set<std::string>& removed_no_return_entry_keys = {},
                               bool stage_telemetry_enabled = true)
        : input_(input), known_no_return_entry_keys_(known_no_return_entry_keys),
          added_no_return_entry_keys_(added_no_return_entry_keys),
          removed_no_return_entry_keys_(removed_no_return_entry_keys),
          stage_telemetry_enabled_(stage_telemetry_enabled) {
        graph_.function = input.function.key;
        graph_.graph_version = input.body_revision;
        graph_.effect_profile = input.effect_profile;
        graph_.calling_convention_profile = input.calling_convention_profile;
        graph_.memory_big_endian = input.memory_big_endian;
        graph_.cfg_incomplete = !input.cfg_successors_complete;
    }

    /// Executes the ordered local graph pipeline and returns a complete immutable value graph.
    /// @return A portable graph when all mandatory source invariants hold.
    /// @errors Returns invalid_argument for malformed function or Low P-code records.
    [[nodiscard]] Result<GlobalDfgLocalGraph> run() {
        telemetry::Span span{"global_dfg.build_local_graph", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        span.attribute("recode.global_dfg.instruction_count", static_cast<std::int64_t>(input_.instructions.size()));
        span.attribute("recode.global_dfg.body_revision", static_cast<std::int64_t>(input_.body_revision));
        if (stage_telemetry_enabled_)
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Building an isolated Low P-code function graph",
                           std::array{telemetry::Field{"recode.global_dfg.instruction_count",
                                                       static_cast<std::int64_t>(input_.instructions.size())}});

        auto input_check = collect_instructions();
        if (!input_check) {
            span.fail(input_check.error(), "input_validation");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "input_validation",
                                      input_check.error());
            return std::unexpected(input_check.error());
        }
        build_source_body_manifest();
        span.attribute("recode.global_dfg.source_body.instruction_count",
                       static_cast<std::int64_t>(graph_.source_body_manifest.instruction_count));
        span.attribute("recode.global_dfg.source_body.exact_instruction_count",
                       static_cast<std::int64_t>(graph_.source_body_manifest.exact_instruction_count));
        span.attribute("recode.global_dfg.source_body.observed_byte_count",
                       static_cast<std::int64_t>(graph_.source_body_manifest.observed_byte_count));
        span.attribute("recode.global_dfg.source_body.bytes_complete",
                       graph_.source_body_manifest.exact_byte_coverage_complete);
        auto cfg_result = build_cfg();
        if (!cfg_result) {
            span.fail(cfg_result.error(), "cfg_build");
            telemetry::log_diagnostic(telemetry::Severity::warning, "global_dfg", "cfg_build", cfg_result.error());
            return std::unexpected(cfg_result.error());
        }
        build_dominance_indexes();
        auto operations_result = build_operations();
        if (!operations_result) {
            span.fail(operations_result.error(), "operation_snapshot");
            return std::unexpected(operations_result.error());
        }
        build_call_boundaries();
        add_demanded_call_effects();
        build_ssa_links();
        build_machine_effect_compositions();
        build_memory_index();
        build_local_guards();
        build_input_summaries();
        build_graph_indexes();

        span.attribute("recode.global_dfg.block_count", static_cast<std::int64_t>(graph_.blocks.size()));
        span.attribute("recode.global_dfg.cfg_edge_count", static_cast<std::int64_t>(graph_.cfg_edges.size()));
        span.attribute("recode.global_dfg.operation_count", static_cast<std::int64_t>(graph_.operations.size()));
        span.attribute("recode.global_dfg.value_count", static_cast<std::int64_t>(graph_.values.size()));
        span.attribute("recode.global_dfg.call_count", static_cast<std::int64_t>(graph_.call_boundaries.size()));
        span.attribute("recode.global_dfg.memory_access_count", static_cast<std::int64_t>(graph_.memory_accesses.size()));
        span.attribute("recode.global_dfg.cfg_incomplete", graph_.cfg_incomplete);
        span.result("ok");
        if (stage_telemetry_enabled_)
            telemetry::log(telemetry::Severity::info, "global_dfg", "Isolated Low P-code graph was built",
                           std::array{telemetry::Field{"recode.global_dfg.block_count",
                                                       static_cast<std::int64_t>(graph_.blocks.size())},
                                      telemetry::Field{"recode.global_dfg.operation_count",
                                                       static_cast<std::int64_t>(graph_.operations.size())},
                                      telemetry::Field{"recode.global_dfg.value_count",
                                                       static_cast<std::int64_t>(graph_.values.size())},
                                      telemetry::Field{"recode.global_dfg.source_body.exact_instruction_count",
                                                       static_cast<std::int64_t>(
                                                           graph_.source_body_manifest.exact_instruction_count)},
                                      telemetry::Field{"recode.global_dfg.source_body.bytes_complete",
                                                       graph_.source_body_manifest.exact_byte_coverage_complete},
                                      telemetry::Field{"recode.global_dfg.cfg_incomplete", graph_.cfg_incomplete}});
        return std::move(graph_);
    }

private:
    /// Validates function identity and selects only instructions owned by the requested function.
    /// @return Success when at least one canonical instruction belongs to this function.
    /// @errors Returns an input diagnostic for an empty identity, zero revision, duplicate addresses, or empty body.
    [[nodiscard]] Result<void> collect_instructions() {
        if (input_.body_revision == 0U || input_.function.key.entity.value().empty() ||
            input_.function.key.entry.space.name().empty())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                "Global DFG function identity and body revision must be non-empty",
                                                "Provide a stable function entity, code address space, and nonzero body revision."));
        if (input_.source_body_manifest &&
            !recode::core::contracts::global_dfg_source_body_manifest_is_valid(*input_.source_body_manifest))
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument, "Global DFG source-body manifest is malformed",
                "Restore source-body provenance only from a validated schema-v5-or-newer portable snapshot."));
        if (input_.calling_convention_profile) {
            if (const auto valid = recode::core::validate_abi_calling_convention_profile(
                    *input_.calling_convention_profile);
                !valid)
                return std::unexpected(valid.error());
        }
        std::set<std::uint64_t> requested_starts(input_.function.instruction_starts.begin(),
                                                 input_.function.instruction_starts.end());
        for (const auto& instruction : input_.instructions) {
            if (instruction.key.address.space != input_.function.key.entry.space)
                continue;
            if (!requested_starts.empty() && !requested_starts.contains(instruction.key.address.offset))
                continue;
            instructions_.push_back(&instruction);
        }
        std::ranges::sort(instructions_, {}, [](const Instruction* instruction) { return instruction->key.address; });
        for (std::size_t index = 0; index < instructions_.size(); ++index) {
            const auto key = address_key(instructions_[index]->key.address);
            if (!instruction_indices_.emplace(key, index).second)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                    "Global DFG input contains duplicate instruction addresses",
                                                    "Provide one canonical decoded instruction per address."));
            if (instructions_[index]->length == 0U)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                    "Global DFG instruction has a zero byte length",
                                                    "Preserve the decoded instruction length before graph construction."));
            for (const auto& operation : instructions_[index]->pcode.operations) {
                if (operation.output && operation.output->size == 0U)
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                        "Low P-code output has a zero-width storage slice",
                                                        "Correct the decoded varnode width before analysis."));
                if (std::ranges::any_of(operation.inputs, [](const StorageLocation& storage) {
                        return storage.size == 0U;
                    }))
                    return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                        "Low P-code input has a zero-width storage slice",
                                                        "Correct the decoded varnode width before analysis."));
            }
        }
        if (instructions_.empty())
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                "Global DFG function has no in-scope Low P-code instructions",
                                                "Supply decoded body instructions and their exact function membership."));
        if (const auto valid_manifest = validate_persisted_source_body_manifest(); !valid_manifest)
            return valid_manifest;
        return {};
    }

    /// Confirms persisted exact ranges still fit the restored function's instruction addresses and lengths.
    /// @return Success when all mapped byte ranges describe canonical in-scope instruction runs.
    /// @errors Returns invalid_argument when the manifest count or range boundaries conflict with the Low P-code body.
    [[nodiscard]] Result<void> validate_persisted_source_body_manifest() const {
        if (!input_.source_body_manifest)
            return {};
        const auto& manifest = *input_.source_body_manifest;
        if (manifest.instruction_count != instructions_.size())
            return std::unexpected(Error::make(
                DiagnosticCode::invalid_argument, "Global DFG source-body manifest has a stale instruction count",
                "Rebuild the portable snapshot from the same decoded function body."));

        std::size_t search_index{};
        for (const auto& range : manifest.exact_ranges) {
            if (range.start.space != input_.function.key.entry.space)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument, "Global DFG source-body range uses another code space",
                    "Restore source ranges only for the owning function's instruction address space."));
            while (search_index < instructions_.size() &&
                   instructions_[search_index]->key.address.offset < range.start.offset)
                ++search_index;
            if (search_index == instructions_.size() ||
                instructions_[search_index]->key.address.offset != range.start.offset)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument, "Global DFG source-body range does not start at an instruction",
                    "Rebuild the portable snapshot from the same decoded function body."));

            std::uint64_t range_bytes{};
            std::uint64_t expected_next_address = range.start.offset;
            const auto range_first_instruction = search_index;
            for (std::uint64_t index = 0U; index < range.instruction_count; ++index) {
                if (search_index >= instructions_.size())
                    return std::unexpected(Error::make(
                        DiagnosticCode::invalid_argument, "Global DFG source-body range exceeds its function body",
                        "Rebuild the portable snapshot from the same decoded function body."));
                const auto& instruction = *instructions_[search_index];
                if (instruction.key.address.offset != expected_next_address || instruction.length == 0U ||
                    instruction.length > std::numeric_limits<std::uint64_t>::max() - range_bytes ||
                    instruction.length > std::numeric_limits<std::uint64_t>::max() - expected_next_address)
                    return std::unexpected(Error::make(
                        DiagnosticCode::invalid_argument, "Global DFG source-body range disagrees with instruction layout",
                        "Rebuild the portable snapshot from the same decoded function body."));
                range_bytes += instruction.length;
                expected_next_address += instruction.length;
                ++search_index;
            }
            if (range_bytes != range.size_bytes || search_index == range_first_instruction)
                return std::unexpected(Error::make(
                    DiagnosticCode::invalid_argument, "Global DFG source-body range has an inconsistent byte width",
                    "Rebuild the portable snapshot from the same decoded function body."));
        }
        return {};
    }

    /// Summarizes exact machine instruction bytes before the graph discards the provider-owned input snapshots.
    /// @sideeffects Writes only compact digests, coverage counts, and contiguous source ranges to graph_.
    /// @invariant Missing or partial byte vectors never become complete source-body content claims.
    void build_source_body_manifest() {
        auto& manifest = graph_.source_body_manifest;
        const bool raw_instruction_bytes_available = std::ranges::any_of(
            instructions_, [](const Instruction* instruction) { return instruction->bytes.size() != 0U; });
        if (input_.source_body_manifest && !raw_instruction_bytes_available) {
            // Portable source snapshots omit raw decoder bytes by design; restoring the validated digest record
            // prevents a cache reload from silently replacing a known body identity with an all-missing one.
            manifest = *input_.source_body_manifest;
            if (stage_telemetry_enabled_)
                telemetry::log(telemetry::Severity::debug, "global_dfg",
                               "Restored digest-only source-body provenance from a portable function input",
                               std::array{telemetry::Field{"recode.global_dfg.source_body.instruction_count",
                                                           static_cast<std::int64_t>(manifest.instruction_count)},
                                          telemetry::Field{"recode.global_dfg.source_body.exact_instruction_count",
                                                           static_cast<std::int64_t>(manifest.exact_instruction_count)},
                                          telemetry::Field{"recode.global_dfg.source_body.exact_range_count",
                                                           static_cast<std::int64_t>(manifest.exact_ranges.size())},
                                          telemetry::Field{"recode.global_dfg.source_body.bytes_complete",
                                                           manifest.exact_byte_coverage_complete}});
            return;
        }
        manifest.instruction_count = instructions_.size();
        std::string manifest_material{"recode.global_dfg.source_body_manifest.v1"};
        append_source_body_component(manifest_material, graph_.function.entry.space.name());
        std::string range_material;
        std::optional<Address> range_start;
        std::optional<std::uint64_t> expected_next_address;
        std::uint64_t range_size_bytes{};
        std::uint64_t range_instruction_count{};
        bool every_instruction_is_exact = !instructions_.empty();

        const auto flush_range = [&] {
            if (range_start && range_instruction_count != 0U) {
                manifest.exact_ranges.push_back(GlobalDfgSourceBodyRange{
                    *range_start, range_size_bytes, range_instruction_count,
                    source_body_digest("gdf-source-body-range-sha256-v1-", range_material)});
            }
            range_start.reset();
            expected_next_address.reset();
            range_size_bytes = 0U;
            range_instruction_count = 0U;
            range_material.clear();
        };

        for (const auto* instruction : instructions_) {
            const bool exact_bytes = instruction->length != 0U && instruction->bytes.size() == instruction->length;
            const auto observed_size = static_cast<std::uint64_t>(instruction->bytes.size());
            if (observed_size <= std::numeric_limits<std::uint64_t>::max() - manifest.observed_byte_count)
                manifest.observed_byte_count += observed_size;
            else
                manifest.observed_byte_count = std::numeric_limits<std::uint64_t>::max();

            std::string instruction_material{"recode.global_dfg.source_instruction.v1"};
            append_source_instruction_material(instruction_material, graph_.function.entry, *instruction);
            // Keep only the per-instruction digest in the function-wide manifest; the raw bytes stay in this
            // short-lived instruction buffer instead of being copied into a body-sized canonical string.
            const auto instruction_content_id =
                source_body_digest("gdf-source-instruction-sha256-v1-", instruction_material);
            append_source_body_coordinate(manifest_material, graph_.function.entry, instruction->key.address);
            append_source_body_integer(manifest_material, instruction->length);
            append_source_body_component(manifest_material, exact_bytes ? "exact-bytes" : "incomplete-bytes");
            append_source_body_integer(manifest_material, observed_size);
            append_source_body_component(manifest_material, instruction_content_id);
            if (!exact_bytes) {
                every_instruction_is_exact = false;
                flush_range();
                continue;
            }

            ++manifest.exact_instruction_count;
            const auto& address = instruction->key.address;
            const bool contiguous = range_start && expected_next_address && range_start->space == address.space &&
                                    address.offset == *expected_next_address;
            if (!contiguous) {
                flush_range();
                range_start = address;
                range_material = "recode.global_dfg.source_body_range.v1";
                append_source_body_component(range_material, graph_.function.entry.space.name());
            }
            append_source_body_coordinate(range_material, graph_.function.entry, address);
            append_source_body_integer(range_material, instruction->length);
            append_source_body_component(range_material, instruction_content_id);
            if (instruction->length <= std::numeric_limits<std::uint64_t>::max() - range_size_bytes)
                range_size_bytes += instruction->length;
            else
                range_size_bytes = std::numeric_limits<std::uint64_t>::max();
            ++range_instruction_count;
            if (instruction->length <= std::numeric_limits<std::uint64_t>::max() - address.offset)
                expected_next_address = address.offset + instruction->length;
            else
                expected_next_address.reset();
        }
        flush_range();
        manifest.exact_byte_coverage_complete = every_instruction_is_exact;
        manifest.manifest_id = source_body_digest("gdf-source-body-manifest-sha256-v1-", manifest_material);
        if (manifest.exact_byte_coverage_complete)
            manifest.complete_content_id = source_body_digest("gdf-source-body-sha256-v1-", manifest.manifest_id);

        if (stage_telemetry_enabled_)
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Captured source instruction byte coverage for the local graph",
                           std::array{telemetry::Field{"recode.global_dfg.source_body.instruction_count",
                                                       static_cast<std::int64_t>(manifest.instruction_count)},
                                      telemetry::Field{"recode.global_dfg.source_body.exact_instruction_count",
                                                       static_cast<std::int64_t>(manifest.exact_instruction_count)},
                                      telemetry::Field{"recode.global_dfg.source_body.exact_range_count",
                                                       static_cast<std::int64_t>(manifest.exact_ranges.size())},
                                      telemetry::Field{"recode.global_dfg.source_body.bytes_complete",
                                                       manifest.exact_byte_coverage_complete}});
    }

    /// Returns the decoded flow kind, inferring only unambiguous terminal Low P-code opcodes.
    /// @param instruction Canonical instruction whose last P-code operation may imply local flow behavior.
    /// @return Explicit provider flow when present, otherwise a conservative opcode-derived category.
    [[nodiscard]] FlowKind effective_flow(const Instruction& instruction) const {
        if (instruction.flow.kind != FlowKind::none)
            return instruction.flow.kind;
        if (instruction.pcode.operations.empty())
            return FlowKind::none;
        switch (instruction.pcode.operations.back().opcode) {
            case PcodeOpcode::branch:
                return FlowKind::branch;
            case PcodeOpcode::cbranch:
                return FlowKind::conditional_branch;
            case PcodeOpcode::branch_ind:
                return FlowKind::indirect_branch;
            case PcodeOpcode::return_op:
                return FlowKind::return_op;
            case PcodeOpcode::call:
                return FlowKind::call;
            case PcodeOpcode::call_ind:
                return FlowKind::indirect_call;
            default:
                return FlowKind::none;
        }
    }

    /// Resolves a direct branch target only when it names an instruction in the supplied function body.
    /// @param instruction Instruction carrying the branch and any provider-resolved flow target.
    /// @return Address of a known local target, or no value when target resolution is incomplete.
    [[nodiscard]] std::optional<Address> local_branch_target(const Instruction& instruction) const {
        if (instruction.flow.target)
            return instruction.flow.target;
        if (instruction.pcode.operations.empty())
            return std::nullopt;
        const auto& operation = instruction.pcode.operations.back();
        if (operation.inputs.empty() || !is_constant(operation.inputs.front()))
            return std::nullopt;
        const Address candidate{instruction.key.address.space, operation.inputs.front().offset};
        if (instruction_indices_.contains(address_key(candidate)))
            return candidate;
        return std::nullopt;
    }

    /// Appends one unique edge occurrence and updates both endpoint adjacency indexes.
    /// @param source Source block; zero is reserved for the virtual function-entry edge.
    /// @param destination Known destination block, or empty when target recovery is incomplete.
    /// @param predicate Machine branch polarity or explicit unknown state.
    /// @param expression Bounded edge condition retained for local guard construction.
    /// @param unresolved_exit True when a missing destination means local successor recovery is incomplete.
    /// @param transfer_kind Distinguishes normal continuation from a modeled exception/unwind route.
    /// @return Stable graph-local CFG edge identity.
    GlobalDfgId append_cfg_edge(GlobalDfgId source, std::optional<GlobalDfgId> destination,
                                GlobalDfgEdgePredicate predicate, std::string expression,
                                bool unresolved_exit = true,
                                GlobalDfgControlTransferKind transfer_kind =
                                    GlobalDfgControlTransferKind::normal) {
        GlobalDfgCfgEdge edge;
        edge.id = next_edge_id_++;
        edge.source = source;
        edge.destination = destination;
        edge.predicate = predicate;
        edge.transfer_kind = transfer_kind;
        edge.guard_expression = std::move(expression);
        if (destination) {
            auto& target = graph_.blocks[static_cast<std::size_t>(*destination - 1U)];
            edge.incoming_ordinal = static_cast<std::uint32_t>(target.predecessors.size());
            target.predecessors.push_back(edge.id);
        } else if (unresolved_exit) {
            graph_.cfg_incomplete = true;
        }
        if (source != 0U) {
            auto& source_block = graph_.blocks[static_cast<std::size_t>(source - 1U)];
            // The outgoing ordinal is part of the edge identity contract: parallel branches from one block must
            // remain distinguishable after serialization and PHI/report consumers must be able to round-trip them.
            edge.outgoing_ordinal = static_cast<std::uint32_t>(source_block.successors.size());
            source_block.successors.push_back(edge.id);
        }
        graph_.cfg_edges.push_back(std::move(edge));
        return next_edge_id_ - 1U;
    }

    /// Builds address-ordered basic blocks and preserves every decoded edge occurrence.
    /// @return Success after the graph has explicit blocks, edge ordinals, and unresolved exits.
    /// @errors Returns a resource diagnostic if graph identity limits are exceeded.
    [[nodiscard]] Result<void> build_cfg() {
        telemetry::Span span{"global_dfg.build_cfg", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        std::size_t non_returning_call_count{};
        std::size_t unsupported_terminal_transfer_count{};
        std::set<std::size_t> leaders{0U};
        for (std::size_t index = 0; index < instructions_.size(); ++index) {
            const auto& instruction = *instructions_[index];
            for (std::size_t ordinal = 0; ordinal < instruction.pcode.operations.size(); ++ordinal) {
                const auto opcode = instruction.pcode.operations[ordinal].opcode;
                if (opcode == PcodeOpcode::branch || opcode == PcodeOpcode::cbranch ||
                    opcode == PcodeOpcode::branch_ind) {
                    const bool is_terminal = ordinal + 1U == instruction.pcode.operations.size();
                    const bool has_decoded_machine_target = is_terminal && instruction.flow.target.has_value();
                    const bool has_complete_indirect_successors =
                        is_terminal && opcode == PcodeOpcode::branch_ind && input_.cfg_successors_complete &&
                        std::ranges::any_of(input_.explicit_successors, [&](const GlobalDfgControlSuccessor& edge) {
                            return edge.source_instruction == instruction.key.address;
                        });
                    if (has_decoded_machine_target || has_complete_indirect_successors)
                        continue;
                    // Relative P-code destinations name operation positions, while this graph currently owns
                    // instruction-granularity blocks. Missing decoded machine destinations are also ambiguous at
                    // the final ordinal, so refuse completeness until those targets can be represented directly.
                    graph_.cfg_incomplete = true;
                    graph_.has_unmodeled_control_flow = true;
                }
            }
            const auto flow = effective_flow(instruction);
            if (flow == FlowKind::branch || flow == FlowKind::conditional_branch || flow == FlowKind::indirect_branch) {
                if (const auto target = local_branch_target(instruction)) {
                    if (const auto found = instruction_indices_.find(address_key(*target));
                        found != instruction_indices_.end())
                        leaders.insert(found->second);
                }
            }
            if (index + 1U == instructions_.size())
                continue;
            const auto next = instruction.key.address.add(static_cast<std::uint64_t>(instruction.length));
            const bool contiguous = next && *next == instructions_[index + 1U]->key.address;
            const bool ends_block = flow != FlowKind::none || instruction.flow.terminal || !contiguous;
            if (ends_block)
                leaders.insert(index + 1U);
        }
        for (const auto& successor : input_.explicit_successors) {
            const auto source = instruction_indices_.find(address_key(successor.source_instruction));
            if (source == instruction_indices_.end())
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                    "Explicit CFG successor source is outside its function body"));
            // Explicit edge facts split the source and every known local destination so block ownership remains exact.
            if (source->second + 1U < instructions_.size())
                leaders.insert(source->second + 1U);
            if (successor.target_instruction) {
                const auto destination = instruction_indices_.find(address_key(*successor.target_instruction));
                if (destination != instruction_indices_.end())
                    leaders.insert(destination->second);
            }
        }
        const std::vector<std::size_t> leader_indices(leaders.begin(), leaders.end());
        instruction_blocks_.resize(instructions_.size());
        for (std::size_t block_index = 0; block_index < leader_indices.size(); ++block_index) {
            const auto first = leader_indices[block_index];
            const auto end = block_index + 1U < leader_indices.size() ? leader_indices[block_index + 1U]
                                                                      : instructions_.size();
            GlobalDfgBlock block;
            block.id = static_cast<GlobalDfgId>(block_index + 1U);
            for (std::size_t instruction_index = first; instruction_index < end; ++instruction_index) {
                instruction_blocks_[instruction_index] = block.id;
                block.instructions.push_back(instructions_[instruction_index]->key.address);
            }
            graph_.blocks.push_back(std::move(block));
        }

        // A virtual entry edge lets an entry block that is also a loop header retain its first-invocation state.
        append_cfg_edge(0U, graph_.blocks.front().id, GlobalDfgEdgePredicate::unconditional, "true");
        for (std::size_t block_index = 0; block_index < graph_.blocks.size(); ++block_index) {
            const auto last_instruction_index =
                block_index + 1U < leader_indices.size() ? leader_indices[block_index + 1U] - 1U : instructions_.size() - 1U;
            const auto& instruction = *instructions_[last_instruction_index];
            const auto flow = effective_flow(instruction);
            const auto non_returning_target = known_no_returning_target(instruction);
            // A conditional call still has a not-taken route even when the callee cannot return.
            const bool no_return_applies = non_returning_target.has_value() && flow != FlowKind::conditional_call;
            const auto branch_target = local_branch_target(instruction);
            const auto target_index = branch_target ? instruction_indices_.find(address_key(*branch_target))
                                                    : instruction_indices_.end();
            // The address index stores an instruction ordinal; map that ordinal directly to its owning block.
            // Searching the block-ID vector for the instruction ordinal confuses the two ID spaces and can send
            // branches to an unrelated block with the same numeric value.
            const std::optional<GlobalDfgId> target_block =
                target_index == instruction_indices_.end()
                    ? std::nullopt
                    : std::optional<GlobalDfgId>{instruction_blocks_[target_index->second]};
            // Resolve the branch boolean back to its local comparison when available so guard consumers retain the
            // machine operand and tag constant that caused the edge instead of seeing only a temporary flag byte.
            const std::string branch_condition{"unknown(branch_condition_pending_ssa)"};
            const auto next_block = block_index + 1U < graph_.blocks.size()
                                        ? std::optional<GlobalDfgId>{graph_.blocks[block_index + 1U].id}
                                        : std::nullopt;
            const bool can_fallthrough = instruction.flow.has_fallthrough;
            const bool has_explicit_successors = std::ranges::any_of(
                input_.explicit_successors, [&](const GlobalDfgControlSuccessor& successor) {
                    return successor.source_instruction == instruction.key.address;
                });
            if (has_explicit_successors) {
                const bool is_call = flow == FlowKind::call || flow == FlowKind::conditional_call ||
                                     flow == FlowKind::indirect_call;
                bool has_explicit_normal_continuation = false;
                for (const auto& successor : input_.explicit_successors) {
                    if (successor.source_instruction != instruction.key.address)
                        continue;
                    // A closed direct target's no-return fact removes only its normal return route; provider-supplied
                    // exception handlers remain possible and keep their own edge identities.
                    if (is_call && no_return_applies &&
                        successor.transfer_kind == GlobalDfgControlTransferKind::normal)
                        continue;
                    has_explicit_normal_continuation = has_explicit_normal_continuation ||
                        successor.transfer_kind == GlobalDfgControlTransferKind::normal;
                    std::optional<GlobalDfgId> destination_block;
                    std::optional<Address> external_target;
                    bool unresolved_exit = !successor.target_instruction.has_value();
                    if (successor.target_instruction) {
                        const auto target = instruction_indices_.find(address_key(*successor.target_instruction));
                        if (target == instruction_indices_.end())
                            external_target = successor.target_instruction;
                        else
                            destination_block = instruction_blocks_[target->second];
                    }
                    const auto edge_id = append_cfg_edge(graph_.blocks[block_index].id, destination_block,
                                                         successor.predicate, successor.guard_expression,
                                                         unresolved_exit, successor.transfer_kind);
                    auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                    edge.external_target = std::move(external_target);
                    edge.case_value = successor.case_value;
                    graph_.has_unmodeled_control_flow = graph_.has_unmodeled_control_flow || unresolved_exit ||
                                                         successor.predicate == GlobalDfgEdgePredicate::unknown ||
                                                         successor.guard_expression.starts_with("unknown");
                }
                if (is_call && no_return_applies) {
                    const auto edge_id = append_cfg_edge(graph_.blocks[block_index].id, std::nullopt,
                                                         GlobalDfgEdgePredicate::unconditional,
                                                         "known_no_return_call", false,
                                                         GlobalDfgControlTransferKind::non_returning);
                    graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)].external_target = non_returning_target;
                    ++non_returning_call_count;
                }
                // Exception handlers supplement the ordinary return route from a call. If the input only supplied
                // exceptional successors, keep the decoded normal continuation as a separate edge; an explicitly
                // listed normal successor remains authoritative and prevents a duplicate edge.
                if (is_call && !no_return_applies && can_fallthrough && !has_explicit_normal_continuation &&
                    next_block)
                    append_cfg_edge(graph_.blocks[block_index].id, next_block,
                                    GlobalDfgEdgePredicate::unconditional, "call_normal_return");
                continue;
            }
            if (no_return_applies &&
                (flow == FlowKind::call || flow == FlowKind::conditional_call || flow == FlowKind::indirect_call)) {
                const auto edge_id = append_cfg_edge(graph_.blocks[block_index].id, std::nullopt,
                                                     GlobalDfgEdgePredicate::unconditional,
                                                     "known_no_return_call", false,
                                                     GlobalDfgControlTransferKind::non_returning);
                graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)].external_target = non_returning_target;
                ++non_returning_call_count;
                continue;
            }
            if (flow == FlowKind::branch) {
                if (target_block)
                    append_cfg_edge(graph_.blocks[block_index].id, target_block,
                                    GlobalDfgEdgePredicate::unconditional, "true");
                else if (branch_target) {
                    const auto edge_id = append_cfg_edge(graph_.blocks[block_index].id, std::nullopt,
                                                         GlobalDfgEdgePredicate::unconditional, "true", false);
                    graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)].external_target = branch_target;
                }
                else if (!instruction.pcode.operations.empty() &&
                         instruction.pcode.operations.back().opcode == PcodeOpcode::branch) {
                    append_cfg_edge(graph_.blocks[block_index].id, std::nullopt,
                                    GlobalDfgEdgePredicate::unknown, "unknown_branch");
                }
            } else if (flow == FlowKind::conditional_branch) {
                append_cfg_edge(graph_.blocks[block_index].id, target_block,
                                target_block ? GlobalDfgEdgePredicate::branch_taken
                                             : GlobalDfgEdgePredicate::unknown,
                                target_block ? branch_condition : "unknown_branch_target");
                if (can_fallthrough && next_block)
                    append_cfg_edge(graph_.blocks[block_index].id, next_block,
                                    GlobalDfgEdgePredicate::branch_not_taken, "!(" + branch_condition + ")");
            } else if (flow == FlowKind::indirect_branch) {
                append_cfg_edge(graph_.blocks[block_index].id, std::nullopt,
                                GlobalDfgEdgePredicate::unknown, "unknown_indirect_target");
                graph_.has_unmodeled_control_flow = true;
            } else if (flow == FlowKind::none && instruction.flow.terminal) {
                // A provider-known terminal instruction without a supported transfer kind may leave through an
                // unwind, trap, or architecture-specific route. Keep that exit open so following decoded bytes
                // cannot be mislabeled unreachable or inherit a fabricated normal-flow guard.
                append_cfg_edge(graph_.blocks[block_index].id, std::nullopt,
                                GlobalDfgEdgePredicate::unknown, "unknown_terminal_transfer");
                graph_.has_unmodeled_control_flow = true;
                ++unsupported_terminal_transfer_count;
            } else if (flow != FlowKind::return_op && !instruction.flow.terminal && can_fallthrough && next_block) {
                // Calls end a local block but resume at the following block; an ordinary gap is an unknown route.
                const auto next = instruction.key.address.add(static_cast<std::uint64_t>(instruction.length));
                const bool contiguous = next && *next == instructions_[last_instruction_index + 1U]->key.address;
                if (contiguous || flow == FlowKind::call || flow == FlowKind::conditional_call ||
                    flow == FlowKind::indirect_call)
                    append_cfg_edge(graph_.blocks[block_index].id, next_block,
                                    GlobalDfgEdgePredicate::unconditional, "true");
                else {
                    append_cfg_edge(graph_.blocks[block_index].id, std::nullopt,
                                    GlobalDfgEdgePredicate::unknown, "unknown_fallthrough");
                    graph_.cfg_incomplete = true;
                }
            }
        }
        mark_cfg_cycle_edges();
        span.attribute("recode.global_dfg.block_count", static_cast<std::int64_t>(graph_.blocks.size()));
        span.attribute("recode.global_dfg.edge_count", static_cast<std::int64_t>(graph_.cfg_edges.size()));
        span.attribute("recode.global_dfg.back_edge_count", static_cast<std::int64_t>(std::ranges::count_if(
                           graph_.cfg_edges, &GlobalDfgCfgEdge::is_back_edge)));
        span.attribute("recode.global_dfg.exceptional_control_edge_count",
                       static_cast<std::int64_t>(std::ranges::count_if(
                           graph_.cfg_edges, [](const GlobalDfgCfgEdge& edge) {
                               return edge.transfer_kind == GlobalDfgControlTransferKind::exceptional;
                           })));
        span.attribute("recode.global_dfg.non_returning_call_count",
                       static_cast<std::int64_t>(non_returning_call_count));
        span.attribute("recode.global_dfg.unsupported_terminal_transfer_count",
                       static_cast<std::int64_t>(unsupported_terminal_transfer_count));
        span.attribute("recode.global_dfg.cfg_incomplete", graph_.cfg_incomplete);
        span.result(graph_.cfg_incomplete ? "partial" : "ok");
        if (stage_telemetry_enabled_ && unsupported_terminal_transfer_count != 0U) {
            telemetry::log(telemetry::Severity::debug, "global_dfg",
                           "Unsupported terminal control transfers remain open CFG frontiers",
                           std::array{telemetry::Field{"recode.global_dfg.unsupported_terminal_transfer_count",
                                                       static_cast<std::int64_t>(unsupported_terminal_transfer_count)}});
        }
        return {};
    }

    /// Finds an exact constant CALL or CALLIND operand whose installed entry aliases all prove no normal return.
    /// @param instruction Decoded machine instruction owning one or more Low P-code operations.
    /// @return Matching callee entry address, or empty for computed, unresolved, or returning calls.
    [[nodiscard]] std::optional<Address> known_no_returning_target(const Instruction& instruction) const {
        for (const auto& operation : instruction.pcode.operations) {
            // CALLIND can still carry a statically exact target (for example, a constant thunk address). Only
            // constant operands are accepted here; register-computed CALLIND targets remain conservative until a
            // closed target-set proof is available to the CFG builder.
            if ((operation.opcode != PcodeOpcode::call && operation.opcode != PcodeOpcode::call_ind) ||
                operation.inputs.empty() ||
                !is_constant(operation.inputs.front()))
                continue;
            const Address target{input_.function.key.entry.space, operation.inputs.front().offset};
            const auto target_key = address_key(target);
            if (removed_no_return_entry_keys_.contains(target_key))
                return std::nullopt;
            if (added_no_return_entry_keys_.contains(target_key) ||
                known_no_return_entry_keys_.contains(target_key))
                return target;
        }
        return std::nullopt;
    }

    /// Marks DFS cycle-closing edges independently of block IDs or code-address order.
    /// @return No value; annotates one or more edges for every local CFG cycle and records each target loop header.
    /// @post Removing marked edges leaves an acyclic graph, which lets guard propagation process arbitrary layouts.
    void mark_cfg_cycle_edges() {
        std::vector<std::uint8_t> color(graph_.blocks.size(), 0U);
        for (std::size_t start = 0U; start < graph_.blocks.size(); ++start) {
            if (color[start] != 0U)
                continue;
            color[start] = 1U;
            std::vector<std::pair<std::size_t, std::size_t>> pending{{start, 0U}};
            while (!pending.empty()) {
                auto& [source, next_edge] = pending.back();
                const auto& successors = graph_.blocks[source].successors;
                if (next_edge >= successors.size()) {
                    color[source] = 2U;
                    pending.pop_back();
                    continue;
                }

                const auto edge_id = successors[next_edge++];
                if (edge_id == 0U || edge_id > graph_.cfg_edges.size())
                    continue;
                auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (!edge.destination || *edge.destination == 0U || *edge.destination > graph_.blocks.size())
                    continue;
                const auto destination = static_cast<std::size_t>(*edge.destination - 1U);
                if (color[destination] == 0U) {
                    // The explicit stack keeps malformed or deeply nested machine CFGs off the native call stack.
                    color[destination] = 1U;
                    pending.emplace_back(destination, 0U);
                } else if (color[destination] == 1U) {
                    // A gray destination is an ancestor on this DFS path, so the edge closes a real CFG cycle.
                    edge.is_back_edge = true;
                    graph_.blocks[destination].is_loop_header = true;
                }
            }
        }
    }

    /// Computes immediate dominators with Lengauer-Tarjan so long straight-line functions stay linear in storage.
    /// @param successors Directed adjacency indexed by dense local block position plus one synthetic node.
    /// @param root Dense index of the synthetic entry or exit node used for the selected traversal direction.
    /// @return Immediate dominator dense index for reached nodes; the root dominates itself and unreachable nodes are empty.
    [[nodiscard]] static std::vector<std::optional<std::size_t>> compute_immediate_dominators(
        const std::vector<std::vector<std::size_t>>& successors, std::size_t root) {
        const auto node_count = successors.size();
        std::vector<std::vector<std::size_t>> predecessors(node_count);
        for (std::size_t source = 0; source < node_count; ++source) {
            for (const auto destination : successors[source]) {
                if (destination < node_count)
                    predecessors[destination].push_back(source);
            }
        }

        // Iterative DFS avoids using the native call stack for functions with very deep block chains.
        std::vector<std::size_t> dfs_number(node_count, 0U);
        std::vector<std::size_t> vertex(1U, 0U);
        std::vector<std::size_t> parent(1U, 0U);
        std::vector<std::pair<std::size_t, std::size_t>> dfs_stack{{root, 0U}};
        dfs_number[root] = 1U;
        vertex.push_back(root);
        parent.push_back(0U);
        while (!dfs_stack.empty()) {
            auto& [source, next_successor] = dfs_stack.back();
            if (next_successor == successors[source].size()) {
                dfs_stack.pop_back();
                continue;
            }
            const auto destination = successors[source][next_successor++];
            if (destination >= node_count || dfs_number[destination] != 0U)
                continue;
            dfs_number[destination] = vertex.size();
            vertex.push_back(destination);
            parent.push_back(dfs_number[source]);
            dfs_stack.emplace_back(destination, 0U);
        }

        const auto reached_count = vertex.size() - 1U;
        std::vector<std::size_t> semi(reached_count + 1U);
        std::vector<std::size_t> label(reached_count + 1U);
        std::vector<std::size_t> ancestor(reached_count + 1U, 0U);
        std::vector<std::size_t> immediate(reached_count + 1U, 0U);
        std::vector<std::vector<std::size_t>> buckets(reached_count + 1U);
        for (std::size_t index = 1U; index <= reached_count; ++index) {
            semi[index] = index;
            label[index] = index;
        }

        /// Compresses one link-eval path and returns its minimum-semi representative.
        /// @param node DFS number whose ancestor path is examined.
        /// @return DFS number with the minimum semidominator on the compressed path.
        const auto evaluate = [&](std::size_t node) {
            std::vector<std::size_t> path;
            auto current = node;
            while (ancestor[current] != 0U && ancestor[ancestor[current]] != 0U) {
                path.push_back(current);
                current = ancestor[current];
            }
            for (auto iterator = path.rbegin(); iterator != path.rend(); ++iterator) {
                const auto path_node = *iterator;
                const auto path_ancestor = ancestor[path_node];
                if (semi[label[path_ancestor]] < semi[label[path_node]])
                    label[path_node] = label[path_ancestor];
                ancestor[path_node] = ancestor[path_ancestor];
            }
            return label[node];
        };

        for (std::size_t current = reached_count; current > 1U; --current) {
            const auto graph_node = vertex[current];
            for (const auto predecessor : predecessors[graph_node]) {
                const auto predecessor_dfs = dfs_number[predecessor];
                if (predecessor_dfs == 0U)
                    continue;
                const auto candidate = evaluate(predecessor_dfs);
                semi[current] = std::min(semi[current], semi[candidate]);
            }
            buckets[semi[current]].push_back(current);
            ancestor[current] = parent[current];
            for (const auto pending : buckets[parent[current]]) {
                const auto candidate = evaluate(pending);
                immediate[pending] = semi[candidate] < semi[pending] ? candidate : parent[current];
            }
            buckets[parent[current]].clear();
        }
        for (std::size_t current = 2U; current <= reached_count; ++current) {
            if (immediate[current] != semi[current])
                immediate[current] = immediate[immediate[current]];
        }

        std::vector<std::optional<std::size_t>> result(node_count);
        result[root] = root;
        for (std::size_t current = 2U; current <= reached_count; ++current)
            result[vertex[current]] = vertex[immediate[current]];
        return result;
    }

    /// Builds forward dominance, terminating-path post-dominance, and edge-specific control-dependence indexes.
    /// @return No value; stores sparse tree/frontier relations and marks any CFG or divergence limitation.
    void build_dominance_indexes() {
        telemetry::Span span{"global_dfg.index_dominance", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        graph_.dominance_complete = true;
        graph_.post_dominance_complete = true;
        const auto block_count = graph_.blocks.size();
        if (block_count == 0U) {
            graph_.dominance_complete = !graph_.cfg_incomplete;
            graph_.post_dominance_complete = graph_.dominance_complete;
            span.result(graph_.dominance_complete ? "ok" : "partial");
            return;
        }
        const auto virtual_node = block_count;
        std::vector<std::vector<std::size_t>> forward(block_count + 1U);
        std::vector<std::vector<std::size_t>> reverse(block_count + 1U);
        std::set<std::size_t> entries;
        for (const auto& edge : graph_.cfg_edges) {
            if (edge.source == 0U && edge.destination && *edge.destination > 0U &&
                *edge.destination <= block_count) {
                entries.insert(static_cast<std::size_t>(*edge.destination - 1U));
                forward[virtual_node].push_back(static_cast<std::size_t>(*edge.destination - 1U));
            } else if (edge.source > 0U && edge.source <= block_count && edge.destination &&
                       *edge.destination > 0U && *edge.destination <= block_count) {
                forward[static_cast<std::size_t>(edge.source - 1U)].push_back(
                    static_cast<std::size_t>(*edge.destination - 1U));
            }
        }
        const bool explicit_entry_edges_found = !entries.empty();
        if (entries.empty()) {
            // A malformed or synthetic graph without its explicit entry edge still gets deterministic rooted indexes.
            entries.insert(0U);
            forward[virtual_node].push_back(0U);
            graph_.dominance_complete = false;
        }
        for (auto& successors : forward) {
            std::ranges::sort(successors);
            successors.erase(std::unique(successors.begin(), successors.end()), successors.end());
        }
        const auto immediate_dominators = compute_immediate_dominators(forward, virtual_node);
        std::size_t reachable_blocks = 0U;
        for (std::size_t block = 0; block < block_count; ++block) {
            if (!immediate_dominators[block])
                continue;
            ++reachable_blocks;
            const auto parent = *immediate_dominators[block];
            if (parent != virtual_node)
                graph_.immediate_dominators.emplace(graph_.blocks[block].id,
                                                     graph_.blocks[parent].id);
        }
        graph_.dominance_complete = explicit_entry_edges_found && reachable_blocks == block_count &&
                                    !graph_.cfg_incomplete;

        // The frontier walk follows the immediate-dominator tree and stores only actual frontier members.
        for (std::size_t block = 0; block < block_count; ++block) {
            if (!immediate_dominators[block])
                continue;
            std::set<std::size_t> distinct_predecessors;
            for (const auto edge_id : graph_.blocks[block].predecessors) {
                const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (edge.source > 0U && edge.source <= block_count)
                    distinct_predecessors.insert(static_cast<std::size_t>(edge.source - 1U));
            }
            if (distinct_predecessors.size() < 2U)
                continue;
            const auto stop = *immediate_dominators[block];
            for (auto runner : distinct_predecessors) {
                while (runner != stop && runner != virtual_node) {
                    graph_.dominance_frontiers[graph_.blocks[runner].id].push_back(graph_.blocks[block].id);
                    if (!immediate_dominators[runner] || *immediate_dominators[runner] == runner)
                        break;
                    runner = *immediate_dominators[runner];
                }
            }
        }
        for (auto& [block, frontier] : graph_.dominance_frontiers) {
            static_cast<void>(block);
            std::ranges::sort(frontier);
            frontier.erase(std::unique(frontier.begin(), frontier.end()), frontier.end());
        }

        // Reverse reachability from terminal or explicit external-transfer edges defines the exit model.
        std::vector<bool> has_successor(block_count, false);
        std::vector<bool> reaches_exit(block_count, false);
        std::vector<std::size_t> exit_worklist;
        for (const auto& edge : graph_.cfg_edges) {
            if (edge.source == 0U || edge.source > block_count)
                continue;
            const auto source = static_cast<std::size_t>(edge.source - 1U);
            has_successor[source] = true;
            if (edge.destination && *edge.destination > 0U && *edge.destination <= block_count) {
                const auto destination = static_cast<std::size_t>(*edge.destination - 1U);
                reverse[destination].push_back(source);
            } else {
                reaches_exit[source] = true;
                exit_worklist.push_back(source);
                if (!edge.external_target && graph_.cfg_incomplete)
                    graph_.post_dominance_complete = false;
            }
        }
        for (std::size_t block = 0; block < block_count; ++block) {
            if (!has_successor[block]) {
                reaches_exit[block] = true;
                exit_worklist.push_back(block);
            }
        }
        while (!exit_worklist.empty()) {
            const auto block = exit_worklist.back();
            exit_worklist.pop_back();
            for (const auto predecessor : reverse[block]) {
                if (reaches_exit[predecessor])
                    continue;
                reaches_exit[predecessor] = true;
                exit_worklist.push_back(predecessor);
            }
        }
        for (std::size_t block = 0; block < block_count; ++block) {
            if (!immediate_dominators[block])
                continue;
            if (!reaches_exit[block])
                graph_.post_dominance_complete = false;
            if (graph_.blocks[block].is_loop_header)
                graph_.post_dominance_complete = false;
        }
        graph_.post_dominance_complete = graph_.post_dominance_complete && graph_.dominance_complete;

        // In the reversed graph, each original exit points to one synthetic root; divergent successors become
        // explicit virtual exits so their absence cannot make a real block look like a guaranteed post-dominator.
        std::vector<std::vector<std::size_t>> reverse_exits(block_count + 1U);
        for (std::size_t block = 0; block < block_count; ++block) {
            if (!immediate_dominators[block])
                continue;
            if (!has_successor[block])
                reverse_exits[virtual_node].push_back(block);
            bool has_virtual_exit_route = !has_successor[block];
            for (const auto edge_id : graph_.blocks[block].successors) {
                const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (!edge.destination) {
                    reverse_exits[virtual_node].push_back(block);
                    has_virtual_exit_route = true;
                } else if (*edge.destination == 0U || *edge.destination > block_count ||
                           !reaches_exit[static_cast<std::size_t>(*edge.destination - 1U)]) {
                    reverse_exits[virtual_node].push_back(block);
                    has_virtual_exit_route = true;
                    graph_.post_dominance_complete = false;
                } else {
                    reverse_exits[static_cast<std::size_t>(*edge.destination - 1U)].push_back(block);
                }
            }
            if (!has_virtual_exit_route && !reaches_exit[block])
                reverse_exits[virtual_node].push_back(block);
        }
        for (auto& predecessors : reverse_exits) {
            std::ranges::sort(predecessors);
            predecessors.erase(std::unique(predecessors.begin(), predecessors.end()), predecessors.end());
        }
        const auto immediate_post_dominators = compute_immediate_dominators(reverse_exits, virtual_node);
        for (std::size_t block = 0; block < block_count; ++block) {
            if (immediate_post_dominators[block] && *immediate_post_dominators[block] != virtual_node)
                graph_.immediate_post_dominators.emplace(
                    graph_.blocks[block].id,
                    graph_.blocks[*immediate_post_dominators[block]].id);
        }

        // Walk each exact outgoing edge to its post-dominator join, retaining edge identity for parallel predicates.
        for (std::size_t block = 0; block < block_count; ++block) {
            const auto& source = graph_.blocks[block];
            if (!immediate_dominators[block] || source.successors.size() < 2U)
                continue;
            const auto immediate_join = immediate_post_dominators[block].value_or(virtual_node);
            for (const auto edge_id : source.successors) {
                const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (!edge.destination || *edge.destination == 0U || *edge.destination > block_count)
                    continue;
                auto runner = static_cast<std::size_t>(*edge.destination - 1U);
                std::set<std::size_t> visited;
                while (runner != immediate_join && runner != virtual_node && visited.insert(runner).second) {
                    graph_.control_dependencies[graph_.blocks[runner].id].push_back(GlobalDfgControlDependency{
                        source.id, edge.id, edge.guard_expression, graph_.post_dominance_complete});
                    const auto parent = immediate_post_dominators[runner];
                    if (!parent || *parent == runner)
                        break;
                    runner = *parent;
                }
            }
        }
        for (auto& [block, dependencies] : graph_.control_dependencies) {
            static_cast<void>(block);
            std::ranges::sort(dependencies, [](const auto& left, const auto& right) {
                if (left.controller_block != right.controller_block)
                    return left.controller_block < right.controller_block;
                return left.controlling_edge < right.controlling_edge;
            });
        }
        span.attribute("recode.global_dfg.dominance_block_count",
                       static_cast<std::int64_t>(graph_.immediate_dominators.size()));
        span.attribute("recode.global_dfg.control_dependence_count", [&] {
            std::size_t count = 0U;
            for (const auto& [block, dependencies] : graph_.control_dependencies) {
                static_cast<void>(block);
                count += dependencies.size();
            }
            return static_cast<std::int64_t>(count);
        }());
        span.attribute("recode.global_dfg.dominance_complete", graph_.dominance_complete);
        span.attribute("recode.global_dfg.post_dominance_complete", graph_.post_dominance_complete);
        span.result(graph_.dominance_complete && graph_.post_dominance_complete ? "ok" : "partial");
    }

    /// Flattens block-owned Low P-code while preserving the source ordinal and operation provenance.
    /// @return Success after operation IDs and operation-to-block positions are assigned deterministically.
    /// @errors Returns a diagnostic if the source operation count exceeds the contract identity range.
    [[nodiscard]] Result<void> build_operations() {
        telemetry::Span span{"global_dfg.snapshot_low_pcode", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        for (std::size_t instruction_index = 0; instruction_index < instructions_.size(); ++instruction_index) {
            const auto& instruction = *instructions_[instruction_index];
            for (std::size_t ordinal = 0; ordinal < instruction.pcode.operations.size(); ++ordinal) {
                if (ordinal > std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                                        "One instruction exceeds the portable Low P-code ordinal range"));
                GlobalDfgOperation operation;
                operation.id = static_cast<GlobalDfgId>(graph_.operations.size() + 1U);
                operation.low_pcode = instruction.pcode.operations[ordinal];
                operation.instruction_address = instruction.key.address;
                operation.pcode_ordinal = static_cast<std::uint32_t>(ordinal);
                operation.parent_block = instruction_blocks_[instruction_index];
                operation_positions_.emplace(
                    operation.id, OperationPosition{operation.parent_block,
                                                    graph_.blocks[static_cast<std::size_t>(operation.parent_block - 1U)]
                                                            .operations.size(),
                                                    graph_.operations.size()});
                graph_.operation_blocks.emplace(operation.id, operation.parent_block);
                graph_.blocks[static_cast<std::size_t>(operation.parent_block - 1U)].operations.push_back(operation.id);
                graph_.operations.push_back(std::move(operation));
            }
        }
        span.attribute("recode.global_dfg.operation_count", static_cast<std::int64_t>(graph_.operations.size()));
        span.result("ok");
        return {};
    }

    /// Creates a permanent call-site row for every raw CALL, CALLIND, or modeled out-of-body tail transfer.
    /// @return No value; updates local call-boundary and inverse indexes.
    void build_call_boundaries() {
        telemetry::Span span{"global_dfg.index_call_boundaries", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        std::size_t direct_targets_recovered_from_instruction_flow{};
        for (const auto& operation : graph_.operations) {
            const auto opcode = operation.low_pcode.opcode;
            const auto raw_target = !operation.low_pcode.inputs.empty()
                                        ? std::optional<StorageLocation>{operation.low_pcode.inputs.front()}
                                        : std::nullopt;
            const auto instruction_index = instruction_indices_.find(address_key(operation.instruction_address));
            const Instruction* const source_instruction =
                instruction_index != instruction_indices_.end() && instruction_index->second < instructions_.size()
                    ? instructions_[instruction_index->second]
                    : nullptr;
            const bool has_flow_proven_direct_target = source_instruction && source_instruction->flow.target &&
                source_instruction->flow.target->space == input_.function.key.entry.space &&
                (source_instruction->flow.kind == FlowKind::call ||
                 source_instruction->flow.kind == FlowKind::conditional_call);
            GlobalDfgCallBoundary boundary;
            bool is_call = opcode == PcodeOpcode::call || opcode == PcodeOpcode::call_ind;
            if (opcode == PcodeOpcode::call)
                boundary.kind = (raw_target && is_constant(*raw_target)) || has_flow_proven_direct_target
                                    ? GlobalDfgCallKind::direct
                                    : GlobalDfgCallKind::unknown;
            else if (opcode == PcodeOpcode::call_ind)
                boundary.kind = GlobalDfgCallKind::indirect;
            else if ((opcode == PcodeOpcode::branch || opcode == PcodeOpcode::branch_ind) &&
                     source_instruction &&
                     operation.pcode_ordinal + 1U ==
                         source_instruction->pcode.operations.size()) {
                const auto& instruction = *source_instruction;
                const bool has_explicit_successors = std::ranges::any_of(
                    input_.explicit_successors, [&](const GlobalDfgControlSuccessor& successor) {
                        return successor.source_instruction == operation.instruction_address;
                    });
                const bool proven_external_tail = instruction.flow.target &&
                                                  !instruction_indices_.contains(
                                                      address_key(*instruction.flow.target));
                // A BRANCHIND with no recovered in-body successors is retained as a potential tail call. This
                // gives later external analysis a stable boundary to resolve while recovered switch tables remain
                // local control flow and never acquire opaque call effects.
                const bool unresolved_indirect_tail =
                    opcode == PcodeOpcode::branch_ind && instruction.flow.kind == FlowKind::indirect_branch &&
                    instruction.flow.terminal && !instruction.flow.has_fallthrough && !has_explicit_successors;
                if (proven_external_tail || unresolved_indirect_tail) {
                    is_call = true;
                    boundary.kind = GlobalDfgCallKind::tail;
                }
            }
            if (!is_call)
                continue;
            boundary.operation = operation.id;
            boundary.block = operation.parent_block;
            boundary.before_operation = operation.id;
            boundary.after_operation = operation.id;
            const auto function_prefix = input_.function.key.entity.value() + "@" +
                                         input_.function.key.entry.space.name() + ":" +
                                         std::to_string(input_.function.key.entry.offset);
            // The operation address can survive a body replacement; embedding the immutable graph version keeps
            // retained call-site handles from silently resolving against the newly published body.
            boundary.id = function_prefix + "/g:" + std::to_string(graph_.graph_version) + "/call:" +
                          std::to_string(operation.instruction_address.offset) + ":" +
                          std::to_string(operation.pcode_ordinal);
            if (raw_target && is_constant(*raw_target)) {
                boundary.direct_target = raw_target->offset;
            } else if (boundary.kind == GlobalDfgCallKind::direct && has_flow_proven_direct_target) {
                // Some decoder/address-space adapters express the CALL P-code target as a non-const varnode even
                // though instruction flow has the exact direct destination. Preserve that established control-flow
                // fact so the global call graph and ABI input resolver can cross the boundary without guessing from
                // the varnode bits. Indirect calls stay indirect because FlowInfo uses an indirect flow kind.
                boundary.direct_target = source_instruction->flow.target->offset;
                ++direct_targets_recovered_from_instruction_flow;
            }
            graph_.call_site_index.emplace(boundary.id, graph_.call_boundaries.size());
            graph_.call_boundaries.push_back(std::move(boundary));
        }
        span.attribute("recode.global_dfg.call_count", static_cast<std::int64_t>(graph_.call_boundaries.size()));
        span.attribute("recode.global_dfg.call_direct_targets_recovered_from_instruction_flow",
                       static_cast<std::int64_t>(direct_targets_recovered_from_instruction_flow));
        span.result("ok");
    }

    /// Determines whether a demanded storage can reach a real read after a call without a local overwrite.
    /// @param call_operation Operation identity of the call whose post-call state is being tracked.
    /// @param storage Exact storage slice requested after that boundary.
    /// @return True when some known CFG path reaches a local read before a definite write.
    [[nodiscard]] bool has_read_after_call(GlobalDfgId call_operation, const StorageLocation& storage) const {
        const auto position = operation_positions_.find(call_operation);
        if (position == operation_positions_.end())
            return false;
        struct PendingPoint final {
            /// Block being inspected on this possible execution path.
            GlobalDfgId block{};
            /// First operation ordinal to inspect within that block.
            std::size_t next_ordinal{};
        };
        std::vector<PendingPoint> pending{{position->second.block, position->second.block_ordinal + 1U}};
        std::set<std::string> visited;
        while (!pending.empty()) {
            const auto point = pending.back();
            pending.pop_back();
            const auto point_key = std::to_string(point.block) + ":" + std::to_string(point.next_ordinal);
            if (!visited.insert(point_key).second)
                continue;
            const auto& block = graph_.blocks[static_cast<std::size_t>(point.block - 1U)];
            bool stopped = false;
            for (std::size_t ordinal = point.next_ordinal; ordinal < block.operations.size(); ++ordinal) {
                const auto operation_id = block.operations[ordinal];
                const auto& operation = graph_.operations[operation_positions_.at(operation_id).graph_ordinal];
                if (std::ranges::any_of(operation.low_pcode.inputs, [&](const StorageLocation& input_storage) {
                        return storage_slices_overlap(input_storage, storage);
                    }))
                    return true;
                if (operation.low_pcode.output && storage_slice_contains(*operation.low_pcode.output, storage)) {
                    stopped = true;
                    break;
                }
                if (std::ranges::any_of(graph_.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                        return boundary.operation == operation_id;
                    })) {
                    stopped = true;
                    break;
                }
            }
            if (stopped)
                continue;
            for (const auto edge_id : block.successors) {
                const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (edge.destination)
                    pending.push_back(PendingPoint{*edge.destination, 0U});
            }
        }
        return false;
    }

    /// Allocates call-effect values only for storage with a real later local consumer.
    /// @return No value; appends sparse effect values and indexes them by call operation and storage.
    void add_demanded_call_effects() {
        telemetry::Span span{"global_dfg.model_call_effect_barriers", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        std::map<std::string, StorageLocation> demanded_storage;
        for (const auto& operation : graph_.operations) {
            for (const auto& input_storage : operation.low_pcode.inputs) {
                if (is_machine_storage(input_storage))
                    demanded_storage.emplace(storage_key(input_storage), input_storage);
            }
        }
        for (const auto& boundary : graph_.call_boundaries) {
            for (const auto& [key, storage] : demanded_storage) {
                if (!has_read_after_call(boundary.operation, storage))
                    continue;
                GlobalDfgValue effect;
                effect.id = next_value_id_++;
                effect.kind = GlobalDfgValueKind::call_effect;
                effect.storage = storage;
                effect.defining_operation = boundary.operation;
                effect.call_site = boundary.id;
                effect_values_by_operation_[boundary.operation].emplace(key, effect.id);
                value_indices_.emplace(effect.id, graph_.values.size());
                graph_.values.push_back(std::move(effect));
            }
        }
        span.attribute("recode.global_dfg.call_effect_count",
                       static_cast<std::int64_t>(effect_values_by_operation_.size()));
        span.result("ok");
    }

    /// Allocates one constant value and reuses it for repeated identical varnode inputs.
    /// @param storage Constant-space varnode describing the bit-vector value and width.
    /// @return Stable local identity of the canonicalized constant.
    GlobalDfgId constant_value(const StorageLocation& storage) {
        const auto key = storage_key(storage);
        if (const auto found = constant_values_.find(key); found != constant_values_.end())
            return found->second;
        GlobalDfgValue value;
        value.id = next_value_id_++;
        value.kind = GlobalDfgValueKind::constant;
        value.storage = storage;
        value.constant_value = storage.offset;
        constant_values_.emplace(key, value.id);
        value_indices_.emplace(value.id, graph_.values.size());
        graph_.values.push_back(std::move(value));
        return next_value_id_ - 1U;
    }

    /// Allocates a local entry value only after a real Low P-code operand asks for it.
    /// @param storage Machine-state storage consumed by the local operation.
    /// @return Persistent sparse entry identity shared by other reads of the exact slice.
    GlobalDfgId entry_value(const StorageLocation& storage) {
        const auto key = storage_key(storage);
        if (const auto found = entry_values_.find(key); found != entry_values_.end())
            return found->second;
        GlobalDfgValue value;
        value.id = next_value_id_++;
        value.kind = GlobalDfgValueKind::local_entry;
        value.storage = storage;
        entry_values_.emplace(key, value.id);
        value_indices_.emplace(value.id, graph_.values.size());
        graph_.values.push_back(std::move(value));
        return next_value_id_ - 1U;
    }

    /// Allocates an explicit unknown source for an undefined non-machine P-code temporary.
    /// @param storage Uninitialized unique or native bookkeeping storage.
    /// @return Stable local unknown value identity shared by reads of the exact slice.
    GlobalDfgId unknown_value(const StorageLocation& storage) {
        const auto key = storage_key(storage);
        if (const auto found = unknown_values_.find(key); found != unknown_values_.end())
            return found->second;
        GlobalDfgValue value;
        value.id = next_value_id_++;
        value.kind = GlobalDfgValueKind::unknown;
        value.storage = storage;
        unknown_values_.emplace(key, value.id);
        value_indices_.emplace(value.id, graph_.values.size());
        graph_.values.push_back(std::move(value));
        return next_value_id_ - 1U;
    }

    /// Allocates a merge node before resolving incoming states so loop cycles terminate.
    /// @param block Basic block whose exact incoming edge slots feed this merge.
    /// @param storage Storage slice merged at block entry.
    /// @return Existing or newly reserved PHI value identity.
    GlobalDfgId reserve_phi(GlobalDfgId block, const StorageLocation& storage) {
        const auto key = std::to_string(block) + "/" + storage_key(storage);
        if (const auto found = phi_values_.find(key); found != phi_values_.end())
            return found->second;
        GlobalDfgValue value;
        value.id = next_value_id_++;
        value.kind = GlobalDfgValueKind::phi;
        value.storage = storage;
        phi_values_.emplace(key, value.id);
        value_indices_.emplace(value.id, graph_.values.size());
        graph_.values.push_back(std::move(value));
        return next_value_id_ - 1U;
    }

    /// Adds one edge-indexed PHI operand and its reverse use so both slice directions see the same dependency.
    /// @param phi_id PHI value receiving this predecessor's reaching definition.
    /// @param edge_id Exact CFG edge represented by the appended operand.
    /// @param input_id SSA value selected on that edge.
    /// @return No value; updates the PHI's ordered inputs and the source value's use list together.
    void append_phi_input(GlobalDfgId phi_id, GlobalDfgId edge_id, GlobalDfgId input_id) {
        const auto phi_index = value_indices_.at(phi_id);
        const auto input_ordinal = static_cast<std::uint32_t>(graph_.values[phi_index].inputs.size());
        graph_.values[phi_index].inputs.push_back(input_id);
        graph_.values[phi_index].phi_incoming_edges.push_back(edge_id);
        graph_.values[value_indices_.at(input_id)].uses.push_back(
            GlobalDfgUseRef{phi_id, input_ordinal, true});
    }

    /// Composes one explicitly modeled partial register write into a wider machine-state value.
    /// @param operation Narrow Low P-code definition whose output overlaps the demanded full register.
    /// @param demanded Exact wider register slice requested by a real operation operand.
    /// @return Stable composition node when an architecture rule exactly covers the write, otherwise Unknown.
    GlobalDfgId partial_register_value(const GlobalDfgOperation& operation, const StorageLocation& demanded) {
        if (!operation.output || !input_.effect_profile)
            return unknown_value(demanded);
        const auto write_value = std::ranges::find(graph_.values, *operation.output, &GlobalDfgValue::id);
        if (write_value == graph_.values.end() || !write_value->storage)
            return unknown_value(demanded);
        const auto rule = std::ranges::find_if(input_.effect_profile->register_write_rules,
                                               [&](const auto& candidate) {
                                                   return candidate.full_storage == demanded &&
                                                          candidate.written_storage == *write_value->storage;
                                               });
        if (rule == input_.effect_profile->register_write_rules.end() ||
            !storage_slice_contains(rule->full_storage, rule->written_storage) ||
            rule->full_storage.space != rule->written_storage.space ||
            (rule->mode == GlobalDfgRegisterWriteMode::zero_extend_high_bits &&
             rule->written_storage.offset != rule->full_storage.offset))
            return unknown_value(demanded);

        const auto key = std::to_string(operation.id) + "/" + storage_key(demanded);
        if (const auto found = register_composition_values_.find(key); found != register_composition_values_.end())
            return found->second;
        GlobalDfgValue composition;
        composition.id = next_value_id_++;
        composition.kind = GlobalDfgValueKind::register_composition;
        composition.storage = demanded;
        composition.defining_operation = operation.id;
        composition.register_composition = GlobalDfgRegisterComposition{rule->written_storage, rule->mode};
        const auto composition_id = composition.id;
        register_composition_values_.emplace(key, composition_id);
        value_indices_.emplace(composition_id, graph_.values.size());
        graph_.values.push_back(std::move(composition));

        std::vector<GlobalDfgId> composition_inputs;
        // A preserving write needs the old full value; a zero-extending write defines the whole result from the
        // written low slice and architectural zeros, so it must not retain the previous high bits.
        if (rule->mode == GlobalDfgRegisterWriteMode::preserve_unwritten_bits)
            composition_inputs.push_back(resolve_before_operation(operation, demanded));
        composition_inputs.push_back(*operation.output);
        graph_.values[value_indices_.at(composition_id)].inputs = composition_inputs;
        for (std::size_t ordinal = 0; ordinal < composition_inputs.size(); ++ordinal) {
            const auto source = value_indices_.find(composition_inputs[ordinal]);
            if (source != value_indices_.end())
                graph_.values[source->second].uses.push_back(
                    GlobalDfgUseRef{composition_id, static_cast<std::uint32_t>(ordinal), true});
        }
        return composition_id;
    }

    /// Resolves the value at the end of a block, recursing only across its predecessor edges.
    /// @param block Basic block whose terminal machine state is queried.
    /// @param storage Exact storage slice requested by the current local use.
    /// @param active Recursion keys used to detect loop-carried state resolution.
    /// @return Reaching SSA value identity, including a lazy entry or loop PHI when needed.
    GlobalDfgId resolve_block_end(GlobalDfgId block, const StorageLocation& storage, std::set<std::string>& active) {
        const auto& local_block = graph_.blocks[static_cast<std::size_t>(block - 1U)];
        for (auto iterator = local_block.operations.rbegin(); iterator != local_block.operations.rend(); ++iterator) {
            const auto& operation = graph_.operations[operation_positions_.at(*iterator).graph_ordinal];
            if (operation.output) {
                const auto output_index = value_indices_.at(*operation.output);
                const auto& output_storage = graph_.values[output_index].storage;
                if (output_storage == storage)
                    return *operation.output;
                if (output_storage && storage_slices_overlap(*output_storage, storage))
                    return partial_register_value(operation, storage);
            }
            if (const auto effects = effect_values_by_operation_.find(operation.id);
                effects != effect_values_by_operation_.end()) {
                if (const auto effect = effects->second.find(storage_key(storage)); effect != effects->second.end())
                    return effect->second;
            }
        }
        return resolve_block_entry(block, storage, active);
    }

    /// Resolves a block-entry value using every exact predecessor edge, including parallel edges.
    /// @param block Basic block whose input state is queried.
    /// @param storage Exact storage slice demanded by a local Low P-code read.
    /// @param active Recursion keys used to detect back-edge cycles.
    /// @return A single predecessor value, sparse entry, or edge-indexed PHI value.
    GlobalDfgId resolve_block_entry(GlobalDfgId block, const StorageLocation& storage, std::set<std::string>& active) {
        const auto key = std::to_string(block) + "/" + storage_key(storage);
        if (active.contains(key))
            return reserve_phi(block, storage);
        const auto& local_block = graph_.blocks[static_cast<std::size_t>(block - 1U)];
        if (local_block.predecessors.empty())
            return is_machine_storage(storage) ? entry_value(storage) : unknown_value(storage);
        if (local_block.predecessors.size() == 1U) {
            const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(local_block.predecessors.front() - 1U)];
            if (edge.source == 0U)
                return is_machine_storage(storage) ? entry_value(storage) : unknown_value(storage);
            active.insert(key);
            const auto value = resolve_block_end(edge.source, storage, active);
            active.erase(key);
            // A recursive cycle may have reserved this single-predecessor block while another frame was active.
            // Seal that placeholder now so cyclic SSA never publishes a rootless PHI.
            if (const auto reserved = phi_values_.find(key); reserved != phi_values_.end()) {
                auto& phi_value = graph_.values[value_indices_.at(reserved->second)];
                if (phi_value.inputs.empty())
                    append_phi_input(reserved->second, edge.id, value);
                return reserved->second;
            }
            return value;
        }
        const auto phi = reserve_phi(block, storage);
        const auto phi_index = value_indices_.at(phi);
        if (!graph_.values[phi_index].inputs.empty())
            return phi;
        active.insert(key);
        for (const auto edge_id : local_block.predecessors) {
            const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
            const auto value = edge.source == 0U
                                   ? (is_machine_storage(storage) ? entry_value(storage) : unknown_value(storage))
                                   : resolve_block_end(edge.source, storage, active);
            append_phi_input(phi, edge_id, value);
        }
        active.erase(key);
        return phi;
    }

    /// Resolves a storage input immediately before one operation within its containing block.
    /// @param operation Operation whose input operand is being connected.
    /// @param storage Exact storage slice consumed by that operand.
    /// @return The latest local definition, call effect, or path-merged block-entry value.
    GlobalDfgId resolve_before_operation(const GlobalDfgOperation& operation, const StorageLocation& storage) {
        const auto& position = operation_positions_.at(operation.id);
        const auto& block = graph_.blocks[static_cast<std::size_t>(position.block - 1U)];
        for (std::size_t ordinal = position.block_ordinal; ordinal > 0U; --ordinal) {
            const auto prior_id = block.operations[ordinal - 1U];
            const auto& prior = graph_.operations[operation_positions_.at(prior_id).graph_ordinal];
            if (prior.output) {
                const auto& output_storage = graph_.values[value_indices_.at(*prior.output)].storage;
                if (output_storage == storage)
                    return *prior.output;
                if (output_storage && storage_slices_overlap(*output_storage, storage))
                    return partial_register_value(prior, storage);
            }
            if (const auto effects = effect_values_by_operation_.find(prior.id);
                effects != effect_values_by_operation_.end()) {
                if (const auto effect = effects->second.find(storage_key(storage)); effect != effects->second.end())
                    return effect->second;
            }
        }
        std::set<std::string> active;
        return resolve_block_entry(position.block, storage, active);
    }

    /// Collects the original machine-entry slices that contribute to one linked operand value.
    /// @param value_id Local value identity whose origin is being traced.
    /// @param visited Value identities already examined; it also terminates loop-carried PHI walks.
    /// @param origins Deduplicated entry slices reached through PHI and defining-operation inputs.
    /// @return No value; appends only actual machine entries, never the derived operand's destination storage.
    void collect_entry_origins(GlobalDfgId value_id, std::set<GlobalDfgId>& visited,
                               std::map<std::string, StorageLocation>& origins) const {
        if (!visited.insert(value_id).second)
            return;
        const auto found = value_indices_.find(value_id);
        if (found == value_indices_.end())
            return;
        const auto& value = graph_.values[found->second];
        if (value.kind == GlobalDfgValueKind::local_entry && value.storage && is_machine_storage(*value.storage))
            origins.emplace(storage_key(*value.storage), *value.storage);
        for (const auto input : value.inputs) {
            collect_entry_origins(input, visited, origins);
        }
        if (value.kind == GlobalDfgValueKind::operation_output && value.defining_operation) {
            const auto position = operation_positions_.find(*value.defining_operation);
            if (position != operation_positions_.end()) {
                const auto& definition = graph_.operations[position->second.graph_ordinal];
                for (const auto input : definition.inputs) {
                    collect_entry_origins(input, visited, origins);
                }
            }
        }
    }

    /// Connects every raw operation operand to sparse local SSA values and records real entry reads.
    /// @return No value; fills output definitions, ordered uses, PHIs, and entry-read facts.
    void build_ssa_links() {
        telemetry::Span span{"global_dfg.build_sparse_ssa", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        for (auto& operation : graph_.operations) {
            if (!operation.low_pcode.output)
                continue;
            GlobalDfgValue value;
            value.id = next_value_id_++;
            value.kind = GlobalDfgValueKind::operation_output;
            value.storage = *operation.low_pcode.output;
            value.defining_operation = operation.id;
            operation.output = value.id;
            value_indices_.emplace(value.id, graph_.values.size());
            graph_.values.push_back(std::move(value));
        }
        for (auto& operation : graph_.operations) {
            operation.inputs.reserve(operation.low_pcode.inputs.size());
            for (std::size_t ordinal = 0; ordinal < operation.low_pcode.inputs.size(); ++ordinal) {
                const auto& storage = operation.low_pcode.inputs[ordinal];
                const auto value_id = is_constant(storage) ? constant_value(storage)
                                                            : resolve_before_operation(operation, storage);
                operation.inputs.push_back(value_id);
                graph_.values[value_indices_.at(value_id)].uses.push_back(
                    GlobalDfgUseRef{operation.id, static_cast<std::uint32_t>(ordinal)});
                std::set<GlobalDfgId> visited;
                std::map<std::string, StorageLocation> origins;
                collect_entry_origins(value_id, visited, origins);
                for (const auto& [origin_key, origin_storage] : origins) {
                    static_cast<void>(origin_key);
                    graph_.local_input_reads.push_back(
                        GlobalDfgLocalInputRead{origin_storage, operation.id, static_cast<std::uint32_t>(ordinal)});
                }
            }
        }
        for (auto& boundary : graph_.call_boundaries) {
            const auto& operation = graph_.operations[operation_positions_.at(boundary.operation).graph_ordinal];
            if (!operation.inputs.empty())
                boundary.target_value = operation.inputs.front();
        }
        span.attribute("recode.global_dfg.value_count", static_cast<std::int64_t>(graph_.values.size()));
        span.attribute("recode.global_dfg.local_entry_count",
                       static_cast<std::int64_t>(entry_values_.size()));
        span.attribute("recode.global_dfg.phi_count", static_cast<std::int64_t>(phi_values_.size()));
        span.attribute("recode.global_dfg.local_entry_read_count",
                       static_cast<std::int64_t>(graph_.local_input_reads.size()));
        span.result("ok");
    }

    /// Materializes architectural partial-register results even when Low P-code never reads the wider register.
    /// @return No value; adds revision-local composition values required by interprocedural exit queries.
    /// @post Every profile-declared narrow write can be queried as its full machine-state slice at function exit.
    void build_machine_effect_compositions() {
        if (!input_.effect_profile)
            return;
        for (const auto& operation : graph_.operations) {
            if (!operation.output)
                continue;
            const auto output = std::ranges::find(graph_.values, *operation.output, &GlobalDfgValue::id);
            if (output == graph_.values.end() || !output->storage)
                continue;
            const auto output_storage = *output->storage;
            for (const auto& rule : input_.effect_profile->register_write_rules) {
                if (rule.written_storage == output_storage && rule.full_storage != rule.written_storage)
                    static_cast<void>(partial_register_value(operation, rule.full_storage));
            }
        }
    }

    /// Folds a bounded chain of constant pointer additions/subtractions without applying a type or alias assumption.
    /// @param value_id SSA value used as a memory address.
    /// @param depth Number of constant-add nodes already followed; the bound prevents malformed chains from
    ///              consuming unbounded builder stack.
    /// @return Optional base storage and signed byte displacement when the expression has one symbolic base.
    [[nodiscard]] std::pair<std::optional<StorageLocation>, std::optional<std::int64_t>>
    normalize_address(GlobalDfgId value_id, std::size_t depth = 0U) const {
        using NormalizedAddress =
            std::pair<std::optional<StorageLocation>, std::optional<std::int64_t>>;
        std::unordered_map<GlobalDfgId, NormalizedAddress> normalized_values;
        std::unordered_set<GlobalDfgId> active_values;
        return normalize_address(value_id, depth, normalized_values, active_values);
    }

    /// Normalizes one SSA address using a memoized path walk so identical PHI inputs keep their common affine base.
    /// @param value_id SSA value used as a memory address.
    /// @param depth Number of address-producing values already followed; the bound prevents malformed cycles from
    ///              consuming unbounded builder stack.
    /// @param normalized_values Per-query memo table for exact address expressions already resolved.
    /// @param active_values SSA values on the current recursion path; repeated values make that route opaque.
    /// @return Optional base storage and signed byte displacement when all PHI inputs agree on one result.
    [[nodiscard]] std::pair<std::optional<StorageLocation>, std::optional<std::int64_t>> normalize_address(
        GlobalDfgId value_id, std::size_t depth,
        std::unordered_map<GlobalDfgId,
                           std::pair<std::optional<StorageLocation>, std::optional<std::int64_t>>>& normalized_values,
        std::unordered_set<GlobalDfgId>& active_values) const {
        using NormalizedAddress =
            std::pair<std::optional<StorageLocation>, std::optional<std::int64_t>>;
        const auto& address_value = graph_.values[value_indices_.at(value_id)];
        const auto opaque_address = std::pair{address_value.storage, std::optional<std::int64_t>{}};
        if (const auto cached = normalized_values.find(value_id); cached != normalized_values.end())
            return cached->second;
        if (depth >= 64U || active_values.contains(value_id))
            return opaque_address;
        active_values.insert(value_id);
        const auto normalized = [&]() -> NormalizedAddress {
            if (address_value.kind == GlobalDfgValueKind::phi) {
                if (address_value.inputs.empty())
                    return {address_value.storage,
                            address_value.storage ? std::optional<std::int64_t>{0} : std::nullopt};
                std::optional<NormalizedAddress> common;
                // A PHI is a safe address coordinate only when all edge values independently normalize to the same
                // symbolic base and displacement. When alternatives differ, keep the PHI's own SSA storage as a
                // local coordinate: field offsets relative to this selected pointer remain exact without asserting
                // that the incoming pointers identify the same object.
                for (const auto input_id : address_value.inputs) {
                    const auto alternative = normalize_address(input_id, depth + 1U, normalized_values, active_values);
                    if (!alternative.first || !alternative.second || (common && *common != alternative))
                        return {address_value.storage,
                                address_value.storage ? std::optional<std::int64_t>{0} : std::nullopt};
                    common = alternative;
                }
                return *common;
            }
            if (!address_value.defining_operation)
                return {address_value.storage,
                        address_value.storage ? std::optional<std::int64_t>{0} : std::nullopt};

            const auto& definition = graph_.operations[
                operation_positions_.at(*address_value.defining_operation).graph_ordinal];
            const bool is_add = definition.low_pcode.opcode == PcodeOpcode::int_add;
            const bool is_subtract = definition.low_pcode.opcode == PcodeOpcode::int_sub;
            if ((!is_add && !is_subtract) || definition.inputs.size() != 2U)
                return {address_value.storage,
                        address_value.storage ? std::optional<std::int64_t>{0} : std::nullopt};
            const auto& first = graph_.values[value_indices_.at(definition.inputs[0])];
            const auto& second = graph_.values[value_indices_.at(definition.inputs[1])];
            /// Interprets a P-code constant as a signed two's-complement byte displacement at its declared width.
            /// @param value Candidate constant whose storage width bounds sign extension.
            /// @return Signed displacement when it fits the service's 64-bit address model.
            const auto signed_offset = [](const GlobalDfgValue& value) -> std::optional<std::int64_t> {
                if (value.kind != GlobalDfgValueKind::constant || !value.constant_value || !value.storage ||
                    value.storage->size == 0U || value.storage->size > sizeof(std::uint64_t))
                    return std::nullopt;
                const auto bit_width = static_cast<unsigned>(value.storage->size * 8U);
                const auto mask = bit_width == 64U ? std::numeric_limits<std::uint64_t>::max()
                                                   : (std::uint64_t{1} << bit_width) - 1U;
                const auto raw = *value.constant_value & mask;
                const auto sign_bit = std::uint64_t{1} << (bit_width - 1U);
                if ((raw & sign_bit) == 0U)
                    return static_cast<std::int64_t>(raw);
                const auto magnitude = ((~raw) & mask) + 1U;
                if (magnitude == (std::uint64_t{1} << 63U))
                    return std::numeric_limits<std::int64_t>::min();
                return -static_cast<std::int64_t>(magnitude);
            };

            const GlobalDfgValue* base{};
            const GlobalDfgValue* displacement{};
            if (is_add && first.kind == GlobalDfgValueKind::constant) {
                base = &second;
                displacement = &first;
            } else if (second.kind == GlobalDfgValueKind::constant) {
                base = &first;
                displacement = &second;
            } else {
                return opaque_address;
            }
            auto delta = signed_offset(*displacement);
            if (!delta)
                return opaque_address;
            if (is_subtract) {
                if (*delta == std::numeric_limits<std::int64_t>::min())
                    return opaque_address;
                *delta = -*delta;
            }
            const auto [normalized_base, normalized_offset] =
                normalize_address(base->id, depth + 1U, normalized_values, active_values);
            if (!normalized_base || !normalized_offset)
                return opaque_address;
            if ((*delta > 0 && *normalized_offset > std::numeric_limits<std::int64_t>::max() - *delta) ||
                (*delta < 0 && *normalized_offset < std::numeric_limits<std::int64_t>::min() - *delta))
                return opaque_address;
            return {normalized_base, *normalized_offset + *delta};
        }();
        active_values.erase(value_id);
        // Cache exact results only; opacity caused by a cycle is specific to the active recursion path.
        if (normalized.second)
            normalized_values.emplace(value_id, normalized);
        return normalized;
    }

    /// Builds conservative memory content and address indexes without claiming exact heap aliases.
    /// @return No value; records ordered LOAD/STORE accesses and possible preceding memory contributors.
    void build_memory_index() {
        telemetry::Span span{"global_dfg.index_memory_accesses", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        std::optional<GlobalDfgId> preceding_access;
        bool preceding_unknown_call = false;
        for (auto& operation : graph_.operations) {
            if (std::ranges::any_of(graph_.call_boundaries, [&](const GlobalDfgCallBoundary& boundary) {
                    return boundary.operation == operation.id;
                }))
                preceding_unknown_call = true;
            const bool is_load = operation.low_pcode.opcode == PcodeOpcode::load;
            const bool is_store = operation.low_pcode.opcode == PcodeOpcode::store;
            if (!is_load && !is_store)
                continue;
            GlobalDfgMemoryAccess access;
            access.id = static_cast<GlobalDfgId>(graph_.memory_accesses.size() + 1U);
            access.operation = operation.id;
            access.memory_space = operation.low_pcode.memory_space;
            access.size_bytes = is_load && operation.low_pcode.output
                                    ? operation.low_pcode.output->size
                                    : (operation.low_pcode.inputs.size() > 2U
                                           ? operation.low_pcode.inputs[2].size
                                           : 0U);
            access.is_write = is_store;
            access.volatile_access = operation.low_pcode.volatile_access;
            access.atomic_access = operation.low_pcode.atomic_access;
            access.has_unknown_effect = preceding_unknown_call || graph_.cfg_incomplete;
            if (operation.inputs.size() > 1U) {
                access.address_value = operation.inputs[1];
                const auto [base, offset] = normalize_address(operation.inputs[1]);
                access.normalized_base = base;
                access.normalized_offset = offset;
            }
            if (is_store && operation.inputs.size() > 2U)
                access.content_value = operation.inputs[2];
            if (is_load)
                access.content_value = operation.output;
            // A single ordered predecessor preserves the transitive may-reach history in O(M) graph storage.
            // Alias and address-space filtering happens when a query walks this chain, not while materializing it.
            if (preceding_access)
                access.may_reach_accesses.push_back(*preceding_access);
            operation.memory_access = access.id;
            preceding_access = access.id;
            graph_.memory_accesses.push_back(std::move(access));
        }
        span.attribute("recode.global_dfg.memory_access_count",
                       static_cast<std::int64_t>(graph_.memory_accesses.size()));
        span.result("ok");
    }

    /// Builds stable-ID-to-vector-position maps after all graph nodes have been finalized.
    /// @return No value; read-only service lookups can avoid repeated full-vector scans.
    void build_graph_indexes() {
        graph_.operation_index.reserve(graph_.operations.size());
        for (std::size_t index = 0; index < graph_.operations.size(); ++index)
            graph_.operation_index.emplace(graph_.operations[index].id, index);
        graph_.operation_ordinals.reserve(graph_.operations.size());
        for (const auto& block : graph_.blocks) {
            for (std::size_t ordinal = 0; ordinal < block.operations.size(); ++ordinal)
                graph_.operation_ordinals.emplace(block.operations[ordinal], ordinal);
        }
        graph_.value_index.reserve(graph_.values.size());
        for (std::size_t index = 0; index < graph_.values.size(); ++index)
            graph_.value_index.emplace(graph_.values[index].id, index);
        graph_.memory_access_index.reserve(graph_.memory_accesses.size());
        for (std::size_t index = 0; index < graph_.memory_accesses.size(); ++index)
            graph_.memory_access_index.emplace(graph_.memory_accesses[index].id, index);
        for (const auto& operation : graph_.operations) {
            if (operation.low_pcode.opcode != PcodeOpcode::load || !operation.low_pcode.output)
                continue;
            const auto& output = *operation.low_pcode.output;
            const auto output_key = output.space.name() + ":" + std::to_string(output.offset) + ":" +
                                    std::to_string(output.size);
            graph_.load_operations_by_output_storage[output_key].push_back(operation.id);
        }
    }

    /// Complements a bounded predicate while canonicalizing supported comparison polarity.
    /// @param expression Predicate spelling produced from linked SSA values.
    /// @return Canonical opposite comparison when supported; otherwise a visibly negated expression.
    [[nodiscard]] static std::string complement_condition_text(std::string_view expression) {
        if (expression.starts_with("!(") && expression.size() >= 3U) {
            std::size_t depth = 0U;
            for (std::size_t index = 1U; index < expression.size(); ++index) {
                if (expression[index] == '(')
                    ++depth;
                else if (expression[index] == ')') {
                    if (depth == 0U)
                        break;
                    --depth;
                    if (depth == 0U) {
                        if (index + 1U == expression.size())
                            return complement_condition_text(expression.substr(2U, expression.size() - 3U));
                        break;
                    }
                }
            }
        }

        constexpr std::array comparisons{
            std::pair<std::string_view, std::string_view>{" <=s ", " >s "},
            std::pair<std::string_view, std::string_view>{" <s ", " >=s "},
            std::pair<std::string_view, std::string_view>{" <=u ", " >u "},
            std::pair<std::string_view, std::string_view>{" <u ", " >=u "},
            std::pair<std::string_view, std::string_view>{" == ", " != "},
            std::pair<std::string_view, std::string_view>{" != ", " == "},
            std::pair<std::string_view, std::string_view>{" >s ", " <=s "},
            std::pair<std::string_view, std::string_view>{" >=s ", " <s "},
            std::pair<std::string_view, std::string_view>{" >u ", " <=u "},
            std::pair<std::string_view, std::string_view>{" >=u ", " <u "}};
        std::optional<std::pair<std::string_view, std::string_view>> matched_comparison;
        std::size_t comparison_position = std::string_view::npos;
        for (const auto& [relation, inverse] : comparisons) {
            const auto position = expression.find(relation);
            if (position == std::string_view::npos)
                continue;
            if (matched_comparison)
                return "!(" + std::string(expression) + ")";
            matched_comparison = std::pair{relation, inverse};
            comparison_position = position;
        }
        if (matched_comparison && expression.find_first_of("()") == std::string_view::npos &&
            expression.find(" && ") == std::string_view::npos &&
            expression.find(" || ") == std::string_view::npos) {
            const auto [relation, inverse] = *matched_comparison;
            return std::string(expression.substr(0U, comparison_position)) + std::string(inverse) +
                   std::string(expression.substr(comparison_position + relation.size()));
        }
        return "!(" + std::string(expression) + ")";
    }

    /// Renders one comparison operand without conflating different SSA definitions in reused temporary storage.
    /// @param value_id Linked SSA value consumed by the comparison.
    /// @param fallback_storage Raw operand storage retained if the graph value is unavailable.
    /// @return Address-space, width, and definition-qualified operand text.
    [[nodiscard]] std::string condition_operand_text(GlobalDfgId value_id,
                                                     const StorageLocation& fallback_storage) const {
        const auto found = value_indices_.find(value_id);
        if (found == value_indices_.end())
            return storage_key(fallback_storage);
        const auto& value = graph_.values[found->second];
        if ((value.kind == GlobalDfgValueKind::constant || value.kind == GlobalDfgValueKind::local_entry) &&
            value.storage)
            return storage_key(*value.storage);
        if (value.storage)
            return "value:v" + std::to_string(value.id) + "[" + storage_key(*value.storage) + "]";
        return "value:v" + std::to_string(value.id);
    }

    /// Renders a predicate from the branch's linked SSA condition rather than a same-named earlier varnode.
    /// @param value_id SSA value consumed as the conditional branch predicate.
    /// @param active Values already expanded while following boolean operations.
    /// @return Bounded predicate text, or an explicit unknown for merged or unsupported expressions.
    [[nodiscard]] std::string condition_text(GlobalDfgId value_id, std::set<GlobalDfgId>& active) const {
        if (!active.insert(value_id).second)
            return "unknown(cyclic_condition)";
        const auto value_index = value_indices_.find(value_id);
        if (value_index == value_indices_.end())
            return "unknown(missing_condition_value)";
        const auto& value = graph_.values[value_index->second];
        if (value.kind == GlobalDfgValueKind::constant && value.constant_value) {
            active.erase(value_id);
            return *value.constant_value == 0U ? "false" : "true";
        }
        if (!value.defining_operation) {
            active.erase(value_id);
            if (value.kind == GlobalDfgValueKind::local_entry && value.storage)
                return storage_key(*value.storage) + " != 0";
            if (value.kind == GlobalDfgValueKind::unknown)
                return "unknown(undefined_condition)";
            // PHIs and call effects have exact local identities even when their source expression cannot be
            // flattened into one comparison. Naming the SSA node avoids falling back to a reused storage label.
            return "value:v" + std::to_string(value_id) + " != 0";
        }
        const auto operation_position = operation_positions_.find(*value.defining_operation);
        if (operation_position == operation_positions_.end()) {
            active.erase(value_id);
            return "unknown(missing_condition_definition)";
        }
        const auto& definition = graph_.operations[operation_position->second.graph_ordinal];
        const auto& inputs = definition.inputs;
        const auto& raw_inputs = definition.low_pcode.inputs;
        std::string expression;
        const auto comparison = [&]() -> std::string {
            if (inputs.size() < 2U || raw_inputs.size() < 2U)
                return "unknown(malformed_comparison)";
            const auto relation = definition.low_pcode.opcode == PcodeOpcode::int_equal        ? " == "
                                  : definition.low_pcode.opcode == PcodeOpcode::int_not_equal  ? " != "
                                  : definition.low_pcode.opcode == PcodeOpcode::int_sless      ? " <s "
                                  : definition.low_pcode.opcode == PcodeOpcode::int_sless_equal ? " <=s "
                                  : definition.low_pcode.opcode == PcodeOpcode::int_less        ? " <u "
                                                                                                : " <=u ";
            const auto left = condition_operand_text(inputs[0], raw_inputs[0]);
            const auto right = condition_operand_text(inputs[1], raw_inputs[1]);
            return left + relation + right;
        };
        switch (definition.low_pcode.opcode) {
        case PcodeOpcode::int_equal:
        case PcodeOpcode::int_not_equal:
        case PcodeOpcode::int_sless:
        case PcodeOpcode::int_sless_equal:
        case PcodeOpcode::int_less:
        case PcodeOpcode::int_less_equal:
            expression = comparison();
            break;
        case PcodeOpcode::bool_negate:
            if (inputs.size() == 1U) {
                const auto inner = condition_text(inputs.front(), active);
                expression = inner.starts_with("unknown") ? inner : complement_condition_text(inner);
            } else {
                expression = "unknown(malformed_boolean_negation)";
            }
            break;
        case PcodeOpcode::copy:
            expression = inputs.size() == 1U ? condition_text(inputs.front(), active)
                                             : "unknown(malformed_condition_copy)";
            break;
        case PcodeOpcode::bool_and:
        case PcodeOpcode::bool_or:
            if (inputs.size() == 2U) {
                const auto connective = definition.low_pcode.opcode == PcodeOpcode::bool_and ? " && " : " || ";
                expression = "(" + condition_text(inputs[0], active) + connective +
                             condition_text(inputs[1], active) + ")";
            } else {
                expression = "unknown(malformed_boolean_expression)";
            }
            break;
        default:
            expression = "value:v" + std::to_string(value_id) + " != 0";
            break;
        }
        active.erase(value_id);
        return expression.size() <= 512U ? expression : "unknown(condition_budget)";
    }

    /// Returns a bit width only when byte-to-bit conversion fits the public typed-predicate field.
    /// @param storage Machine slice whose byte size defines the comparison operand width.
    /// @return Exact width in bits, or zero when storage is absent or outside the contract range.
    [[nodiscard]] static std::uint32_t predicate_operand_width(const std::optional<StorageLocation>& storage) {
        if (!storage || storage->size == 0U ||
            storage->size > std::numeric_limits<std::uint32_t>::max() / 8U)
            return 0U;
        return static_cast<std::uint32_t>(storage->size * 8U);
    }

    /// Negates one typed comparison while preserving its original operand ordering and SSA provenance.
    /// @param predicate Predicate atom selected by one branch edge.
    /// @return No value; changes only its effective logical comparison operator.
    static void invert_typed_predicate(GlobalDfgTypedPredicate& predicate) {
        switch (predicate.predicate) {
            case GlobalDfgPredicateOperator::equal:
                predicate.predicate = GlobalDfgPredicateOperator::not_equal;
                break;
            case GlobalDfgPredicateOperator::not_equal:
                predicate.predicate = GlobalDfgPredicateOperator::equal;
                break;
            case GlobalDfgPredicateOperator::signed_less:
                predicate.predicate = GlobalDfgPredicateOperator::signed_greater_equal;
                break;
            case GlobalDfgPredicateOperator::signed_less_equal:
                predicate.predicate = GlobalDfgPredicateOperator::signed_greater;
                break;
            case GlobalDfgPredicateOperator::signed_greater:
                predicate.predicate = GlobalDfgPredicateOperator::signed_less_equal;
                break;
            case GlobalDfgPredicateOperator::signed_greater_equal:
                predicate.predicate = GlobalDfgPredicateOperator::signed_less;
                break;
            case GlobalDfgPredicateOperator::unsigned_less:
                predicate.predicate = GlobalDfgPredicateOperator::unsigned_greater_equal;
                break;
            case GlobalDfgPredicateOperator::unsigned_less_equal:
                predicate.predicate = GlobalDfgPredicateOperator::unsigned_greater;
                break;
            case GlobalDfgPredicateOperator::unsigned_greater:
                predicate.predicate = GlobalDfgPredicateOperator::unsigned_less_equal;
                break;
            case GlobalDfgPredicateOperator::unsigned_greater_equal:
                predicate.predicate = GlobalDfgPredicateOperator::unsigned_less;
                break;
            case GlobalDfgPredicateOperator::nonzero:
                predicate.predicate = GlobalDfgPredicateOperator::zero;
                break;
            case GlobalDfgPredicateOperator::zero:
                predicate.predicate = GlobalDfgPredicateOperator::nonzero;
                break;
        }
    }

    /// Reconstructs one comparison atom from the exact SSA definition reaching a branch condition.
    /// @param value_id Condition value whose defining chain is inspected.
    /// @param active SSA values already visited while unwrapping copies and boolean negations.
    /// @return A typed simple predicate, or no value for PHIs, compound conditions, cycles, and unsupported ops.
    /// @invariants Operand IDs are the graph's reaching SSA values, never a same-storage textual guess.
    [[nodiscard]] std::optional<GlobalDfgTypedPredicate> typed_condition(
        GlobalDfgId value_id, std::set<GlobalDfgId>& active) const {
        if (!active.insert(value_id).second)
            return std::nullopt;
        const auto value_position = value_indices_.find(value_id);
        if (value_position == value_indices_.end()) {
            active.erase(value_id);
            return std::nullopt;
        }
        const auto& value = graph_.values[value_position->second];
        if (!value.defining_operation) {
            active.erase(value_id);
            if (value.kind != GlobalDfgValueKind::local_entry || !value.storage)
                return std::nullopt;
            GlobalDfgTypedPredicate result{value_id, std::nullopt, value_id, std::nullopt,
                                           GlobalDfgPredicateOperator::nonzero};
            result.left_width_bits = predicate_operand_width(value.storage);
            return result;
        }
        const auto operation_position = operation_positions_.find(*value.defining_operation);
        if (operation_position == operation_positions_.end()) {
            active.erase(value_id);
            return std::nullopt;
        }
        const auto& definition = graph_.operations[operation_position->second.graph_ordinal];
        if (definition.low_pcode.opcode == PcodeOpcode::copy && definition.inputs.size() == 1U) {
            auto result = typed_condition(definition.inputs.front(), active);
            active.erase(value_id);
            return result;
        }
        if (definition.low_pcode.opcode == PcodeOpcode::bool_negate && definition.inputs.size() == 1U) {
            auto result = typed_condition(definition.inputs.front(), active);
            active.erase(value_id);
            if (result)
                invert_typed_predicate(*result);
            return result;
        }
        if (definition.inputs.size() != 2U) {
            active.erase(value_id);
            return std::nullopt;
        }
        std::optional<GlobalDfgPredicateOperator> predicate;
        switch (definition.low_pcode.opcode) {
            case PcodeOpcode::int_equal: predicate = GlobalDfgPredicateOperator::equal; break;
            case PcodeOpcode::int_not_equal: predicate = GlobalDfgPredicateOperator::not_equal; break;
            case PcodeOpcode::int_sless: predicate = GlobalDfgPredicateOperator::signed_less; break;
            case PcodeOpcode::int_sless_equal: predicate = GlobalDfgPredicateOperator::signed_less_equal; break;
            case PcodeOpcode::int_less: predicate = GlobalDfgPredicateOperator::unsigned_less; break;
            case PcodeOpcode::int_less_equal: predicate = GlobalDfgPredicateOperator::unsigned_less_equal; break;
            default: break;
        }
        active.erase(value_id);
        if (!predicate)
            return std::nullopt;
        GlobalDfgTypedPredicate result{value_id, definition.id, definition.inputs[0], definition.inputs[1],
                                       *predicate};
        if (definition.low_pcode.inputs.size() == 2U) {
            result.left_width_bits = predicate_operand_width(definition.low_pcode.inputs[0]);
            result.right_width_bits = predicate_operand_width(definition.low_pcode.inputs[1]);
        }
        return result;
    }

    /// Replaces generated conditional-edge text with a predicate expanded from the branch's exact SSA operand.
    /// @return No value; explicit provider guards are preserved and unsupported SSA forms remain visibly unknown.
    void refresh_branch_guards() {
        for (auto& edge : graph_.cfg_edges) {
            if (edge.source == 0U || (edge.predicate != GlobalDfgEdgePredicate::branch_taken &&
                                     edge.predicate != GlobalDfgEdgePredicate::branch_not_taken))
                continue;
            const auto& block = graph_.blocks[static_cast<std::size_t>(edge.source - 1U)];
            if (block.instructions.empty())
                continue;
            const auto instruction_index = instruction_indices_.find(address_key(block.instructions.back()));
            if (instruction_index == instruction_indices_.end())
                continue;
            const auto& instruction = *instructions_[instruction_index->second];
            if (std::ranges::any_of(input_.explicit_successors, [&](const GlobalDfgControlSuccessor& successor) {
                    return successor.source_instruction == instruction.key.address;
                }))
                continue;
            const auto reversed_operations = block.operations | std::views::reverse;
            const auto branch = std::ranges::find_if(reversed_operations, [&](GlobalDfgId operation_id) {
                const auto position = operation_positions_.find(operation_id);
                return position != operation_positions_.end() &&
                       graph_.operations[position->second.graph_ordinal].low_pcode.opcode == PcodeOpcode::cbranch;
            });
            if (branch == std::ranges::end(reversed_operations))
                continue;
            const auto& operation = graph_.operations[operation_positions_.at(*branch).graph_ordinal];
            if (operation.inputs.size() < 2U) {
                edge.guard_expression = "unknown(malformed_branch_condition)";
                continue;
            }
            std::set<GlobalDfgId> active;
            auto expression = condition_text(operation.inputs[1], active);
            std::set<GlobalDfgId> typed_active;
            auto typed_predicate = typed_condition(operation.inputs[1], typed_active);
            if (edge.predicate == GlobalDfgEdgePredicate::branch_not_taken)
                expression = complement_condition_text(expression);
            if (typed_predicate) {
                typed_predicate->branch_condition_value = operation.inputs[1];
                if (edge.predicate == GlobalDfgEdgePredicate::branch_not_taken) {
                    // The CFG edge polarity is part of the predicate contract; keep the source comparison intact
                    // while recording the effective relation selected by this exact edge.
                    invert_typed_predicate(*typed_predicate);
                }
            }
            edge.guard_expression = std::move(expression);
            edge.typed_predicate = std::move(typed_predicate);
        }
    }

    /// Combines path predicates in deterministic order and widens cyclic or oversized alternatives.
    /// @return One shared expression spelling or unknown when the presentation budget is exceeded.
    [[nodiscard]] std::string join_guards(std::vector<std::string> guards) const {
        std::ranges::sort(guards);
        guards.erase(std::unique(guards.begin(), guards.end()), guards.end());
        if (guards.empty())
            return "unreachable";
        if (guards.size() == 1U)
            return guards.front();
        if (guards.size() > 8U)
            return "unknown(join_budget)";
        std::string joined{"("};
        for (std::size_t index = 0; index < guards.size(); ++index) {
            if (index != 0U)
                joined += " || ";
            joined += guards[index];
            if (joined.size() > 512U)
                return "unknown(guard_budget)";
        }
        joined += ")";
        return joined;
    }

    /// Propagates local CFG guards without copying caller preconditions into callee graphs.
    /// @return No value; records one bounded path condition for each machine operation.
    void build_local_guards() {
        telemetry::Span span{"global_dfg.build_local_guards", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        refresh_branch_guards();
        std::vector<std::string> block_guards(graph_.blocks.size());
        block_guards.front() = "true";
        std::vector<bool> incomplete(graph_.blocks.size(), graph_.cfg_incomplete);
        for (std::size_t pass = 0; pass < graph_.blocks.size() + 1U; ++pass) {
            bool changed = false;
            for (const auto& block : graph_.blocks) {
                if (block.id == graph_.blocks.front().id)
                    continue;
                std::vector<std::string> paths;
                bool path_incomplete = false;
                for (const auto edge_id : block.predecessors) {
                    const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                    if (edge.source == 0U)
                        continue;
                    if (!edge.destination || edge.guard_expression.starts_with("unknown")) {
                        path_incomplete = true;
                        continue;
                    }
                    const auto source_guard = block_guards[static_cast<std::size_t>(edge.source - 1U)];
                    if (source_guard.empty() || source_guard.starts_with("unknown")) {
                        path_incomplete = true;
                        continue;
                    }
                    const auto expression = edge.guard_expression == "true"
                                                ? source_guard
                                                : "(" + source_guard + " && " + edge.guard_expression + ")";
                    paths.push_back(expression);
                    path_incomplete = path_incomplete || incomplete[static_cast<std::size_t>(edge.source - 1U)];
                    path_incomplete = path_incomplete || edge.is_back_edge;
                }
                // An unresolved transfer can target any decoded block, so a block with no represented predecessor
                // remains possible under an incomplete CFG instead of being falsely certified unreachable.
                std::string candidate = paths.empty() && (path_incomplete || graph_.cfg_incomplete)
                                            ? "unknown(cfg_path)"
                                            : join_guards(paths);
                if (path_incomplete && !candidate.starts_with("unknown"))
                    candidate = "unknown(widened:" + candidate + ")";
                if (candidate != block_guards[static_cast<std::size_t>(block.id - 1U)]) {
                    block_guards[static_cast<std::size_t>(block.id - 1U)] = std::move(candidate);
                    incomplete[static_cast<std::size_t>(block.id - 1U)] = path_incomplete;
                    changed = true;
                }
            }
            if (!changed)
                break;
            // Loops can add path terms without reaching a useful fixed textual form, so the next pass widens them.
            if (pass == graph_.blocks.size())
                std::ranges::fill(block_guards, "unknown(loop_widening)");
        }

        /// Propagates typed path alternatives once in block order so large functions do not re-traverse every
        /// predecessor chain for every operation. Branch paths stay disjunctive; cycles and fan-in caps stay open.
        using TypedAlternatives = std::vector<GlobalDfgGuardAlternative>;
        using TypedSummary = std::tuple<std::shared_ptr<const TypedAlternatives>, bool, bool>;
        constexpr std::size_t maximum_typed_guard_paths = 64U;
        std::size_t typed_guard_budget_hit_block_count{};
        std::size_t typed_guard_incomplete_block_count{};
        std::size_t typed_guard_maximum_alternative_count{};
        std::size_t typed_guard_maximum_predicate_count{};
        std::vector<TypedSummary> typed_guards_by_block(graph_.blocks.size());
        std::vector<GlobalDfgId> typed_guard_order;
        typed_guard_order.reserve(graph_.blocks.size());
        std::vector<std::size_t> typed_guard_indegree(graph_.blocks.size(), 0U);
        for (const auto& edge : graph_.cfg_edges) {
            if (edge.source == 0U || edge.source > graph_.blocks.size() || !edge.destination ||
                *edge.destination == 0U || *edge.destination > graph_.blocks.size() || edge.is_back_edge)
                continue;
            ++typed_guard_indegree[static_cast<std::size_t>(*edge.destination - 1U)];
        }
        std::set<GlobalDfgId> ready_blocks;
        for (const auto& block : graph_.blocks) {
            if (typed_guard_indegree[static_cast<std::size_t>(block.id - 1U)] == 0U)
                ready_blocks.insert(block.id);
        }
        while (!ready_blocks.empty()) {
            const auto block_id = *ready_blocks.begin();
            ready_blocks.erase(ready_blocks.begin());
            typed_guard_order.push_back(block_id);
            const auto& block = graph_.blocks[static_cast<std::size_t>(block_id - 1U)];
            for (const auto edge_id : block.successors) {
                if (edge_id == 0U || edge_id > graph_.cfg_edges.size())
                    continue;
                const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                if (!edge.destination || edge.is_back_edge || *edge.destination == 0U ||
                    *edge.destination > graph_.blocks.size())
                    continue;
                auto& indegree = typed_guard_indegree[static_cast<std::size_t>(*edge.destination - 1U)];
                if (indegree > 0U && --indegree == 0U)
                    ready_blocks.insert(*edge.destination);
            }
        }
        if (typed_guard_order.size() != graph_.blocks.size()) {
            // Cycle classification is deliberately conservative: any unprocessed residue stays visibly partial.
            std::set<GlobalDfgId> ordered_blocks(typed_guard_order.begin(), typed_guard_order.end());
            for (const auto& block : graph_.blocks) {
                if (ordered_blocks.insert(block.id).second)
                    typed_guard_order.push_back(block.id);
            }
        }

        for (const auto block_id : typed_guard_order) {
            const auto& block = graph_.blocks[static_cast<std::size_t>(block_id - 1U)];
            std::vector<GlobalDfgGuardAlternative> alternatives;
            bool path_budget_hit = false;
            bool route_coverage_complete = !graph_.cfg_incomplete;
            for (const auto edge_id : block.predecessors) {
                if (alternatives.size() >= maximum_typed_guard_paths) {
                    path_budget_hit = true;
                    route_coverage_complete = false;
                    break;
                }
                if (edge_id == 0U || edge_id > graph_.cfg_edges.size()) {
                    alternatives.push_back(GlobalDfgGuardAlternative{{}, false});
                    route_coverage_complete = false;
                    continue;
                }
                const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                const auto append_edge = [&](GlobalDfgGuardAlternative alternative) {
                    if (edge.typed_predicate) {
                        alternative.atoms.push_back(GlobalDfgGuardAtom{*edge.typed_predicate, edge.id});
                    } else if (edge.guard_expression != "true") {
                        // Provider text and unsupported expressions remain readable, but are never promoted to
                        // typed facts solely because their displayed spelling looks like a comparison.
                        alternative.complete = false;
                    }
                    alternative.complete = alternative.complete && !graph_.cfg_incomplete;
                    return alternative;
                };

                if (edge.source == 0U) {
                    if (!graph_.blocks.empty() && block.id == graph_.blocks.front().id)
                        alternatives.push_back(append_edge(GlobalDfgGuardAlternative{{}, true}));
                    // The synthetic source marks the machine entry only for the first block. Builder-created
                    // synthetic edges on disconnected blocks do not make those blocks execution-reachable.
                    continue;
                }
                if (!edge.destination || edge.source > graph_.blocks.size() || edge.is_back_edge) {
                    // A cycle edge can carry a known local atom, but its loop-entry history is widened rather than
                    // recursively copied into every downstream guard context.
                    alternatives.push_back(append_edge(GlobalDfgGuardAlternative{{}, false}));
                    route_coverage_complete = false;
                    continue;
                }
                const auto& source_summary = typed_guards_by_block[static_cast<std::size_t>(edge.source - 1U)];
                const auto& source_routes = std::get<0>(source_summary);
                route_coverage_complete = route_coverage_complete && std::get<2>(source_summary);
                if (!source_routes || source_routes->empty())
                    // A predecessor with no entry-rooted path is itself unreachable, not an unknown caller path.
                    continue;
                for (const auto& source_route : *source_routes) {
                    if (alternatives.size() >= maximum_typed_guard_paths) {
                        path_budget_hit = true;
                        route_coverage_complete = false;
                        break;
                    }
                    alternatives.push_back(append_edge(source_route));
                }
            }
            if (alternatives.empty() &&
                (graph_.cfg_incomplete || block_guards[static_cast<std::size_t>(block.id - 1U)] != "unreachable")) {
                alternatives.push_back(GlobalDfgGuardAlternative{{}, false});
                route_coverage_complete = false;
            }
            if (path_budget_hit) {
                if (alternatives.size() < maximum_typed_guard_paths)
                    alternatives.push_back(GlobalDfgGuardAlternative{{}, false});
                else
                    alternatives.back().complete = false;
                route_coverage_complete = false;
            }
            const bool complete = !path_budget_hit && std::ranges::all_of(
                alternatives, [](const auto& alternative) { return alternative.complete; });
            typed_guard_maximum_alternative_count = std::max(
                typed_guard_maximum_alternative_count, alternatives.size());
            for (const auto& alternative : alternatives)
                typed_guard_maximum_predicate_count = std::max(
                    typed_guard_maximum_predicate_count, alternative.atoms.size());
            if (path_budget_hit)
                ++typed_guard_budget_hit_block_count;
            if (!complete || !route_coverage_complete)
                ++typed_guard_incomplete_block_count;
            typed_guards_by_block[static_cast<std::size_t>(block.id - 1U)] = TypedSummary{
                std::make_shared<const TypedAlternatives>(std::move(alternatives)), complete,
                route_coverage_complete};
        }

        for (const auto& operation : graph_.operations) {
            const auto expression = block_guards[static_cast<std::size_t>(operation.parent_block - 1U)];
            const auto& [typed_alternatives, typed_paths_complete, typed_route_coverage_complete] =
                typed_guards_by_block[static_cast<std::size_t>(operation.parent_block - 1U)];
            // Keep the legacy text guard confidence stable; structured-path coverage is an additive contract so
            // consumers that depend on existing guard filtering do not see new false negatives or positives.
            const bool complete = !graph_.cfg_incomplete &&
                                  !incomplete[static_cast<std::size_t>(operation.parent_block - 1U)] &&
                                  !expression.starts_with("unknown");
            graph_.operation_guards.emplace(
                operation.id,
                GlobalDfgGuardResult{expression,
                                     complete ? GlobalDfgGuardPrecision::exact_under_cfg
                                              : GlobalDfgGuardPrecision::conservative,
                                     complete, std::move(typed_alternatives), typed_paths_complete,
                                     typed_route_coverage_complete});
        }
        span.attribute("recode.global_dfg.guarded_operation_count",
                       static_cast<std::int64_t>(graph_.operation_guards.size()));
        const auto bounded_telemetry_count = [](std::size_t count) {
            return static_cast<std::int64_t>(std::min<std::size_t>(
                count, static_cast<std::size_t>(std::numeric_limits<std::int64_t>::max())));
        };
        span.attribute("recode.global_dfg.typed_guard_path_budget",
                       bounded_telemetry_count(maximum_typed_guard_paths));
        span.attribute("recode.global_dfg.typed_guard_budget_hit_block_count",
                       bounded_telemetry_count(typed_guard_budget_hit_block_count));
        span.attribute("recode.global_dfg.typed_guard_incomplete_block_count",
                       bounded_telemetry_count(typed_guard_incomplete_block_count));
        span.attribute("recode.global_dfg.typed_guard_maximum_alternative_count",
                       bounded_telemetry_count(typed_guard_maximum_alternative_count));
        span.attribute("recode.global_dfg.typed_guard_maximum_predicate_count",
                       bounded_telemetry_count(typed_guard_maximum_predicate_count));
        span.result("ok");
    }

    /// Classifies local incoming-storage consumption with a bounded may/must path-state analysis.
    /// @return No value; one explicit proof category is stored for every observed or relevant input slice.
    void build_input_summaries() {
        telemetry::Span span{"global_dfg.summarize_local_inputs", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "global_dfg", nullptr, stage_telemetry_enabled_};
        std::map<std::string, StorageLocation> tracked;
        for (const auto& operation : graph_.operations) {
            for (const auto& input : operation.low_pcode.inputs) {
                if (is_machine_storage(input))
                    tracked.emplace(storage_key(input), input);
            }
            if (operation.low_pcode.output && is_machine_storage(*operation.low_pcode.output))
                tracked.emplace(storage_key(*operation.low_pcode.output), *operation.low_pcode.output);
        }
        for (const auto& read : graph_.local_input_reads)
            tracked.emplace(storage_key(read.storage), read.storage);
        // One-byte summaries prevent a query for one register alias from inheriting a proof about adjacent bytes.
        // The bound keeps malformed or unusual giant varnodes from turning a local summary into an unbounded loop.
        constexpr std::uint32_t maximum_tracked_range_bytes = 256U;
        std::vector<StorageLocation> tracked_ranges;
        tracked_ranges.reserve(tracked.size());
        for (const auto& [key, storage] : tracked) {
            static_cast<void>(key);
            tracked_ranges.push_back(storage);
        }
        for (const auto& storage : tracked_ranges) {
            if (storage.size == 0U || storage.size > maximum_tracked_range_bytes ||
                storage.offset + storage.size < storage.offset)
                continue;
            for (std::uint32_t byte = 0U; byte < storage.size; ++byte) {
                const StorageLocation slice{storage.space, storage.offset + byte, 1U};
                tracked.emplace(storage_key(slice), slice);
            }
        }
        for (const auto& [key, storage] : tracked) {
            if (storage.size == 0U || storage.size > maximum_tracked_range_bytes ||
                storage.offset + storage.size < storage.offset) {
                graph_.input_summaries.push_back(GlobalDfgInputSummary{storage, GlobalDfgProofState::unknown});
                continue;
            }
            std::vector<std::set<std::uint8_t>> incoming(graph_.blocks.size());
            std::vector<std::set<std::uint8_t>> outgoing(graph_.blocks.size());
            // State 1 is live/unread, 2 is consumed, 4 is overwritten, and 8 is opaque-call uncertainty.
            incoming.front().insert(1U);
            bool changed = true;
            std::size_t passes = 0U;
            while (changed && passes <= graph_.blocks.size() * 4U + 4U) {
                changed = false;
                ++passes;
                for (const auto& block : graph_.blocks) {
                    std::set<std::uint8_t> states;
                    if (block.id == graph_.blocks.front().id)
                        states.insert(1U);
                    for (const auto edge_id : block.predecessors) {
                        const auto& edge = graph_.cfg_edges[static_cast<std::size_t>(edge_id - 1U)];
                        if (edge.source != 0U) {
                            const auto& edge_states = outgoing[static_cast<std::size_t>(edge.source - 1U)];
                            states.insert(edge_states.begin(), edge_states.end());
                        }
                    }
                    if (states.empty())
                        continue;
                    for (const auto operation_id : block.operations) {
                        const auto& operation = graph_.operations[operation_positions_.at(operation_id).graph_ordinal];
                        const bool reads = std::ranges::any_of(graph_.local_input_reads, [&](const auto& read) {
                            return read.operation == operation_id &&
                                   storage_slices_overlap(read.storage, storage);
                        });
                        const bool writes = operation.low_pcode.output &&
                                            storage_slice_contains(*operation.low_pcode.output, storage);
                        std::set<std::uint8_t> next_states;
                        for (const auto state : states) {
                            // Reads happen before writes in one Low P-code operation, so a read/modify/write
                            // consumes the old entry even though its output replaces the same storage afterward.
                            const auto after_read = state == 1U && reads ? std::uint8_t{2U} : state;
                            const auto after_write = after_read == 1U && writes ? std::uint8_t{4U} : after_read;
                            next_states.insert(after_write);
                        }
                        const auto call_effects = effect_values_by_operation_.find(operation_id);
                        const bool call_may_write_slice = call_effects != effect_values_by_operation_.end() &&
                            std::ranges::any_of(call_effects->second, [&](const auto& effect) {
                                const auto effect_value = value_indices_.find(effect.second);
                                return effect_value != value_indices_.end() &&
                                       graph_.values[effect_value->second].storage &&
                                       storage_slices_overlap(*graph_.values[effect_value->second].storage, storage);
                            });
                        if (call_may_write_slice) {
                            // Copy the finite state set before widening call effects; inserting while iterating
                            // a std::set would invalidate the range's intended transfer snapshot. An opaque call
                            // may consume the entry, preserve it for later use, or overwrite it, so no exact local
                            // entry-use claim may pass across this barrier.
                            const auto states_before_call = next_states;
                            for (const auto state : states_before_call) {
                                if (state == 1U) {
                                    next_states.insert(4U);
                                    next_states.insert(8U);
                                }
                            }
                        }
                        states = std::move(next_states);
                    }
                    auto& prior_in = incoming[static_cast<std::size_t>(block.id - 1U)];
                    auto& prior_out = outgoing[static_cast<std::size_t>(block.id - 1U)];
                    if (prior_in != states) {
                        prior_in = states;
                        changed = true;
                    }
                    if (prior_out != states) {
                        prior_out = std::move(states);
                        changed = true;
                    }
                }
            }
            bool every_exit_reads = !graph_.cfg_incomplete && passes <= graph_.blocks.size() * 4U + 4U;
            bool saw_exit = false;
            for (const auto& block : graph_.blocks) {
                if (!block.successors.empty())
                    continue;
                const auto& states = outgoing[static_cast<std::size_t>(block.id - 1U)];
                // Unreachable terminal blocks are not execution exits and must not weaken a reachable proof.
                if (states.empty())
                    continue;
                saw_exit = true;
                if (states.contains(1U) || states.contains(4U) || states.contains(8U))
                    every_exit_reads = false;
            }
            bool saw_cycle = false;
            for (const auto& edge : graph_.cfg_edges) {
                if (!edge.is_back_edge || edge.source == 0U)
                    continue;
                const auto& cycle_states = outgoing[static_cast<std::size_t>(edge.source - 1U)];
                if (cycle_states.empty())
                    continue;
                saw_cycle = true;
                // A back edge that can carry unread or overwritten entry bits admits an infinite execution that
                // never consumes them, even when every finite return path does.
                if (cycle_states.contains(1U) || cycle_states.contains(4U) || cycle_states.contains(8U))
                    every_exit_reads = false;
            }
            const bool has_reachable_read = std::ranges::any_of(outgoing, [](const auto& states) {
                return states.contains(2U);
            });
            const bool has_opaque_call_uncertainty = std::ranges::any_of(outgoing, [](const auto& states) {
                return states.contains(8U);
            });
            GlobalDfgProofState state = GlobalDfgProofState::proven_no;
            if (graph_.cfg_incomplete || (!saw_exit && !saw_cycle))
                state = GlobalDfgProofState::unknown;
            else if (has_reachable_read)
                state = every_exit_reads ? GlobalDfgProofState::must : GlobalDfgProofState::may;
            else if (has_opaque_call_uncertainty)
                state = GlobalDfgProofState::unknown;
            graph_.input_summaries.push_back(GlobalDfgInputSummary{storage, state});
        }
        span.attribute("recode.global_dfg.input_summary_count",
                       static_cast<std::int64_t>(graph_.input_summaries.size()));
        span.result("ok");
    }

    /// Immutable function facts borrowed while the graph is built.
    const GlobalDfgFunctionInput& input_;
    /// Closed no-return callees from the owning service's currently published program view.
    const std::unordered_set<std::string>& known_no_return_entry_keys_;
    /// Entry keys newly proven no-return in the graph publication being staged.
    const std::unordered_set<std::string>& added_no_return_entry_keys_;
    /// Entry keys whose no-return proof is removed by the graph publication being staged.
    const std::unordered_set<std::string>& removed_no_return_entry_keys_;
    /// Enables detail spans/logs only when an enclosing service has not already aggregated this graph build.
    bool stage_telemetry_enabled_;
    /// Mutable graph under construction, moved out only after every index is complete.
    GlobalDfgLocalGraph graph_;
    /// In-scope machine instructions sorted by code address.
    std::vector<const Instruction*> instructions_;
    /// Canonical address-to-instruction index for local target and provenance lookup.
    std::map<std::string, std::size_t> instruction_indices_;
    /// Basic block assigned to every sorted instruction.
    std::vector<GlobalDfgId> instruction_blocks_;
    /// Operation IDs mapped to block ordinals and graph-wide array positions.
    std::unordered_map<GlobalDfgId, OperationPosition> operation_positions_;
    /// Value IDs mapped to deterministic vector offsets.
    std::unordered_map<GlobalDfgId, std::size_t> value_indices_;
    /// Sparse local entries materialized only after an actual input use reaches them.
    std::unordered_map<std::string, GlobalDfgId> entry_values_;
    /// Interned constants keyed by their exact space, bit pattern, and width.
    std::unordered_map<std::string, GlobalDfgId> constant_values_;
    /// Explicit unknowns for undefined unique or native bookkeeping values.
    std::unordered_map<std::string, GlobalDfgId> unknown_values_;
    /// PHI nodes keyed by block and storage slice so recursive loops terminate.
    std::unordered_map<std::string, GlobalDfgId> phi_values_;
    /// Architecture-defined wide views reserved before recursively resolving their preserved prior bits.
    std::unordered_map<std::string, GlobalDfgId> register_composition_values_;
    /// Post-call abstract definitions indexed by call operation and demanded storage key.
    std::unordered_map<GlobalDfgId, std::unordered_map<std::string, GlobalDfgId>> effect_values_by_operation_;
    /// Monotonic identity source for local operations and their value namespace.
    GlobalDfgId next_value_id_{1U};
    /// Monotonic identity source for edge occurrences, including the virtual entry edge.
    GlobalDfgId next_edge_id_{1U};
};

} // namespace recode::services::global_dfg::detail

export namespace recode::services::global_dfg {

/// Builds one independent Low P-code function graph using the service's canonical local semantics.
/// @param input Function metadata, decoded instruction flow, and raw Low P-code machine facts.
/// @param known_no_return_entry_keys Closed installed callee entries that suppress exact constant CALL or CALLIND normal returns.
/// @param added_no_return_entry_keys Entries newly proven no-return for the current publication.
/// @param removed_no_return_entry_keys Entries whose no-return proof was removed for the current publication.
/// @param enable_stage_telemetry False when a batch-level span aggregates per-function graph construction work.
/// @return Immutable-ready portable local graph or a typed input/build diagnostic.
[[nodiscard]] recode::core::Result<recode::core::contracts::GlobalDfgLocalGraph>
build_global_dfg_local_graph(
    const recode::core::contracts::GlobalDfgFunctionInput& input,
    const std::unordered_set<std::string>& known_no_return_entry_keys = {},
    const std::unordered_set<std::string>& added_no_return_entry_keys = {},
    const std::unordered_set<std::string>& removed_no_return_entry_keys = {}, bool enable_stage_telemetry = true) {
    return recode::services::global_dfg::detail::LocalGraphBuilder{
        input, known_no_return_entry_keys, added_no_return_entry_keys, removed_no_return_entry_keys,
        enable_stage_telemetry}.run();
}

} // namespace recode::services::global_dfg
