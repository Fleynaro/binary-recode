// Module purpose: This module defines the durable, value-only contract for whole-program semantic recovery over
// Global DFG. It separates exact bit identity, object views, type evidence, contextual field observations, and tags
// client hypotheses, and tags so downstream binary-lifting clients can query one compact model without retaining
// source graph pointers.
export module recode.core.contracts.class_recovery;

import std;
export import recode.core.contracts.semantic_table;
export import recode.core.contracts.semantic_virtual_table_metadata;
export import recode.core.contracts.semantic_shared_profile;
export import recode.core.contracts.semantic_function_manifest;
export import recode.core.contracts.semantic_function_manifest_table;
export import recode.core.contracts.semantic_program_data_record_table;
export import recode.core.contracts.semantic_program_data_manifest;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.storage_location;
import recode.core.contracts.global_dfg;

export namespace recode::core::contracts {

/// Classifies a durable source node while keeping operation and value identifier spaces distinct.
enum class SemanticNodeKind : std::uint8_t {
    /// A graph value, including a constant occurrence or an SSA result.
    value,
    /// A canonical Low P-code operation.
    operation,
    /// A shared absolute-memory vertex that has no local function owner.
    global_memory,
    /// A demand-created function input port resolved symbolically without a local Global DFG value node.
    /// Its synthetic identity is a semantic-model endpoint, never a fabricated Global DFG node ID.
    implicit_entry_port,
};

/// Reports whether a node is a semantic value endpoint, including symbolic function-entry ports.
[[nodiscard]] constexpr bool is_semantic_value_node_kind(SemanticNodeKind kind) noexcept {
    return kind == SemanticNodeKind::value || kind == SemanticNodeKind::implicit_entry_port;
}

/// States which source coordinates a durable anchor depends on and whether it survives process relocation.
/// Classifies a semantic relation without collapsing unrelated analysis meanings into one equivalence relation.
enum class SemanticRelationKind : std::uint8_t {
    /// Selected source and destination bits are proven equal under the attached range map.
    exact_bits,
    /// Source bits influence a computed result without implying bit equality.
    computed_dependency,
    /// Two contextual references denote one runtime object under their shared lifetime proof.
    same_object,
    /// Two references may denote overlapping runtime storage.
    may_alias,
    /// One reference denotes a byte-relative subobject or adjusted view of another.
    subobject,
    /// One pointer value may refer to an abstract object or region.
    points_to,
    /// Two interpretation occurrences have a justified equal source-type constraint.
    same_type,
    /// Two interpretations are compatible without proving nominal type equality.
    compatible_type,
    /// A semantic tag is propagated according to an explicit policy.
    semantic_tag,
    /// One concrete caller-side value supplies a callee entry under this static callsite.
    call_argument,
    /// One callee-side value reaches a caller's continuation under this static callsite.
    call_return,
    /// One exact incoming CFG edge supplies an alternative PHI operand.
    phi_alternative,
    /// One memory operation reads or writes the represented value bits.
    memory_value,
    /// One address expression selects an offset or affine subobject of another value.
    address_expression,
    /// Two distinct machine values represent one quantity under an approved update policy.
    semantic_quantity,
    /// A registered context value is supplied later to an explicitly modeled asynchronous callback.
    external_callback_capture,
    /// An opaque dispatch event is supplied to the callback selected by an explicit environment relation.
    external_callback_event,
    /// One stored type alternative is assignable to a loaded slot value without claiming it is the same runtime value.
    type_assignability,
};

/// Names the bit-level transformation carried by one semantic dependency edge.
enum class SemanticTransformationKind : std::uint8_t {
    /// No detailed transformation contract is available for this relation.
    unspecified,
    /// Source and destination bits are identical over the selected ranges.
    exact_identity,
    /// The operation selects a source interval and preserves its bit contents.
    extraction,
    /// The operation places source bits into a larger destination value.
    composition,
    /// The operation inverts selected source bits.
    inversion,
    /// The operation replicates a source sign bit into destination bits.
    sign_extension,
    /// The operation fills destination bits with known zeroes.
    zero_extension,
    /// The operation supplies destination bits from known constants or architecture-defined fill.
    constant_fill,
    /// The operation constrains destination bits through a bitwise mask or selector.
    mask,
    /// The operation computes destination bits from source payload rather than copying them.
    computed,
    /// A memory LOAD supplies value bits from an address-selected region.
    memory_load,
    /// A memory STORE writes value bits to an address-selected region.
    memory_store,
    /// A matched call boundary transfers argument bits into a callee entry.
    call_argument,
    /// A matched call boundary transfers a callee result into the caller continuation.
    call_return,
    /// A CFG merge selects one incoming value under its associated edge guard.
    phi_alternative,
    /// An arithmetic expression computes an address or subobject displacement.
    address_calculation,
    /// Available graph facts do not support a sound bit mapping.
    unresolved,
};

/// States how strongly one machine-grounded or derived fact is supported.
enum class SemanticEvidenceStrength : std::uint8_t {
    /// The relation holds on every represented execution in a closed modeled context.
    must,
    /// At least one represented execution may establish the relation.
    may,
    /// The relation is a supported interpretation that is not yet proven.
    hypothesis,
    /// Available machine facts cannot decide the relation.
    unknown,
};

/// Describes one stable graph-node identity without using a graph pointer or process-local revision.
struct StableGlobalDfgNodeRef final {
    /// Stable digest of the function identity, independent of graph allocation and process lifetime.
    std::string function_anchor;
    /// Full content digest that rejects provenance after the function body or graph schema changes.
    std::string function_content_id;
    /// Node category that prevents equal numeric value and operation IDs from colliding.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Local node identity within the content-qualified function graph.
    GlobalDfgId local_id{};
    /// Absolute range for a shared memory vertex; absent for function-local nodes.
    std::optional<GlobalDfgGlobalMemoryLocation> global_memory;
    /// Canonical node digest used to rebind the node after local IDs change; empty only for legacy snapshots.
    std::string node_anchor;

    /// Compares the complete durable identity, including node category and content generation.
    friend bool operator==(const StableGlobalDfgNodeRef&, const StableGlobalDfgNodeRef&) = default;
};

/// Maps one loaded module instance to its content identity so code addresses can be interpreted as module RVAs.
struct SemanticModuleImageMapping final {
    /// Stable identity of this module instance across load-base changes, distinct when identical content is mapped twice.
    std::string module_identity;
    /// Stable content identity supplied by the image provider; the load base is deliberately not part of it.
    std::string image_content_id;
    /// Address-space-qualified load base supplied by the image provider for this model generation.
    Address load_base;
    /// Mapped image size in bytes; the covered address interval is half-open from load_base.
    std::uint64_t image_size{};

    /// Compares the complete source mapping, including its generation-specific load address.
    friend bool operator==(const SemanticModuleImageMapping&, const SemanticModuleImageMapping&) = default;
};

/// Maps one digest-only machine-code range back to the current image or an explicit absolute-address fallback.
struct SemanticSourceBodyRange final {
    /// Address of the first exact-byte instruction in the current loaded image generation.
    Address absolute_start;
    /// Stable mapped-module identity when this range is fully covered by a source image mapping.
    std::optional<std::string> module_identity;
    /// Relative byte offset within module_identity; absent when the provider did not map this range.
    std::optional<std::uint64_t> module_relative_start;
    /// Number of exact instruction bytes represented without filling gaps.
    std::uint64_t size_bytes{};
    /// Number of complete instruction encodings contributing to content_id.
    std::uint64_t instruction_count{};
    /// Digest of the instruction encodings and their normalized source coordinates.
    std::string content_id;
    /// Whether the range identity uses module-relative coordinates or depends on its absolute address.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};

    /// Compares exact source range provenance and its relocation stability.
    friend bool operator==(const SemanticSourceBodyRange&, const SemanticSourceBodyRange&) = default;
};

/// View over one compact source-body range whose text is either table-owned or copied into `owned_text`.
/// @invariants Contiguous text views are valid until table mutation/destruction; page-backed text views retain the
///             selected text bytes independently of cache eviction through `owned_text`.
struct SemanticSourceBodyRangeView final {
    /// Address-space label associated with the absolute machine-code range.
    std::string_view address_space;
    /// Absolute byte offset of the range's first exact instruction.
    std::uint64_t absolute_start{};
    /// Optional provider-established loaded-module identity.
    std::string_view module_identity;
    /// Optional RVA within `module_identity`.
    std::optional<std::uint64_t> module_relative_start;
    /// Number of contiguous exact instruction bytes represented by this range.
    std::uint64_t size_bytes{};
    /// Number of exact instruction encodings contributing to this range digest.
    std::uint64_t instruction_count{};
    /// Digest label for the normalized exact-byte range.
    std::string_view content_id;
    /// Whether the range identity is module-relative or absolute-address dependent.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};
    /// Whether a module identity was explicitly present, including a present empty label.
    bool has_module_identity{};
    /// Owns selected text bytes when this view was read from an evictable page-backed arena.
    std::shared_ptr<const std::vector<char>> owned_text;

    /// Materializes the owning compatibility value without retaining table-backed text.
    /// @return Independent source-body range with owned address-space and digest strings.
    [[nodiscard]] SemanticSourceBodyRange to_value() const {
        SemanticSourceBodyRange value;
        value.absolute_start = recode::core::Address{
            recode::core::AddressSpaceId{std::string{address_space}}, absolute_start};
        if (has_module_identity)
            value.module_identity = std::string{module_identity};
        value.module_relative_start = module_relative_start;
        value.size_bytes = size_bytes;
        value.instruction_count = instruction_count;
        value.content_id = std::string{content_id};
        value.stability = stability;
        return value;
    }
};

/// Stores per-function exact-byte ranges as fixed rows and one flat text arena.
/// The table removes a nested vector and per-string allocations from every function manifest while keeping source
/// range facts available after the source graph and its decoded instruction bodies have been evicted. Fixed rows and
/// the shared text arena can use bounded page backing; a page-backed view copies only its selected range text so it
/// never retains an evictable cache frame.
export class SemanticSourceBodyRangeTable final {
private:
    /// Fixed function-to-range membership row using generation-local 32-bit coordinates.
    struct FunctionSegment final {
        /// First range row owned by this function.
        std::uint32_t range_offset{};
        /// Number of ranges owned by this function.
        std::uint32_t range_count{};
    };

    /// Fixed range row; all optional strings and address-space names refer to `text_bytes_`.
    struct RangeRow final {
        /// Absolute start address in the function's address space.
        std::uint64_t absolute_start{};
        /// Module-relative range start when the provider mapped this source range.
        std::uint64_t module_relative_start{};
        /// Exact contiguous machine-byte extent represented by the range.
        std::uint64_t size_bytes{};
        /// Number of exact instruction encodings represented by the range digest.
        std::uint64_t instruction_count{};
        /// Start and length of the address-space label in the shared text arena.
        std::uint32_t address_space_offset{};
        std::uint32_t address_space_size{};
        /// Start and length of the optional mapped-module label in the shared text arena.
        std::uint32_t module_identity_offset{};
        std::uint32_t module_identity_size{};
        /// Start and length of the range digest label in the shared text arena.
        std::uint32_t content_id_offset{};
        std::uint32_t content_id_size{};
        /// Bit 0 means module identity is present; bit 1 means module-relative start is present.
        std::uint8_t presence_flags{};
        /// Stable-identity classification stored in the fixed row.
        SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};
    };

    /// A compact range row is safe to copy into the service-owned spill mapping as-is.
    static_assert(std::is_trivially_copyable_v<FunctionSegment>);
    static_assert(std::is_trivially_copyable_v<RangeRow>);

public:
    /// Returns how many function membership rows were appended to this generation.
    /// @return Number of functions represented, including functions with no exact-byte ranges.
    [[nodiscard]] std::size_t function_count() const noexcept { return functions_.size(); }

    /// Returns how many exact-byte ranges are stored for one function.
    /// @param function_index Dense function-manifest ordinal.
    /// @return Range count for the selected function.
    /// @errors Throws `std::out_of_range` when the function ordinal is absent and `std::runtime_error` when a
    ///         bounded page provider cannot read the membership row.
    [[nodiscard]] std::size_t range_count(std::size_t function_index) const {
        if (function_index >= functions_.size())
            throw std::out_of_range{"Semantic source-body function index is out of range"};
        const auto function = functions_.read(function_index);
        if (!function)
            throw std::runtime_error{"A semantic source-body function row could not be read: " +
                                     function.error().message};
        return function->range_count;
    }

    /// Returns the total number of compact source-range rows.
    /// @return Dense range-row count across all functions.
    [[nodiscard]] std::size_t size() const noexcept { return ranges_.size(); }

    /// Reports whether this table has no function rows, ranges, or shared text.
    /// @return True only for a completely empty generation.
    [[nodiscard]] bool empty() const noexcept {
        return functions_.empty() && ranges_.empty() && text_bytes_.empty();
    }

    /// Returns the exact logical compact payload size independent of vector spare capacity.
    /// @return Fixed membership/range rows plus shared text bytes.
    [[nodiscard]] std::uint64_t payload_bytes() const noexcept {
        return static_cast<std::uint64_t>(functions_.size()) * sizeof(FunctionSegment) +
               static_cast<std::uint64_t>(ranges_.size()) * sizeof(RangeRow) + text_bytes_.size();
    }

    /// Reports whether all nonempty source-range segments are externally backed.
    /// @return True when this generation has no resident range, membership, or text segment.
    [[nodiscard]] bool is_backed() const noexcept {
        return (functions_.empty() || functions_.is_backed()) && (ranges_.empty() || ranges_.is_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Reports whether every nonempty source-range segment uses bounded page backing.
    /// @return True when all present fixed rows and shared text bytes are pageable.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return (functions_.empty() || functions_.is_paged_backed()) &&
               (ranges_.empty() || ranges_.is_paged_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_paged_backed()) && is_backed();
    }

    /// Returns exact fixed-row and text bytes owned by a spill mapping.
    /// @return Backed bytes, excluding the mapping header and alignment padding.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return segment_bytes(true);
    }

    /// Returns resident row and text capacity without counting mapped storage as heap memory.
    /// @return Resident byte capacity of all three segments.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        return segment_bytes(false);
    }

    /// Reads one table-backed range without allocating its text fields.
    /// @param function_index Dense function-manifest ordinal.
    /// @param range_index Range ordinal within the selected function.
    /// @return View whose strings remain valid until table mutation/destruction for contiguous storage and survive
    ///         page eviction for page-backed storage.
    /// @errors Throws `std::out_of_range` for a missing function or range, `std::logic_error` for malformed rows,
    ///         and `std::runtime_error` when a bounded page provider cannot read a fixed row.
    [[nodiscard]] SemanticSourceBodyRangeView view(std::size_t function_index, std::size_t range_index) const {
        if (function_index >= functions_.size())
            throw std::out_of_range{"Semantic source-body function index is out of range"};
        const auto function_result = functions_.read(function_index);
        if (!function_result)
            throw std::runtime_error{"A semantic source-body function row could not be read: " +
                                     function_result.error().message};
        const auto& function = *function_result;
        if (range_index >= function.range_count)
            throw std::out_of_range{"Semantic source-body range index is out of range"};
        const auto row_index = static_cast<std::size_t>(function.range_offset) + range_index;
        if (row_index >= ranges_.size())
            throw std::logic_error{"Semantic source-body function range escapes the fixed row table"};
        const auto row_result = ranges_.read(row_index);
        if (!row_result)
            throw std::runtime_error{"A semantic source-body range row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        constexpr std::uint8_t module_identity_flag{1U << 0U};
        constexpr std::uint8_t module_relative_flag{1U << 1U};
        if ((row.presence_flags & ~(module_identity_flag | module_relative_flag)) != 0U ||
            (row.presence_flags & module_relative_flag) != 0U &&
                (row.presence_flags & module_identity_flag) == 0U ||
            std::to_underlying(row.stability) >
                std::to_underlying(SemanticIdentityStability::absolute_fallback))
            throw std::logic_error{"Semantic source-body range has invalid flags or stability"};
        validate_text_range(row.address_space_offset, row.address_space_size);
        validate_text_range(row.module_identity_offset, row.module_identity_size);
        validate_text_range(row.content_id_offset, row.content_id_size);
        const bool has_module_identity = (row.presence_flags & module_identity_flag) != 0U;
        const auto module_relative_start = (row.presence_flags & module_relative_flag) != 0U
            ? std::optional<std::uint64_t>{row.module_relative_start} : std::nullopt;
        if (!text_bytes_.is_paged_backed()) {
            return SemanticSourceBodyRangeView{
                text_range(row.address_space_offset, row.address_space_size), row.absolute_start,
                text_range(row.module_identity_offset, row.module_identity_size), module_relative_start,
                row.size_bytes, row.instruction_count, text_range(row.content_id_offset, row.content_id_size),
                row.stability, has_module_identity};
        }

        const auto address_space_end = static_cast<std::uint64_t>(row.address_space_offset) +
            row.address_space_size;
        const auto module_begin = has_module_identity
            ? static_cast<std::uint64_t>(row.module_identity_offset) : address_space_end;
        const auto module_end = module_begin + (has_module_identity ? row.module_identity_size : 0U);
        const auto content_end = static_cast<std::uint64_t>(row.content_id_offset) + row.content_id_size;
        if (module_begin != address_space_end || module_end != row.content_id_offset ||
            content_end < row.address_space_offset ||
            content_end - row.address_space_offset > std::numeric_limits<std::size_t>::max())
            throw std::logic_error{"Semantic source-body text fields are not a contiguous range bundle"};
        const auto text_begin = static_cast<std::size_t>(row.address_space_offset);
        const auto text_size = static_cast<std::size_t>(content_end - row.address_space_offset);
        auto selected_text = text_bytes_.read_range(text_begin, text_size);
        if (!selected_text)
            throw std::runtime_error{"A page-backed source-body text bundle could not be read: " +
                                     selected_text.error().message};
        auto text_owner = std::make_shared<std::vector<char>>(std::move(*selected_text));
        const auto selected_view = [&](std::uint32_t offset, std::uint32_t size) -> std::string_view {
            if (size == 0U)
                return {};
            const auto relative_offset = static_cast<std::uint64_t>(offset) - text_begin;
            if (relative_offset > text_owner->size() || size > text_owner->size() - relative_offset)
                throw std::logic_error{"Semantic source-body text field escapes its copied range bundle"};
            return {text_owner->data() + static_cast<std::size_t>(relative_offset), size};
        };
        SemanticSourceBodyRangeView result{
            selected_view(row.address_space_offset, row.address_space_size), row.absolute_start,
            selected_view(row.module_identity_offset, row.module_identity_size), module_relative_start,
            row.size_bytes, row.instruction_count, selected_view(row.content_id_offset, row.content_id_size),
            row.stability, has_module_identity};
        result.owned_text = std::move(text_owner);
        return result;
    }

    /// Materializes one independent range for compatibility clients that need ownership.
    /// @param function_index Dense function-manifest ordinal.
    /// @param range_index Range ordinal within the selected function.
    /// @return Owning source-range value with copied text fields.
    [[nodiscard]] SemanticSourceBodyRange get(std::size_t function_index, std::size_t range_index) const {
        return view(function_index, range_index).to_value();
    }

    /// Appends the exact-byte ranges belonging to the next function manifest.
    /// @param ranges Exact source ranges in canonical address order.
    /// @return No value; one function segment and its range rows are appended atomically with respect to validation.
    /// @errors Throws `std::length_error` when any table coordinate exceeds the persisted 32-bit format.
    void append_function(std::span<const SemanticSourceBodyRange> ranges) {
        const auto range_base = checked_count(ranges_.size());
        const auto text_base = checked_count(text_bytes_.size());
        ensure_count(range_base, ranges.size());
        std::size_t text_additional{};
        for (const auto& range : ranges) {
            add_text_size(text_additional, range.absolute_start.space.name().size());
            if (range.module_identity)
                add_text_size(text_additional, range.module_identity->size());
            add_text_size(text_additional, range.content_id.size());
        }
        ensure_count(text_base, text_additional);
        ensure_count(checked_count(functions_.size()), 1U);
        functions_.reserve_for_append(1U);
        ranges_.reserve_for_append(ranges.size());
        text_bytes_.reserve_for_append(text_additional);

        constexpr std::uint8_t module_identity_flag{1U << 0U};
        constexpr std::uint8_t module_relative_flag{1U << 1U};
        for (const auto& range : ranges) {
            RangeRow row;
            row.absolute_start = range.absolute_start.offset;
            row.size_bytes = range.size_bytes;
            row.instruction_count = range.instruction_count;
            const auto address_space = range.absolute_start.space.name();
            const auto [space_offset, space_size] = append_text(address_space);
            row.address_space_offset = space_offset;
            row.address_space_size = space_size;
            if (range.module_identity) {
                const auto [module_offset, module_size] = append_text(*range.module_identity);
                row.module_identity_offset = module_offset;
                row.module_identity_size = module_size;
                row.presence_flags |= module_identity_flag;
            }
            if (range.module_relative_start) {
                row.module_relative_start = *range.module_relative_start;
                row.presence_flags |= module_relative_flag;
            }
            const auto [content_offset, content_size] = append_text(range.content_id);
            row.content_id_offset = content_offset;
            row.content_id_size = content_size;
            row.stability = range.stability;
            ranges_.push_back(row);
        }
        functions_.push_back(FunctionSegment{range_base, checked_count(ranges.size())});
    }

    /// Appends another decoded function batch and rebases all range and text coordinates.
    /// @param source Temporary batch whose function segments and source ranges are transferred or copied.
    /// @return No value; destination functions remain before the appended batch.
    /// @sideeffects Clears a resident source table after copying; externally backed source rows remain immutable.
    void append_from(SemanticSourceBodyRangeTable& source) {
        if (this == &source || source.function_count() == 0U)
            return;
        if (function_count() == 0U && functions_.empty() && ranges_.empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto range_base = checked_count(ranges_.size());
        const auto text_base = checked_count(text_bytes_.size());
        ensure_count(range_base, source.ranges_.size());
        ensure_count(text_base, source.text_bytes_.size());
        functions_.reserve_for_append(source.functions_.size());
        ranges_.reserve_for_append(source.ranges_.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        for (const auto& source_row : source.functions_) {
            auto row = source_row;
            if (row.range_offset > std::numeric_limits<std::uint32_t>::max() - range_base)
                throw std::length_error{"Semantic source-body function range offset exceeds compact coordinates"};
            row.range_offset += range_base;
            functions_.push_back(row);
        }
        for (const auto& source_row : source.ranges_) {
            auto row = source_row;
            rebase_text_offset(row.address_space_offset, text_base);
            rebase_text_offset(row.module_identity_offset, text_base);
            rebase_text_offset(row.content_id_offset, text_base);
            ranges_.push_back(row);
        }
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        if (!source.is_backed())
            source.clear();
    }

    /// Clears every compact source-range segment and releases any shared mapping owner.
    /// @return No value; the table represents zero function manifests.
    void clear() noexcept {
        functions_.clear();
        ranges_.clear();
        text_bytes_.clear();
    }

    /// Releases resident capacity from empty segments after a whole-model projection drops them.
    /// @return No value; nonempty row and text segments are unaffected.
    void release_empty_resident_capacity() noexcept {
        functions_.release_empty_resident_capacity();
        ranges_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Exposes fixed function-to-range membership rows to the shared spill transaction.
    /// @return Immutable function-segment rows.
    [[nodiscard]] const SemanticRowTable<FunctionSegment>& function_segment() const noexcept { return functions_; }
    /// Exposes mutable function membership rows so the spill transaction can attach its immutable backing owner.
    /// @return Mutable function-segment table; callers may only use the row-table backing operations.
    [[nodiscard]] SemanticRowTable<FunctionSegment>& function_segment() noexcept { return functions_; }

    /// Exposes compact exact-byte range rows to the shared spill transaction.
    /// @return Immutable range rows.
    [[nodiscard]] const SemanticRowTable<RangeRow>& range_segment() const noexcept { return ranges_; }
    /// Exposes mutable range rows so the spill transaction can attach its immutable backing owner.
    /// @return Mutable compact range-row table.
    [[nodiscard]] SemanticRowTable<RangeRow>& range_segment() noexcept { return ranges_; }

    /// Exposes the shared address-space/module/digest arena to the shared spill transaction.
    /// @return Immutable text bytes.
    [[nodiscard]] const SemanticRowTable<char>& text_segment() const noexcept { return text_bytes_; }
    /// Exposes mutable text bytes so the spill transaction can attach its immutable backing owner.
    /// @return Mutable shared text table.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

private:
    /// Converts a table count into a checked persisted coordinate.
    /// @param count Row or text byte count.
    /// @return Exact 32-bit coordinate.
    /// @errors Throws `std::length_error` when the count exceeds the compact representation.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic source-body range table exceeds compact coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Ensures an append does not overflow the table's 32-bit coordinate space.
    /// @param base Existing count before append.
    /// @param additional Number of rows or bytes to append.
    /// @return No value; invalid extents throw before table mutation.
    /// @errors Throws `std::length_error` when the combined extent is not representable.
    static void ensure_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Semantic source-body range payload exceeds compact coordinates"};
    }

    /// Accumulates variable text size before any table segment is changed.
    /// @param total Current aggregate text extent.
    /// @param additional Next string byte length.
    /// @return No value; arithmetic and compact-format overflow are rejected.
    static void add_text_size(std::size_t& total, std::size_t additional) {
        if (additional > std::numeric_limits<std::size_t>::max() - total)
            throw std::length_error{"Semantic source-body text size overflows host coordinates"};
        total += additional;
    }

    /// Appends one text component and returns its shared-arena coordinates.
    /// @param text UTF-8 component retained by a range row.
    /// @return Exact start and length in the shared byte arena.
    [[nodiscard]] std::pair<std::uint32_t, std::uint32_t> append_text(std::string_view text) {
        const auto offset = checked_count(text_bytes_.size());
        const auto size = checked_count(text.size());
        text_bytes_.append_range(text.begin(), text.end());
        return {offset, size};
    }

    /// Returns a checked string view from the shared text arena.
    /// @param offset First byte in the arena.
    /// @param size Exact byte count.
    /// @return Bounded view into generation-owned text.
    /// @errors Throws `std::logic_error` when the row refers outside the arena.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t size) const {
        validate_text_range(offset, size);
        if (size == 0U)
            return {};
        return {text_bytes_.data() + offset, size};
    }

    /// Validates one range against the shared text arena without requesting a contiguous pointer.
    /// @param offset First byte in the arena.
    /// @param size Exact byte count.
    /// @return No value; malformed row coordinates throw before any text is exposed.
    static void validate_text_range(std::uint32_t offset, std::uint32_t size, std::size_t arena_size) {
        if (offset > arena_size || size > arena_size - offset)
            throw std::logic_error{"Semantic source-body range text escapes its shared arena"};
    }

    /// Validates one range against this table's shared text arena.
    /// @param offset First byte in the arena.
    /// @param size Exact byte count.
    /// @return No value; malformed row coordinates throw before any text is exposed.
    void validate_text_range(std::uint32_t offset, std::uint32_t size) const {
        validate_text_range(offset, size, text_bytes_.size());
    }

    /// Rebases a source text reference into the destination table during decoded-batch append.
    /// @param offset Source-relative text coordinate updated in place.
    /// @param base Destination's previous text length.
    /// @return No value; overflow is rejected before the row is appended.
    static void rebase_text_offset(std::uint32_t& offset, std::uint32_t base) {
        if (offset > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Semantic source-body text reference exceeds compact coordinates"};
        offset += base;
    }

    /// Sums exact resident or externally backed capacity across all three segments.
    /// @param backing True to count mapped bytes; false to count vector capacity.
    /// @return Saturated total byte count.
    [[nodiscard]] std::uint64_t segment_bytes(bool backing) const noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        std::uint64_t total{};
        const auto add = [&](std::uint64_t bytes) {
            total = bytes > maximum - total ? maximum : total + bytes;
        };
        const auto add_rows = [&]<typename Row>(const SemanticRowTable<Row>& table) {
            if (backing) {
                add(static_cast<std::uint64_t>(table.backed_bytes()));
            } else if (table.capacity() <= maximum / sizeof(Row)) {
                add(static_cast<std::uint64_t>(table.capacity()) * sizeof(Row));
            } else {
                add(maximum);
            }
        };
        add_rows(functions_);
        add_rows(ranges_);
        add_rows(text_bytes_);
        return total;
    }

    /// Per-function half-open ranges into `ranges_`.
    SemanticRowTable<FunctionSegment> functions_;
    /// Fixed range coordinates and string-arena references.
    SemanticRowTable<RangeRow> ranges_;
    /// Address-space, optional module, and digest bytes shared by every range row.
    SemanticRowTable<char> text_bytes_;
};

/// Records target and image-set identities that the source provider actually knows for this analysis input.
struct SemanticProgramSourceManifest final {
    /// Canonical target/lifter architecture identity, absent when the provider cannot establish the target.
    std::optional<std::string> target_architecture_identity;
    /// Content identity of the complete mapped image set, absent when only individual module IDs are available.
    std::optional<std::string> image_set_content_id;
    /// True only when the provider enumerated every module belonging to this source image set.
    bool module_mapping_is_complete{};
    /// Canonically ordered module mappings; load bases describe this generation and are excluded from content IDs.
    std::vector<SemanticModuleImageMapping> modules;

    /// Compares all supplied source facts while preserving the distinction between absent and unknown values.
    friend bool operator==(const SemanticProgramSourceManifest&, const SemanticProgramSourceManifest&) = default;
};

/// Validates bounded module/address-space identities, non-overlapping ranges, and nonempty exhaustive-inventory
/// attestations.
/// @param manifest Source image facts supplied to a semantic-model build or loaded from a snapshot.
/// @return True when optional identities and every module mapping are valid, deterministically ordered, and any
///         complete-inventory claim has at least one declared module.
inline bool semantic_program_source_manifest_is_valid(const SemanticProgramSourceManifest& manifest) {
    constexpr std::size_t maximum_module_count = 4096U;
    constexpr std::size_t maximum_identity_bytes = 256U;
    if ((manifest.target_architecture_identity &&
         (manifest.target_architecture_identity->empty() ||
          manifest.target_architecture_identity->size() > maximum_identity_bytes)) ||
        (manifest.image_set_content_id &&
         (manifest.image_set_content_id->empty() || manifest.image_set_content_id->size() > maximum_identity_bytes)) ||
        manifest.modules.size() > maximum_module_count ||
        (manifest.module_mapping_is_complete && manifest.modules.empty()))
        return false;

    std::set<std::string, std::less<>> module_identities;
    std::optional<std::tuple<std::string, std::uint64_t, std::string>> previous_key;
    std::optional<std::pair<std::string, std::uint64_t>> previous_end;
    for (const auto& module : manifest.modules) {
        const auto& space = module.load_base.space.name();
        if (module.module_identity.empty() || module.module_identity.size() > maximum_identity_bytes ||
            module.image_content_id.empty() || module.image_content_id.size() > maximum_identity_bytes ||
            space.empty() || space.size() > maximum_identity_bytes || module.image_size == 0U ||
            module.load_base.offset > std::numeric_limits<std::uint64_t>::max() - module.image_size)
            return false;

        // Reject oversized names before copying them into the sort key or uniqueness set.
        const auto key = std::tuple{space, module.load_base.offset, module.module_identity};
        if ((previous_key && *previous_key >= key) || !module_identities.insert(module.module_identity).second)
            return false;

        // Sorted half-open ranges allow an adjacent comparison to reject overlap without quadratic work.
        if (previous_end && previous_end->first == space && previous_end->second > module.load_base.offset)
            return false;
        previous_key = key;
        previous_end = std::pair{space, module.load_base.offset + module.image_size};
    }
    return true;
}

/// Finds the unique source module whose mapped range contains one exact code address.
/// @param manifest Canonically validated module mappings for the current program image.
/// @param address Address-space-qualified function entry or operation address.
/// @return Matching module mapping, or null when the source manifest has no mapping for this address.
inline const SemanticModuleImageMapping* semantic_module_for_address(
    const SemanticProgramSourceManifest& manifest, const Address& address) {
    // A validated source manifest is ordered by address space and load base, so find the last image base
    // not greater than this address. This keeps repeated provenance mapping logarithmic in module count.
    const auto address_space = address.space.name();
    std::size_t first{};
    std::size_t last = manifest.modules.size();
    while (first < last) {
        const auto middle = first + (last - first) / 2U;
        const auto& base = manifest.modules[middle].load_base;
        const auto base_space = base.space.name();
        if (base_space < address_space || (base_space == address_space && base.offset <= address.offset))
            first = middle + 1U;
        else
            last = middle;
    }
    if (first == 0U)
        return nullptr;
    const auto& module = manifest.modules[first - 1U];
    if (module.load_base.space != address.space || address.offset < module.load_base.offset)
        return nullptr;
    const auto relative = address.offset - module.load_base.offset;
    return relative < module.image_size ? &module : nullptr;
}

/// Finds the unique source module that contains every byte in one nonempty half-open range.
/// @param manifest Canonically validated module mappings for one semantic-model generation.
/// @param start Address of the first byte in the candidate range.
/// @param size_bytes Number of bytes that must fit inside the same module mapping.
/// @return The containing module, or null when the range crosses or misses every mapped image.
inline const SemanticModuleImageMapping* semantic_module_for_range(
    const SemanticProgramSourceManifest& manifest, const Address& start, std::uint64_t size_bytes) {
    if (size_bytes == 0U)
        return nullptr;
    const auto* module = semantic_module_for_address(manifest, start);
    if (!module)
        return nullptr;
    const auto relative = start.offset - module->load_base.offset;
    return relative <= module->image_size && size_bytes <= module->image_size - relative ? module : nullptr;
}

/// Validates the bounded digest vocabulary used by derived source-data rows.
/// @param value Persisted digest text to check.
/// @param prefix Exact digest category and version required for this row.
/// @return True only when prefix is followed by exactly one lowercase SHA-256 hexadecimal value.
inline bool semantic_digest_label_is_valid(std::string_view value, std::string_view prefix) {
    if (!value.starts_with(prefix) || value.size() != prefix.size() + 64U)
        return false;
    return std::ranges::all_of(value.substr(prefix.size()), [](char character) {
        return (character >= '0' && character <= '9') || (character >= 'a' && character <= 'f');
    });
}

/// Validates derived machine-data provenance and its agreement with the source module map.
/// @param data Digest-only machine data and relocation facts loaded from or staged for the semantic model.
/// @param source_manifest Canonical module mappings used to map exact ranges and expected image extents.
/// @return True for a consistent legacy-empty manifest or a fully canonical current data inventory.
inline bool semantic_program_data_manifest_is_valid(
    const SemanticProgramDataManifest& data, const SemanticProgramSourceManifest& source_manifest) {
    constexpr std::size_t maximum_machine_data_rows = 1'000'000U;
    constexpr std::size_t maximum_module_count = 4096U;
    // Schema migrations deliberately preserve a distinct empty representation until current snapshots carry a source
    // inventory; accepting a half-populated version-zero object would make missing provenance look authoritative.
    if (data.global_dfg_content_id.empty())
        return data.manifest_version == 0U && data.snapshot_version == 0U && data.content_id.empty() &&
               data.relocation_normalized_content_id.empty() && !data.derived_image_set_content_id &&
               data.mapped_byte_count == 0U &&
               data.regions.empty() && data.relocations.empty() && data.modules.empty() &&
               !data.all_modules_fully_covered;

    // The Global DFG identity versions, row budgets, and module count are the compatibility boundary for durable data.
    if ((data.manifest_version != 1U && data.manifest_version != 2U && data.manifest_version != 3U) ||
        !(semantic_digest_label_is_valid(data.global_dfg_content_id, "gdf-machine-data-inventory-sha256-v2-") ||
          semantic_digest_label_is_valid(data.global_dfg_content_id, "gdf-machine-data-inventory-sha256-v3-")) ||
        !semantic_digest_label_is_valid(data.content_id, "psm-source-data-exact-sha256-v1-") ||
        !semantic_digest_label_is_valid(data.relocation_normalized_content_id,
                                        "psm-source-data-normalized-sha256-v1-") ||
        (data.manifest_version < 3U && data.derived_image_set_content_id) ||
        (data.derived_image_set_content_id &&
         !semantic_digest_label_is_valid(*data.derived_image_set_content_id,
                                         "psm-derived-image-set-sha256-v2-")) ||
        data.regions.size() > maximum_machine_data_rows || data.relocations.size() > maximum_machine_data_rows ||
        data.modules.size() != source_manifest.modules.size() || data.modules.size() > maximum_module_count)
        return false;

    using RegionKey = std::tuple<std::uint32_t, std::string, std::uint64_t, std::string, std::uint64_t>;
    const auto region_key = [](const SemanticMachineDataRegionIdentity& region) -> RegionKey {
        return {region.module_identity ? 0U : 1U, region.module_identity.value_or(std::string{}),
                region.module_relative_start.value_or(0U), region.absolute_start.space.name(),
                region.absolute_start.offset};
    };
    std::unordered_map<std::string_view, std::size_t> module_index_by_identity;
    module_index_by_identity.reserve(source_manifest.modules.size());
    for (std::size_t index = 0U; index < source_manifest.modules.size(); ++index)
        module_index_by_identity.emplace(source_manifest.modules[index].module_identity, index);
    std::vector<std::uint64_t> region_covered_bytes(source_manifest.modules.size());
    std::vector<std::uint64_t> region_counts(source_manifest.modules.size());
    std::vector<std::uint64_t> expected_next_rvas(source_manifest.modules.size());
    std::vector<bool> region_coverage_contiguous(source_manifest.modules.size(), true);
    std::vector<std::uint64_t> relocation_counts(source_manifest.modules.size());
    std::vector<bool> module_relative_identities(source_manifest.modules.size(), true);
    std::uint64_t byte_count{};
    std::optional<RegionKey> previous_region_key;
    struct AbsoluteRegionExtent final {
        std::uint64_t address_space_key{};
        std::uint64_t start{};
        std::uint64_t size{};
    };
    std::vector<AbsoluteRegionExtent> absolute_regions;
    absolute_regions.reserve(data.regions.size());
    for (const auto& region : data.regions) {
        const auto key = region_key(region);
        // Reject malformed extents and unstable row ordering before using any range arithmetic or module lookup.
        if (region.absolute_start.space.name().empty() || region.size_bytes == 0U ||
            region.absolute_start.offset > std::numeric_limits<std::uint64_t>::max() - region.size_bytes ||
            !semantic_digest_label_is_valid(region.content_id, "gdf-machine-data-region-sha256-v1-") ||
            !semantic_digest_label_is_valid(region.relocation_normalized_content_id,
                                             "gdf-machine-data-region-relocation-normalized-sha256-v1-") ||
            (previous_region_key && *previous_region_key >= key) ||
            region.size_bytes > std::numeric_limits<std::uint64_t>::max() - byte_count)
            return false;
        const auto* module = semantic_module_for_range(source_manifest, region.absolute_start, region.size_bytes);
        // A row is canonical only when its entire byte range fits one module and its RVA exactly matches that map;
        // ranges that cross mapping boundaries must remain explicit absolute fallbacks.
        if ((module && (region.module_identity != module->module_identity || !region.module_relative_start ||
                        *region.module_relative_start != region.absolute_start.offset - module->load_base.offset ||
                        region.stability != SemanticIdentityStability::canonical)) ||
            (!module && (region.module_identity || region.module_relative_start ||
                         region.stability != SemanticIdentityStability::absolute_fallback)))
            return false;
        if (region.module_identity) {
            const auto module_index = module_index_by_identity.find(*region.module_identity);
            if (module_index == module_index_by_identity.end())
                return false;
            const auto index = module_index->second;
            if (region.size_bytes > std::numeric_limits<std::uint64_t>::max() - region_covered_bytes[index] ||
                region_counts[index] == std::numeric_limits<std::uint64_t>::max())
                return false;
            region_covered_bytes[index] += region.size_bytes;
            ++region_counts[index];
            if (!region.module_relative_start || *region.module_relative_start != expected_next_rvas[index]) {
                region_coverage_contiguous[index] = false;
            } else if (region.size_bytes > std::numeric_limits<std::uint64_t>::max() - expected_next_rvas[index]) {
                return false;
            } else {
                expected_next_rvas[index] += region.size_bytes;
            }
        }
        byte_count += region.size_bytes;
        previous_region_key = key;
        const auto compact_row = data.regions.row_segment().read(absolute_regions.size());
        if (!compact_row)
            return false;
        absolute_regions.push_back({compact_row->absolute_start.address_space.offset,
                                    region.absolute_start.offset, region.size_bytes});
    }
    std::ranges::sort(absolute_regions, [](const auto& left, const auto& right) {
        return std::tuple{left.address_space_key, left.start} <
               std::tuple{right.address_space_key, right.start};
    });
    for (std::size_t index = 1U; index < absolute_regions.size(); ++index) {
        const auto& previous = absolute_regions[index - 1U];
        const auto& current = absolute_regions[index];
        // Canonical RVA order alone cannot detect overlap between a mapped row and an absolute fallback row.
        if (previous.address_space_key == current.address_space_key &&
            previous.start + previous.size > current.start)
            return false;
    }
    if (byte_count != data.mapped_byte_count)
        return false;

    using RelocationKey = std::tuple<std::uint32_t, std::string, std::uint64_t, std::string, std::uint64_t,
                                     std::uint8_t>;
    const auto relocation_key = [](const SemanticMachineDataRelocationIdentity& relocation) -> RelocationKey {
        return {relocation.place_module_identity ? 0U : 1U, relocation.place_module_identity.value_or(std::string{}),
                relocation.place_module_relative.value_or(0U), relocation.absolute_place.space.name(),
                relocation.absolute_place.offset, relocation.width_bytes};
    };
    std::optional<RelocationKey> previous_relocation_key;
    for (const auto& relocation : data.relocations) {
        const auto key = relocation_key(relocation);
        // Keep the loader expression bounded and stable before checking place/target mapping metadata.
        if (relocation.absolute_place.space.name().empty() || relocation.width_bytes == 0U ||
            relocation.width_bytes > 16U ||
            relocation.absolute_place.offset >
                std::numeric_limits<std::uint64_t>::max() - relocation.width_bytes ||
            std::to_underlying(relocation.kind) > std::to_underlying(GlobalDfgRelocationKind::unknown) ||
            (relocation.kind != GlobalDfgRelocationKind::unknown && !relocation.absolute_target) ||
            (previous_relocation_key && *previous_relocation_key >= key))
            return false;
        const auto* place_module =
            semantic_module_for_range(source_manifest, relocation.absolute_place, relocation.width_bytes);
        // Relocation places are mapped only when their complete encoded span belongs to one source image.
        if ((place_module && (relocation.place_module_identity != place_module->module_identity ||
                              !relocation.place_module_relative ||
                              *relocation.place_module_relative !=
                                  relocation.absolute_place.offset - place_module->load_base.offset)) ||
            (!place_module && (relocation.place_module_identity || relocation.place_module_relative)))
            return false;
        if (relocation.absolute_target) {
            const auto* target_module = semantic_module_for_address(source_manifest, *relocation.absolute_target);
            // The target's RVA is supplementary; retain the current address whenever no source mapping owns it.
            if ((target_module && (relocation.target_module_identity != target_module->module_identity ||
                                   !relocation.target_module_relative ||
                                   *relocation.target_module_relative !=
                                       relocation.absolute_target->offset - target_module->load_base.offset)) ||
                (!target_module && (relocation.target_module_identity || relocation.target_module_relative)))
                return false;
        } else if (relocation.target_module_identity || relocation.target_module_relative) {
            return false;
        }
        if (relocation.place_module_identity) {
            const auto module_index = module_index_by_identity.find(*relocation.place_module_identity);
            if (module_index == module_index_by_identity.end())
                return false;
            const auto index = module_index->second;
            if (relocation_counts[index] == std::numeric_limits<std::uint64_t>::max())
                return false;
            ++relocation_counts[index];
            if (data.manifest_version == 1U) {
                if (relocation.absolute_target && !relocation.target_module_identity)
                    module_relative_identities[index] = false;
            } else if (relocation.kind == GlobalDfgRelocationKind::unknown || !relocation.absolute_target ||
                       !relocation.target_module_identity) {
                module_relative_identities[index] = false;
            }
        }
        previous_relocation_key = key;
    }

    if (data.modules.size() != source_manifest.modules.size())
        return false;
    std::uint64_t complete_module_count{};
    for (std::size_t module_index = 0; module_index < data.modules.size(); ++module_index) {
        const auto& module = data.modules[module_index];
        const auto& expected = source_manifest.modules[module_index];
        if (module.module_identity != expected.module_identity || module.image_size != expected.image_size)
            return false;
        const bool complete_coverage = region_coverage_contiguous[module_index] &&
                                       expected_next_rvas[module_index] == module.image_size;
        const bool module_relative_identity = module_relative_identities[module_index];
        const bool has_relocatable_module_digest =
            complete_coverage && (data.manifest_version == 1U || module_relative_identity);
        // Persisted coverage claims are derived facts and must agree with this reconstruction from exact ranges.
        if (module.covered_byte_count != region_covered_bytes[module_index] ||
            module.region_count != region_counts[module_index] ||
            module.relocation_count != relocation_counts[module_index] ||
            module.complete_image_coverage != complete_coverage ||
            module.relocation_normalized_content_id.has_value() != has_relocatable_module_digest ||
            module.identity_is_module_relative != module_relative_identity ||
            (module.relocation_normalized_content_id &&
             !semantic_digest_label_is_valid(*module.relocation_normalized_content_id,
                                             "psm-derived-module-image-sha256-v1-")))
            return false;
        if (complete_coverage)
            ++complete_module_count;
    }
    const bool all_modules_covered = !data.modules.empty() && complete_module_count == data.modules.size();
    if (data.all_modules_fully_covered != all_modules_covered)
        return false;
    if (data.manifest_version < 3U)
        return !data.derived_image_set_content_id;

    const bool stable_complete_image_set = source_manifest.module_mapping_is_complete &&
        source_manifest.target_architecture_identity && all_modules_covered &&
        std::ranges::all_of(data.modules, [](const SemanticModuleDataIdentity& module) {
            return module.identity_is_module_relative && module.relocation_normalized_content_id.has_value();
        });
    return data.derived_image_set_content_id.has_value() == stable_complete_image_set;
}

/// Hashes exact storage identity for process-local profile interning; hash equality is always followed by value equality.
[[nodiscard]] inline std::size_t semantic_profile_hash_storage(
    const recode::core::StorageLocation& storage) noexcept {
    auto seed = std::hash<std::string_view>{}(storage.space.name());
    seed ^= std::hash<std::uint64_t>{}(storage.offset) + 0x9e3779b9U + (seed << 6U) + (seed >> 2U);
    seed ^= std::hash<std::uint32_t>{}(storage.size) + 0x9e3779b9U + (seed << 6U) + (seed >> 2U);
    return seed;
}

/// Hashes every ABI convention field so the interner can find equal profiles without quadratic scans.
/// The hash is only an in-process bucket selector; equality remains the final correctness check.
struct SemanticAbiCallingConventionProfileHash final {
    /// Computes a process-local hash over the complete ABI interpretation.
    /// @param profile Exact language-resolved register and stack convention.
    /// @return Hash key for a bounded interner lookup.
    [[nodiscard]] std::size_t operator()(const recode::core::AbiCallingConventionProfile& profile) const noexcept {
        auto seed = std::hash<std::string_view>{}(profile.id);
        const auto add = [&]<typename Value>(const Value& value) {
            seed ^= std::hash<Value>{}(value) + 0x9e3779b9U + (seed << 6U) + (seed >> 2U);
        };
        const auto add_storage = [&](const recode::core::StorageLocation& storage) {
            add(semantic_profile_hash_storage(storage));
        };
        add(std::string_view{profile.compiler_spec_id});
        add(static_cast<std::uint64_t>(profile.argument_register_slots.size()));
        for (const auto& slot : profile.argument_register_slots) {
            add(slot.ordinal);
            add(std::to_underlying(slot.value_class));
            add_storage(slot.storage);
        }
        add(static_cast<std::uint64_t>(profile.return_register_slots.size()));
        for (const auto& slot : profile.return_register_slots) {
            add(slot.ordinal);
            add(std::to_underlying(slot.value_class));
            add_storage(slot.storage);
        }
        add(static_cast<std::uint64_t>(profile.callee_preserved_registers.size()));
        for (const auto& storage : profile.callee_preserved_registers)
            add_storage(storage);
        add(profile.shadow_space_bytes);
        add(profile.first_stack_argument_offset_from_entry_sp);
        add(profile.stack_argument_alignment);
        add(profile.variadic_float_register_mirror);
        return seed;
    }
};

/// Hashes every machine effect so only identical preservation and register-write contracts share storage.
struct SemanticMachineEffectProfileHash final {
    /// Computes a process-local hash over the complete machine-effect interpretation.
    /// @param profile Exact graph-level stack, preservation, and register-alias facts.
    /// @return Hash key for a bounded interner lookup.
    [[nodiscard]] std::size_t operator()(const GlobalDfgMachineEffectProfile& profile) const noexcept {
        auto seed = std::hash<std::string_view>{}(profile.id);
        const auto add = [&]<typename Value>(const Value& value) {
            seed ^= std::hash<Value>{}(value) + 0x9e3779b9U + (seed << 6U) + (seed >> 2U);
        };
        const auto add_storage = [&](const recode::core::StorageLocation& storage) {
            add(semantic_profile_hash_storage(storage));
        };
        add(profile.return_address_size.has_value());
        if (profile.return_address_size)
            add(*profile.return_address_size);
        add(profile.stack_pointer.has_value());
        if (profile.stack_pointer)
            add_storage(*profile.stack_pointer);
        add(static_cast<std::uint64_t>(profile.preserved_storage.size()));
        for (const auto& storage : profile.preserved_storage)
            add_storage(storage);
        add(static_cast<std::uint64_t>(profile.volatile_storage.size()));
        for (const auto& storage : profile.volatile_storage)
            add_storage(storage);
        add(static_cast<std::uint64_t>(profile.register_write_rules.size()));
        for (const auto& rule : profile.register_write_rules) {
            add_storage(rule.written_storage);
            add_storage(rule.full_storage);
            add(std::to_underlying(rule.mode));
        }
        add(profile.convention_is_established);
        return seed;
    }
};

/// Estimates the owned ABI-profile capacity retained by the bounded handoff interner.
/// @param profile Exact ABI register map whose shared candidate storage is measured.
/// @return Saturated bytes for the profile object, vector capacities, and owned identity strings.
[[nodiscard]] inline std::size_t semantic_profile_capacity_bytes(
    const recode::core::AbiCallingConventionProfile& profile) noexcept {
    auto total = sizeof(profile);
    const auto add = [&](std::size_t amount) {
        total = amount > std::numeric_limits<std::size_t>::max() - total
            ? std::numeric_limits<std::size_t>::max() : total + amount;
    };
    const auto add_string = [&](const std::string& value) { add(value.capacity()); };
    const auto add_storage = [&](const recode::core::StorageLocation& storage) {
        add_string(storage.space.name());
    };
    const auto add_slots = [&](const auto& slots) {
        if (slots.capacity() > std::numeric_limits<std::size_t>::max() / sizeof(typename std::decay_t<decltype(slots)>::value_type))
            add(std::numeric_limits<std::size_t>::max());
        else
            add(slots.capacity() * sizeof(typename std::decay_t<decltype(slots)>::value_type));
        for (const auto& slot : slots)
            add_storage(slot.storage);
    };
    add_string(profile.id);
    add_string(profile.compiler_spec_id);
    add_slots(profile.argument_register_slots);
    add_slots(profile.return_register_slots);
    if (profile.callee_preserved_registers.capacity() >
        std::numeric_limits<std::size_t>::max() / sizeof(recode::core::StorageLocation))
        add(std::numeric_limits<std::size_t>::max());
    else
        add(profile.callee_preserved_registers.capacity() * sizeof(recode::core::StorageLocation));
    for (const auto& storage : profile.callee_preserved_registers)
        add_storage(storage);
    return total;
}

/// Estimates the owned machine-effect profile capacity retained by the bounded handoff interner.
/// @param profile Exact stack and register-effect contract whose shared candidate storage is measured.
/// @return Saturated bytes for the profile object, vector capacities, and owned identity strings.
[[nodiscard]] inline std::size_t semantic_profile_capacity_bytes(
    const GlobalDfgMachineEffectProfile& profile) noexcept {
    auto total = sizeof(profile);
    const auto add = [&](std::size_t amount) {
        total = amount > std::numeric_limits<std::size_t>::max() - total
            ? std::numeric_limits<std::size_t>::max() : total + amount;
    };
    const auto add_storage = [&](const recode::core::StorageLocation& storage) {
        add(storage.space.name().capacity());
    };
    const auto add_storage_vector = [&](const auto& values) {
        using Value = typename std::decay_t<decltype(values)>::value_type;
        if (values.capacity() > std::numeric_limits<std::size_t>::max() / sizeof(Value))
            add(std::numeric_limits<std::size_t>::max());
        else
            add(values.capacity() * sizeof(Value));
        for (const auto& value : values) {
            if constexpr (std::is_same_v<Value, recode::core::StorageLocation>) {
                add_storage(value);
            } else {
                add_storage(value.written_storage);
                add_storage(value.full_storage);
            }
        }
    };
    add(profile.id.capacity());
    if (profile.stack_pointer)
        add_storage(*profile.stack_pointer);
    add_storage_vector(profile.preserved_storage);
    add_storage_vector(profile.volatile_storage);
    add_storage_vector(profile.register_write_rules);
    return total;
}

/// Interns equal immutable profiles while retaining semantic equality as the collision check.
/// Manifest tables serialize profile payloads instead of retaining their shared pointers, so this bounded interner
/// owns candidates until release. Each profile family retains at most 4 MiB of estimated payload and 256 entries;
/// further unique values skip this optional optimization. An unusually large exact-hash collision bucket is also
/// bypassed after 64 comparisons, bounding retained payload memory and adversarial equality work.
/// @tparam Profile Value type with exact equality.
/// @tparam Hash Complete content hash used only to select candidates.
template <typename Profile, typename Hash>
class SemanticProfileInterner final {
public:
    /// Maximum estimated profile payload capacity retained by one profile-family interner.
    static constexpr std::size_t maximum_retained_profile_capacity_bytes{4U * 1024U * 1024U};
    /// Maximum canonical profile candidates retained by one profile-family interner.
    static constexpr std::size_t maximum_retained_profile_count{256U};

    /// Profile ownership plus whether an existing exact value was reused.
    struct Result final {
        /// Shared profile payload retained by this bounded interner and the current manifest handoff.
        std::shared_ptr<Profile> value;
        /// True when exact equality matched an earlier profile.
        bool reused{};
    };

    /// Reuses an existing equal profile or moves the value into a new shared allocation.
    /// @param profile Exact value being attached to a function manifest.
    /// @return Shared value reference and whether the profile was deduplicated.
    [[nodiscard]] Result intern(Profile profile, std::size_t estimated_capacity_bytes = sizeof(Profile)) {
        constexpr std::size_t maximum_collision_candidates{64U};
        const auto fingerprint = Hash{}(profile);
        const auto [begin, end] = profiles_by_hash_.equal_range(fingerprint);
        std::size_t compared_candidates{};
        for (auto candidate = begin; candidate != end; ++candidate) {
            if (++compared_candidates > maximum_collision_candidates) {
                ++collision_bucket_bypass_count_;
                break;
            }
            const auto& existing = candidate->second;
            if (*existing == profile) {
                ++reused_profile_count_;
                return Result{existing, true};
            }
        }
        auto value = std::make_shared<Profile>(std::move(profile));
        if (compared_candidates <= maximum_collision_candidates) {
            if (retained_profile_count_ < maximum_retained_profile_count &&
                estimated_capacity_bytes <= maximum_retained_profile_capacity_bytes -
                    std::min(retained_profile_capacity_bytes_, maximum_retained_profile_capacity_bytes)) {
                profiles_by_hash_.emplace(fingerprint, value);
                ++retained_profile_count_;
                retained_profile_capacity_bytes_ += estimated_capacity_bytes;
            } else {
                ++retention_capacity_bypass_count_;
            }
        }
        ++unique_profile_count_;
        return Result{std::move(value), false};
    }

    /// Reports distinct shared profile payloads created by this interner.
    [[nodiscard]] std::uint64_t unique_profile_count() const noexcept {
        return unique_profile_count_;
    }

    /// Reports profiles that reused an earlier equal payload.
    [[nodiscard]] std::uint64_t reused_profile_count() const noexcept {
        return reused_profile_count_;
    }

    /// Reports hash buckets whose equality search was capped and bypassed.
    [[nodiscard]] std::uint64_t collision_bucket_bypass_count() const noexcept {
        return collision_bucket_bypass_count_;
    }

    /// Reports unique profiles skipped after the bounded strong-candidate pool filled.
    [[nodiscard]] std::uint64_t retention_capacity_bypass_count() const noexcept {
        return retention_capacity_bypass_count_;
    }

    /// Reports profile payloads held strongly by this interner.
    [[nodiscard]] std::size_t retained_profile_count() const noexcept {
        return retained_profile_count_;
    }

    /// Reports the bounded estimated payload capacity currently held by canonical candidates.
    [[nodiscard]] std::size_t retained_profile_capacity_bytes() const noexcept {
        return retained_profile_capacity_bytes_;
    }

    /// Releases bounded process-local hash nodes after manifest payloads have been serialized.
    void release_index() noexcept {
        decltype(profiles_by_hash_){}.swap(profiles_by_hash_);
        retained_profile_count_ = 0U;
        retained_profile_capacity_bytes_ = 0U;
    }

private:
    /// Strong candidates remain comparable across serialized manifest writes within the fixed profile cap.
    std::unordered_multimap<std::size_t, std::shared_ptr<Profile>> profiles_by_hash_;
    /// Number of bounded canonical payload owners retained in the hash index.
    std::size_t retained_profile_count_{};
    /// Estimated profile payload capacity retained by the index, bounded to four MiB.
    std::size_t retained_profile_capacity_bytes_{};
    /// Aggregate diagnostics survive hash-index release for build spans.
    std::uint64_t unique_profile_count_{};
    std::uint64_t reused_profile_count_{};
    std::uint64_t collision_bucket_bypass_count_{};
    std::uint64_t retention_capacity_bypass_count_{};
};

/// Names one half-open bit interval in a source value or physical memory container.
struct SemanticBitRange final {
    /// Inclusive least-significant-bit offset of the first selected bit.
    std::uint32_t begin_bit{};
    /// Exclusive bit offset immediately after the selected range.
    std::uint32_t end_bit{};

    /// Compares the exact selected interval.
    friend bool operator==(const SemanticBitRange&, const SemanticBitRange&) = default;
};

/// Maps one half-open value-bit interval to the physical bit interval that stores those bits.
struct SemanticBitRangeMapping final {
    /// Selected range in the logical SSA value carried by the field observation.
    SemanticBitRange value_bits;
    /// Corresponding range relative to the physical memory access container.
    SemanticBitRange memory_bits;

    /// Orders mappings by logical source position so scatter ranges have deterministic persistence and rendering.
    bool operator<(const SemanticBitRangeMapping& right) const {
        return std::tie(value_bits.begin_bit, value_bits.end_bit,
                        memory_bits.begin_bit, memory_bits.end_bit) <
               std::tie(right.value_bits.begin_bit, right.value_bits.end_bit,
                        right.memory_bits.begin_bit, right.memory_bits.end_bit);
    }

    /// Compares both coordinate spaces to preserve the exact value-to-memory relation.
    friend bool operator==(const SemanticBitRangeMapping&, const SemanticBitRangeMapping&) = default;
};

/// Maps one reaching STORE value interval to the physical memory-container bits supplied by that value.
struct SemanticMemoryValueBitMapping final {
    /// Bit interval in the SSA value consumed by the reaching STORE.
    SemanticBitRange source_value_bits;
    /// Corresponding address-container bit interval at the later memory access.
    SemanticBitRange memory_bits;

    /// Compares the exact source and memory coordinate pair, including identity mappings.
    friend bool operator==(const SemanticMemoryValueBitMapping&, const SemanticMemoryValueBitMapping&) = default;
};

/// Binds one source graph node to dense model relations and an optional selected bit range.
struct SemanticOccurrence final {
    /// Index into the model's deduplicated function manifest.
    std::uint32_t function_index{};
    /// Category of the local graph identity.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Local node ID, interpreted only with function_index and kind.
    GlobalDfgId local_id{};
    /// Exact-value group ID, or UINT32_MAX when the node is not a value occurrence.
    std::uint32_t exact_value_group{std::numeric_limits<std::uint32_t>::max()};
    /// Semantic-domain ID for policy-approved quantity propagation, or UINT32_MAX when unassigned.
    std::uint32_t semantic_domain{std::numeric_limits<std::uint32_t>::max()};
};
static_assert(std::is_trivially_copyable_v<SemanticOccurrence>);

/// Exact storage input represented symbolically when a caller graph has no local entry-value node.
/// This row deliberately does not claim that Global DFG contains a node for the input port.
struct SemanticImplicitEntryPortFact final {
    /// Dense semantic occurrence identifying this function's demand-created input port.
    std::uint32_t occurrence_index{};
    /// Index into ProgramSemanticModel::implicit_entry_port_address_spaces.
    std::uint32_t address_space_index{};
    /// Byte offset of the exact register, stack, or other storage slice requested by the callee input.
    std::uint64_t storage_offset{};
    /// Exact byte width of the symbolic input slice.
    std::uint64_t storage_size{};

    /// Compares the durable port and its exact machine storage range.
    friend bool operator==(const SemanticImplicitEntryPortFact&, const SemanticImplicitEntryPortFact&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticImplicitEntryPortFact>);

/// Stores each symbolic input-port address-space name as a fixed range into a flat UTF-8 arena.
/// The range and text segments can be attached to the same bounded page store as the owning port rows.
export struct SemanticImplicitEntryPortAddressSpaceCodec final {
    /// Fixed-width row used by the semantic table and immutable fact-page store.
    using storage_row_type = SemanticProgramDataTextSpan;

    /// Copies one canonical name into the shared text arena and returns its durable coordinates.
    [[nodiscard]] static storage_row_type encode(const std::string& value,
                                                  SemanticProgramDataStringArena& text) {
        // The caller owns an already deduplicated address-space dictionary, so a second hash index would retain
        // another copy of each name without improving any lookup.
        return text.store(value, false);
    }

    /// Materializes one name as an owning value so no string view refers into an evictable page.
    [[nodiscard]] static std::string decode(const storage_row_type& row,
                                            const SemanticProgramDataStringArena& text) {
        return text.read(row);
    }

    /// Releases the builder string after its exact bytes have been copied into the flat arena.
    static void release_source_payload(std::string& value) noexcept { std::string{}.swap(value); }
};

/// Page-readable dictionary of address-space names referenced by symbolic function-entry port facts.
export using SemanticImplicitEntryPortAddressSpaceTable =
    SemanticProgramDataRecordTable<std::string, SemanticImplicitEntryPortAddressSpaceCodec>;

/// Provides sorted source-node lookup without copying function digests into each occurrence row.
struct SemanticNodeIndexEntry final {
    /// Index into the model's deduplicated function manifest.
    std::uint32_t function_index{};
    /// Category that separates operation and value ID namespaces.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Local graph ID resolved by this index row.
    GlobalDfgId local_id{};
    /// Occurrence row returned for this stable function/content/node tuple.
    std::uint32_t occurrence_index{};
    /// Versioned digest of the canonical operation/value identity, absent in migrated legacy snapshots.
    std::string stable_anchor;
    /// Compact node-specific descriptor; owner function and node kind are reconstructed for digest validation.
    std::string canonical_identity;
    /// Whether the canonical material avoided graph-local identity fallbacks.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};
    /// Exact-value group ID, or UINT32_MAX when this occurrence has no exact-value membership.
    std::uint32_t exact_value_group{std::numeric_limits<std::uint32_t>::max()};
    /// Semantic-domain ID, or UINT32_MAX when no approved quantity domain contains this occurrence.
    std::uint32_t semantic_domain{std::numeric_limits<std::uint32_t>::max()};
};

/// Fixed row for the sorted durable node directory; variable identity bytes live in a shared flat arena.
struct SemanticNodeIndexRow final {
    /// Function-manifest row that owns this graph node.
    std::uint32_t function_index{};
    /// Distinguishes the operation and SSA-value local ID spaces.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Stability classification for the persisted digest.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};
    /// Graph-local identity, qualified by the function content generation and kind.
    GlobalDfgId local_id{};
    /// Dense occurrence row represented by this node identity.
    std::uint32_t occurrence_index{};
    /// First byte of the stable digest label in the shared identity-text arena.
    std::uint64_t stable_anchor_offset{};
    /// Number of stable digest label bytes in the shared identity-text arena.
    std::uint32_t stable_anchor_size{};
    /// First byte of the canonical collision-verification material in the shared identity-text arena.
    std::uint64_t canonical_identity_offset{};
    /// Number of canonical collision-verification bytes in the shared identity-text arena.
    std::uint32_t canonical_identity_size{};
    /// Exact-value group ID, or UINT32_MAX when this occurrence has no exact-value membership.
    std::uint32_t exact_value_group{std::numeric_limits<std::uint32_t>::max()};
    /// Semantic-domain ID, or UINT32_MAX when no approved quantity domain contains this occurrence.
    std::uint32_t semantic_domain{std::numeric_limits<std::uint32_t>::max()};
};
static_assert(std::is_trivially_copyable_v<SemanticNodeIndexRow>);

/// View of one node identity while its owning model generation remains alive and unmodified.
/// Contiguous tables expose allocation-free strings; page-backed tables attach an owner for the two copied strings so
/// cache eviction cannot invalidate the views and does not pin the identity arena.
struct SemanticNodeIndexEntryView final {
    /// Function-manifest row that owns this graph node.
    std::uint32_t function_index{};
    /// Distinguishes the operation and SSA-value local ID spaces.
    SemanticNodeKind kind{SemanticNodeKind::value};
    /// Graph-local identity, qualified by the function content generation and kind.
    GlobalDfgId local_id{};
    /// Dense occurrence row represented by this node identity.
    std::uint32_t occurrence_index{};
    /// Versioned digest label, empty for legacy rows without durable identity material.
    std::string_view stable_anchor;
    /// Exact canonical preimage retained to verify digest collisions after source graph eviction.
    std::string_view canonical_identity;
    /// Whether the digest avoids process-local graph identity fallbacks.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};
    /// Exact-value group ID, or UINT32_MAX when this occurrence has no exact-value membership.
    std::uint32_t exact_value_group{std::numeric_limits<std::uint32_t>::max()};
    /// Semantic-domain ID, or UINT32_MAX when no approved quantity domain contains this occurrence.
    std::uint32_t semantic_domain{std::numeric_limits<std::uint32_t>::max()};
    /// Owns only this entry's copied identity strings when the source text arena is page-backed.
    std::shared_ptr<const std::vector<char>> owned_identity_text;

    /// Copies this compact view into the compatibility owning contract used at snapshot and API boundaries.
    /// @return Independent entry containing owned digest and collision-verification strings.
    [[nodiscard]] SemanticNodeIndexEntry to_value() const {
        return SemanticNodeIndexEntry{function_index, kind, local_id, occurrence_index,
                                      std::string{stable_anchor}, std::string{canonical_identity}, stability,
                                      exact_value_group, semantic_domain};
    }
};

/// Stores dense occurrence facts and durable node identities in one fixed-row table plus flat identity text.
/// A 32-bit occurrence-to-row permutation preserves constant-time provenance lookup while removing a separate
/// function/kind/local-ID row for every graph node; digest and collision-verification text remains shared. Fixed rows,
/// the occurrence permutation, and identity text can use bounded page reads. Page-backed views copy only the selected
/// digest and collision material so no string view points into an evictable page.
/// @invariants Published rows are sorted by function, kind, and local ID; every stored range is contained in the shared
///             text arena; nonempty text backing shares the row generation owner. Mutation detaches backed segments
///             before changing rows, and previously returned views expire after mutation or destruction.
class SemanticNodeIndexTable final {
private:
    /// Bounded build-time dictionary entry for exact canonical-node preimages.
    /// A 32-bit text offset keeps the open-addressed slot compact; identities beyond that arena prefix are still
    /// stored losslessly, but are not added as new dictionary entries.
    struct CanonicalIdentityInternSlot final {
        std::uint64_t hash{};
        std::uint32_t offset{};
        std::uint32_t size{};
    };
    static_assert(sizeof(CanonicalIdentityInternSlot) == 16U);

public:
public:
    /// Returns the number of dense occurrence facts and corresponding node identities.
    /// @return Directory row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether no node identities are stored.
    /// @return True when the fixed row segment is empty.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether all fixed directory segments use external immutable backing.
    /// @return True when identity rows, text, and any materialized occurrence permutation are externally backed.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (text_bytes_.empty() || text_bytes_.is_backed()) &&
               (row_by_occurrence_.empty() || row_by_occurrence_.is_backed());
    }

    /// Reports whether every nonempty identity segment uses bounded page backing.
    /// @return True when all present fixed rows, identity bytes, and the occurrence permutation are pageable.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return (rows_.empty() || rows_.is_paged_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_paged_backed()) &&
               (row_by_occurrence_.empty() || row_by_occurrence_.is_paged_backed()) && is_backed();
    }

    /// Returns exact fixed-row, occurrence-permutation, and shared text payload bytes supplied by external backing.
    /// @return Sum of row and text bytes, excluding mapping alignment and allocator metadata.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        const auto rows = static_cast<std::uint64_t>(rows_.backed_bytes());
        const auto text = static_cast<std::uint64_t>(text_bytes_.backed_bytes());
        const auto occurrence_map = static_cast<std::uint64_t>(row_by_occurrence_.backed_bytes());
        if (text > std::numeric_limits<std::uint64_t>::max() - rows ||
            occurrence_map > std::numeric_limits<std::uint64_t>::max() - rows - text)
            return std::numeric_limits<std::uint64_t>::max();
        return rows + text + occurrence_map;
    }

    /// Reports ordinary vector capacity for fixed rows and shared identity text.
    /// @return Resident payload capacity, excluding allocator headers and the model object.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        const auto capacity_bytes = []<typename Row>(const SemanticRowTable<Row>& table) {
            if (table.capacity() > std::numeric_limits<std::uint64_t>::max() / sizeof(Row))
                return std::numeric_limits<std::uint64_t>::max();
            return static_cast<std::uint64_t>(table.capacity()) * sizeof(Row);
        };
        const auto rows = capacity_bytes(rows_);
        const auto text = capacity_bytes(text_bytes_);
        const auto occurrence_map = capacity_bytes(row_by_occurrence_);
        if (text > std::numeric_limits<std::uint64_t>::max() - rows ||
            occurrence_map > std::numeric_limits<std::uint64_t>::max() - rows - text)
            return std::numeric_limits<std::uint64_t>::max();
        return rows + text + occurrence_map;
    }

    /// Reports resident allocation reserved for fixed-width identity rows.
    /// @return Fixed-row vector capacity in bytes, excluding allocator metadata.
    [[nodiscard]] std::uint64_t row_capacity_bytes() const noexcept {
        if (rows_.capacity() > std::numeric_limits<std::uint64_t>::max() / sizeof(SemanticNodeIndexRow))
            return std::numeric_limits<std::uint64_t>::max();
        return static_cast<std::uint64_t>(rows_.capacity()) * sizeof(SemanticNodeIndexRow);
    }

    /// Reports resident allocation reserved for shared digest and collision-verification bytes.
    /// @return Identity-text arena capacity in bytes, excluding allocator metadata.
    [[nodiscard]] std::uint64_t text_capacity_bytes() const noexcept {
        return static_cast<std::uint64_t>(text_bytes_.capacity());
    }

    /// Reports repeated canonical-preimage rows whose exact bytes reuse an earlier arena range.
    /// @return Number of append attempts that reused a byte-identical canonical descriptor.
    [[nodiscard]] std::uint64_t canonical_identity_intern_hit_count() const noexcept {
        return canonical_identity_intern_hit_count_;
    }

    /// Reports canonical-preimage bytes omitted from the text arena through exact interning.
    /// @return Cumulative number of canonical identity bytes not appended because an exact prior copy exists.
    [[nodiscard]] std::uint64_t canonical_identity_text_bytes_saved() const noexcept {
        return canonical_identity_text_bytes_saved_;
    }

    /// Reports the bounded temporary dictionary's current allocated payload.
    /// @return Slot-vector capacity in bytes; zero after its explicit build-lifetime release.
    [[nodiscard]] std::uint64_t canonical_identity_intern_table_capacity_bytes() const noexcept {
        return static_cast<std::uint64_t>(canonical_identity_intern_slots_.capacity()) *
               sizeof(CanonicalIdentityInternSlot);
    }

    /// Reports peak builder-dictionary capacity for this table generation.
    /// @return Maximum allocated slot payload before explicit release, excluding vector allocator metadata.
    [[nodiscard]] std::uint64_t canonical_identity_intern_peak_capacity_bytes() const noexcept {
        return canonical_identity_intern_peak_capacity_bytes_;
    }

    /// Reports the number of unique canonical descriptors retained in the temporary dictionary.
    /// @return Occupied slot count; it is zero after the dictionary is released.
    [[nodiscard]] std::uint64_t canonical_identity_intern_entry_count() const noexcept {
        return static_cast<std::uint64_t>(canonical_identity_intern_entry_count_);
    }

    /// Drops temporary hash slots after all identity rows are finalized while preserving build measurements.
    /// @effects Releases the bounded lookup vector; persisted row offsets and text bytes remain unchanged.
    void release_canonical_identity_interning() noexcept {
        std::vector<CanonicalIdentityInternSlot>{}.swap(canonical_identity_intern_slots_);
        canonical_identity_intern_entry_count_ = 0U;
    }

    /// Reports the compact ordinal-to-row permutation capacity used for direct occurrence handles.
    /// @return Resident or mapped 32-bit permutation capacity in bytes.
    [[nodiscard]] std::uint64_t occurrence_map_capacity_bytes() const noexcept {
        if (row_by_occurrence_.capacity() > std::numeric_limits<std::uint64_t>::max() / sizeof(std::uint32_t))
            return std::numeric_limits<std::uint64_t>::max();
        return static_cast<std::uint64_t>(row_by_occurrence_.capacity()) * sizeof(std::uint32_t);
    }

    /// Returns one checked node identity view in function/kind/local-ID order.
    /// @param index Dense row position in the sorted identity directory.
    /// @return View whose strings reference the shared arena or an entry-local copy owned by the returned view.
    /// @errors Throws `std::out_of_range` for a missing row, `std::logic_error` for corrupt coordinates, and
    ///         `std::runtime_error` when a bounded page provider cannot read an identity row.
    [[nodiscard]] SemanticNodeIndexEntryView view(std::size_t index) const {
        const auto row = read_node_row(index);
        const auto validate_text_range = [&](std::uint64_t offset, std::uint32_t size) {
            const auto arena_size = static_cast<std::uint64_t>(text_bytes_.size());
            if (offset > arena_size || size > arena_size - offset)
                throw std::logic_error{"Semantic node identity points outside its flat text arena"};
        };
        validate_text_range(row.stable_anchor_offset, row.stable_anchor_size);
        validate_text_range(row.canonical_identity_offset, row.canonical_identity_size);
        if (!text_bytes_.is_paged_backed()) {
            const auto read_text = [&](std::uint64_t offset, std::uint32_t size) -> std::string_view {
                if (size == 0U)
                    return {};
                return {text_bytes_.data() + static_cast<std::size_t>(offset), size};
            };
            return SemanticNodeIndexEntryView{row.function_index, row.kind, row.local_id, row.occurrence_index,
                                              read_text(row.stable_anchor_offset, row.stable_anchor_size),
                                              read_text(row.canonical_identity_offset,
                                                        row.canonical_identity_size),
                                              row.stability, row.exact_value_group, row.semantic_domain};
        }

        const auto read_text = [&](std::uint64_t offset, std::size_t size) {
            auto result = text_bytes_.read_range(static_cast<std::size_t>(offset), size);
            if (!result)
                throw std::runtime_error{"A page-backed semantic node identity string could not be read: " +
                                         result.error().message};
            return std::move(*result);
        };
        if (row.stable_anchor_size > std::numeric_limits<std::size_t>::max() - row.canonical_identity_size)
            throw std::length_error{"Semantic node identity strings exceed the host address range"};
        const auto combined_size = static_cast<std::size_t>(row.stable_anchor_size) + row.canonical_identity_size;
        std::vector<char> identity_bytes;
        constexpr std::size_t stable_anchor_offset{};
        std::size_t canonical_identity_offset{};
        if (row.stable_anchor_offset + row.stable_anchor_size == row.canonical_identity_offset) {
            identity_bytes = read_text(row.stable_anchor_offset, combined_size);
            canonical_identity_offset = row.stable_anchor_size;
        } else {
            const auto stable_anchor = read_text(row.stable_anchor_offset, row.stable_anchor_size);
            const auto canonical_identity = read_text(row.canonical_identity_offset, row.canonical_identity_size);
            identity_bytes.reserve(combined_size);
            identity_bytes.insert(identity_bytes.end(), stable_anchor.begin(), stable_anchor.end());
            canonical_identity_offset = identity_bytes.size();
            identity_bytes.insert(identity_bytes.end(), canonical_identity.begin(), canonical_identity.end());
        }
        std::shared_ptr<const std::vector<char>> text_owner{
            std::make_shared<std::vector<char>>(std::move(identity_bytes))};
        const auto text_view = [&](std::size_t offset, std::uint32_t size) -> std::string_view {
            if (size == 0U)
                return {};
            return {text_owner->data() + offset, size};
        };
        return SemanticNodeIndexEntryView{row.function_index, row.kind, row.local_id, row.occurrence_index,
                                          text_view(stable_anchor_offset, row.stable_anchor_size),
                                          text_view(canonical_identity_offset, row.canonical_identity_size),
                                          row.stability, row.exact_value_group, row.semantic_domain,
                                          std::move(text_owner)};
    }

    /// Provides vector-like immutable access as a short-lived identity view.
    /// @param index Dense row position in the table.
    /// @return View over the row and its collision-verification strings; page-backed views own their selected text.
    /// @errors Throws `std::out_of_range` or `std::logic_error` under the same conditions as `view`.
    [[nodiscard]] SemanticNodeIndexEntryView operator[](std::size_t occurrence_index) const {
        return view(row_index_for_occurrence(occurrence_index));
    }

    /// Returns the first identity in the table.
    /// @return Identity view over row zero.
    /// @errors Throws `std::out_of_range` when the table is empty.
    [[nodiscard]] SemanticNodeIndexEntryView front() const { return (*this)[0U]; }

    /// Returns the last identity/fact row.
    /// @return Identity view over the final row.
    /// @errors Throws `std::out_of_range` when the table is empty.
    [[nodiscard]] SemanticNodeIndexEntryView back() const { return (*this)[size() - 1U]; }

    /// Exposes row capacity for callers that report dense occurrence limits.
    /// @return Number of fixed rows reserved by the table.
    [[nodiscard]] std::size_t capacity() const noexcept { return rows_.capacity(); }

    /// Materializes one fixed-width occurrence value while retaining stable identity text in the shared arena.
    /// @param index Dense occurrence row to read.
    /// @return Function/kind/local identity and semantic memberships without owning the digest strings.
    /// @errors Throws `std::out_of_range` or `std::logic_error` under the same conditions as `view`.
    [[nodiscard]] SemanticOccurrence occurrence(std::size_t index) const {
        const auto entry = (*this)[index];
        return SemanticOccurrence{entry.function_index, entry.kind, entry.local_id,
                                  entry.exact_value_group, entry.semantic_domain};
    }

    /// Random-access iterator that adapts identity/fact rows to the established occurrence-value contract.
    /// @invariants Iterators are valid only while their table remains alive and structurally unchanged.
    class const_iterator final {
    public:
        using value_type = SemanticOccurrence;
        using difference_type = std::ptrdiff_t;
        using reference = value_type;
        using pointer = void;
        using iterator_category = std::random_access_iterator_tag;
        using iterator_concept = std::random_access_iterator_tag;

        /// Creates the end-compatible unbound iterator required by standard iterator concepts.
        const_iterator() noexcept = default;

        /// Binds an iterator to a directory and dense row coordinate.
        /// @param table Directory owning the addressed row.
        /// @param index Dense row index or the end sentinel.
        const_iterator(const SemanticNodeIndexTable* table, difference_type index) noexcept
            : table_(table), index_(index) {}

        /// Materializes the occurrence selected by this iterator.
        /// @return The addressed fixed-width occurrence value.
        reference operator*() const { return table_->occurrence(static_cast<std::size_t>(index_)); }
        /// Reads an occurrence relative to this iterator.
        /// @param offset Signed row displacement.
        /// @return Occurrence at the displaced row.
        reference operator[](difference_type offset) const {
            auto displaced = *this;
            displaced += offset;
            return *displaced;
        }
        /// Advances to the next row.
        /// @return This iterator after increment.
        const_iterator& operator++() noexcept { ++index_; return *this; }
        /// Copies and advances to the next row.
        /// @return Iterator to the next row.
        const_iterator operator++(int) noexcept { auto copy = *this; ++*this; return copy; }
        /// Moves to the preceding row.
        /// @return This iterator after decrement.
        const_iterator& operator--() noexcept { --index_; return *this; }
        /// Copies and moves to the preceding row.
        /// @return Iterator to the preceding row.
        const_iterator operator--(int) noexcept { auto copy = *this; --*this; return copy; }
        /// Applies a signed row displacement.
        /// @param offset Signed displacement to add.
        /// @return This iterator after movement.
        const_iterator& operator+=(difference_type offset) noexcept { index_ += offset; return *this; }
        /// Applies the inverse signed row displacement.
        /// @param offset Signed displacement to subtract.
        /// @return This iterator after movement.
        const_iterator& operator-=(difference_type offset) noexcept { index_ -= offset; return *this; }
        /// Returns an iterator moved forward.
        /// @param iterator Starting iterator.
        /// @param offset Signed displacement.
        /// @return Advanced iterator copy.
        friend const_iterator operator+(const_iterator iterator, difference_type offset) noexcept {
            iterator += offset;
            return iterator;
        }
        /// Returns an iterator moved forward from a signed displacement.
        /// @param offset Signed displacement.
        /// @param iterator Starting iterator.
        /// @return Advanced iterator copy.
        friend const_iterator operator+(difference_type offset, const_iterator iterator) noexcept {
            iterator += offset;
            return iterator;
        }
        /// Returns an iterator moved backward.
        /// @param iterator Starting iterator.
        /// @param offset Signed displacement.
        /// @return Rewound iterator copy.
        friend const_iterator operator-(const_iterator iterator, difference_type offset) noexcept {
            iterator -= offset;
            return iterator;
        }
        /// Computes the difference between iterators from the same directory.
        /// @param left Later iterator.
        /// @param right Earlier iterator.
        /// @return Signed number of rows between the positions.
        friend difference_type operator-(const_iterator left, const_iterator right) noexcept {
            return left.index_ - right.index_;
        }
        /// Compares the table owner and row coordinate.
        /// @param left First iterator.
        /// @param right Second iterator.
        /// @return True when both designate the same row or end sentinel.
        friend bool operator==(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }
        /// Orders iterator positions within their shared table.
        /// @param left First iterator.
        /// @param right Second iterator.
        /// @return True when left precedes right.
        friend bool operator<(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ < right.index_;
        }
        /// Orders iterator positions within their shared table.
        /// @param left First iterator.
        /// @param right Second iterator.
        /// @return True when left follows right.
        friend bool operator>(const_iterator left, const_iterator right) noexcept { return right < left; }
        /// Orders iterator positions within their shared table.
        /// @param left First iterator.
        /// @param right Second iterator.
        /// @return True when left does not follow right.
        friend bool operator<=(const_iterator left, const_iterator right) noexcept { return !(right < left); }
        /// Orders iterator positions within their shared table.
        /// @param left First iterator.
        /// @param right Second iterator.
        /// @return True when left does not precede right.
        friend bool operator>=(const_iterator left, const_iterator right) noexcept { return !(left < right); }

    private:
        /// Directory whose rows back this iterator.
        const SemanticNodeIndexTable* table_{};
        /// Dense row coordinate or end sentinel.
        difference_type index_{};
    };

    /// Returns an iterator to the first occurrence row.
    /// @return Random-access iterator bound to this table.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0}; }
    /// Returns an iterator past the final occurrence row.
    /// @return End sentinel bound to this table.
    [[nodiscard]] const_iterator end() const noexcept { return {this, static_cast<std::ptrdiff_t>(size())}; }
    /// Returns an iterator to the first occurrence row.
    /// @return Random-access iterator bound to this table.
    [[nodiscard]] const_iterator cbegin() const noexcept { return begin(); }
    /// Returns an iterator past the final occurrence row.
    /// @return End sentinel bound to this table.
    [[nodiscard]] const_iterator cend() const noexcept { return end(); }

    /// Appends one identity while moving its variable bytes into the shared arena.
    /// @param entry Owning identity row whose strings are copied into the table's flat payload.
    /// @return No value; the row is appended after reserving both payload segments.
    /// @errors Throws `std::length_error` if a per-string size or 64-bit arena offset would overflow and may propagate
    ///         allocation errors before either segment's logical contents change.
    void push_back(SemanticNodeIndexEntry entry) {
        if (size() >= std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic node directory exceeds the 32-bit dense-handle count"};
        if (entry.canonical_identity.size() > std::numeric_limits<std::size_t>::max() - entry.stable_anchor.size())
            throw std::length_error{"Semantic node identity payload size exceeds the host range"};
        if (entry.stable_anchor.size() > std::numeric_limits<std::uint32_t>::max() ||
            entry.canonical_identity.size() > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"One semantic node identity string exceeds the 32-bit length range"};
        const auto maximum_text_growth = entry.stable_anchor.size() + entry.canonical_identity.size();
        if (text_bytes_.size() > std::numeric_limits<std::uint64_t>::max() - maximum_text_growth)
            throw std::length_error{"Semantic node identity text exceeds the 64-bit arena range"};
        const auto previous_row_count = rows_.size();
        const bool can_extend_occurrence_map = !row_by_occurrence_.empty() &&
                                               row_by_occurrence_.size() == previous_row_count &&
                                               entry.occurrence_index == previous_row_count;
        rows_.reserve_for_append(1U);
        const auto [stable_offset, canonical_offset] =
            append_identity_text(entry.stable_anchor, entry.canonical_identity);
        rows_.push_back(SemanticNodeIndexRow{
            entry.function_index, entry.kind, entry.stability, entry.local_id, entry.occurrence_index,
            stable_offset, static_cast<std::uint32_t>(entry.stable_anchor.size()), canonical_offset,
            static_cast<std::uint32_t>(entry.canonical_identity.size()), entry.exact_value_group,
            entry.semantic_domain});
        if (can_extend_occurrence_map) {
            row_by_occurrence_.push_back(static_cast<std::uint32_t>(previous_row_count));
        } else {
            row_by_occurrence_.clear();
        }
        occurrence_order_matches_rows_ = occurrence_order_matches_rows_ &&
                                         entry.occurrence_index == rows_.size() - 1U;
    }

    /// Appends one dense occurrence before its durable identity descriptor is available.
    /// @param occurrence Function/kind/local-node identity and current membership IDs.
    /// @return No value; the row is appended with an empty durable identity payload.
    /// @errors Throws `std::length_error` when the next dense row exceeds the public 32-bit handle-count range.
    void push_back(SemanticOccurrence occurrence) {
        if (size() >= std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic occurrence ordinal exceeds the 32-bit contract range"};
        push_back(SemanticNodeIndexEntry{occurrence.function_index, occurrence.kind, occurrence.local_id,
                                         static_cast<std::uint32_t>(size()), {}, {},
                                         SemanticIdentityStability::local_fallback,
                                         occurrence.exact_value_group, occurrence.semantic_domain});
    }

    /// Updates occurrence memberships while keeping identity and provenance in their single canonical row.
    /// @tparam Mutator Callable that changes exact-value or semantic-domain membership.
    /// @param index Dense occurrence row to update.
    /// @param mutator Callable receiving an owning `SemanticOccurrence` copy.
    /// @return No value; only membership IDs are copied back to the directory row.
    /// @errors Throws `std::out_of_range` for a missing row and propagates mutator exceptions before mutation.
    template <typename Mutator>
    void modify(std::size_t index, Mutator&& mutator) {
        const auto entry = (*this)[index];
        SemanticOccurrence occurrence{entry.function_index, entry.kind, entry.local_id,
                                      entry.exact_value_group, entry.semantic_domain};
        std::invoke(std::forward<Mutator>(mutator), occurrence);
        const auto row_index = row_index_for_occurrence(index);
        rows_.modify(row_index, [&](SemanticNodeIndexRow& row) {
            if (std::tie(row.function_index, row.kind, row.local_id, row.occurrence_index) !=
                std::tie(entry.function_index, entry.kind, entry.local_id, entry.occurrence_index))
                throw std::logic_error{"Semantic occurrence identity changed while updating memberships"};
            row.exact_value_group = occurrence.exact_value_group;
            row.semantic_domain = occurrence.semantic_domain;
        });
    }

    /// Resizes compatibility-created occurrence tables without fabricating stable identity text.
    /// @param requested_size Required dense row count.
    /// @return No value; newly created rows have empty identity and unassigned memberships.
    /// @errors Throws `std::length_error` if an appended ordinal exceeds the public handle range.
    void resize(std::size_t requested_size) {
        if (requested_size < size()) {
            rows_.resize(requested_size);
            row_by_occurrence_.clear();
            return;
        }
        while (size() < requested_size)
            push_back(SemanticOccurrence{});
    }

    /// Sorts directory rows by their generation-qualified local key without moving shared text payloads.
    /// @return No value; all identity strings remain valid because rows contain stable arena offsets.
    /// @sideeffects Reorders only the fixed row segment; external backing remains immutable.
    void sort() {
        rows_.sort([](const SemanticNodeIndexRow& left, const SemanticNodeIndexRow& right) {
            return std::tie(left.function_index, left.kind, left.local_id) <
                   std::tie(right.function_index, right.kind, right.local_id);
        });
        row_by_occurrence_.clear();
        occurrence_order_matches_rows_ = false;
    }

    /// Builds the compact direct-handle permutation after identity rows are sorted.
    /// @return True when every dense occurrence ordinal is represented exactly once.
    /// @sideeffects Replaces the ordinal-to-row table with a fixed-width permutation.
    [[nodiscard]] bool rebuild_occurrence_index() {
        row_by_occurrence_.clear();
        if (size() > std::numeric_limits<std::uint32_t>::max()) {
            occurrence_order_matches_rows_ = false;
            return false;
        }
        row_by_occurrence_.reserve_for_append(size());
        for (std::size_t ordinal = 0U; ordinal < size(); ++ordinal)
            row_by_occurrence_.push_back(std::numeric_limits<std::uint32_t>::max());
        bool rows_match_occurrence_order{true};
        for (std::size_t row_index = 0U; row_index < size(); ++row_index) {
            const auto ordinal = rows_[row_index].occurrence_index;
            if (ordinal >= size() || row_by_occurrence_[ordinal] != std::numeric_limits<std::uint32_t>::max()) {
                row_by_occurrence_.clear();
                occurrence_order_matches_rows_ = false;
                return false;
            }
            rows_match_occurrence_order = rows_match_occurrence_order && row_index == ordinal;
            row_by_occurrence_.modify(ordinal, [row_index](std::uint32_t& destination) {
                if (row_index > std::numeric_limits<std::uint32_t>::max())
                    throw std::length_error{"Semantic identity row exceeds the 32-bit occurrence directory"};
                destination = static_cast<std::uint32_t>(row_index);
            });
        }
        occurrence_order_matches_rows_ = rows_match_occurrence_order;
        return true;
    }

    /// Appends a bounded decoded table and transfers its first batch when the destination is empty.
    /// @param source Mutable decoder batch whose row and text storage may be moved into an empty destination.
    /// @return No value; destination receives source rows after its existing prefix.
    /// @sideeffects A first batch transfers its segments without duplication; later batches are copied into the
    ///              destination and cleared so their staging allocations are released promptly.
    void append_from(SemanticNodeIndexTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && rows_.empty() && text_bytes_.empty()) {
            rows_ = std::move(source.rows_);
            text_bytes_ = std::move(source.text_bytes_);
            row_by_occurrence_ = std::move(source.row_by_occurrence_);
            canonical_identity_intern_slots_ = std::move(source.canonical_identity_intern_slots_);
            canonical_identity_intern_entry_count_ = source.canonical_identity_intern_entry_count_;
            canonical_identity_intern_hit_count_ = source.canonical_identity_intern_hit_count_;
            canonical_identity_text_bytes_saved_ = source.canonical_identity_text_bytes_saved_;
            canonical_identity_intern_peak_capacity_bytes_ = source.canonical_identity_intern_peak_capacity_bytes_;
            occurrence_order_matches_rows_ = source.occurrence_order_matches_rows_;
            source.clear();
            return;
        }
        append_from(static_cast<const SemanticNodeIndexTable&>(source));
        row_by_occurrence_.clear();
        occurrence_order_matches_rows_ = false;
        source.clear();
    }

    /// Appends a bounded table while preserving exact row order and leaving its source unchanged.
    /// @param source Table whose rows and text remain unchanged for the duration of the append.
    /// @return No value; destination receives source rows after its existing prefix.
    /// @sideeffects Copies compact row and text payloads without allocating one temporary owning identity per row.
    void append_from(const SemanticNodeIndexTable& source) {
        if (this == &source || source.empty())
            return;
        rows_.reserve_for_append(source.size());
        row_by_occurrence_.clear();
        for (std::size_t index = 0U; index < source.size(); ++index) {
            const auto entry = source.view(index);
            const auto [stable_offset, canonical_offset] =
                append_identity_text(entry.stable_anchor, entry.canonical_identity);
            rows_.push_back(SemanticNodeIndexRow{
                entry.function_index, entry.kind, entry.stability, entry.local_id, entry.occurrence_index,
                stable_offset, static_cast<std::uint32_t>(entry.stable_anchor.size()), canonical_offset,
                static_cast<std::uint32_t>(entry.canonical_identity.size()), entry.exact_value_group,
                entry.semantic_domain});
        }
        row_by_occurrence_.clear();
        occurrence_order_matches_rows_ = false;
    }

    /// Replaces identity payload for one row while preserving its sorted generation-qualified local key.
    /// @param index Dense row whose digest and collision-verification bytes are replaced.
    /// @param entry Replacement owning row; function, kind, local ID, and occurrence must match the existing row.
    /// @return No value; shared backing is detached before the replacement becomes visible.
    /// @errors Throws `std::invalid_argument` if the sorted key changes, `std::out_of_range` for an absent row,
    ///         `std::length_error` for unsupported payload lengths, or an allocation error before logical mutation.
    void replace(std::size_t index, SemanticNodeIndexEntry entry) {
        const auto previous = read_node_row(index);
        if (std::tie(previous.function_index, previous.kind, previous.local_id, previous.occurrence_index) !=
            std::tie(entry.function_index, entry.kind, entry.local_id, entry.occurrence_index))
            throw std::invalid_argument{"Replacing node identity material cannot change its sorted local key"};
        if (entry.canonical_identity.size() > std::numeric_limits<std::size_t>::max() - entry.stable_anchor.size() ||
            entry.stable_anchor.size() > std::numeric_limits<std::uint32_t>::max() ||
            entry.canonical_identity.size() > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Replacement semantic node identity payload exceeds its supported range"};
        const auto maximum_text_growth = entry.stable_anchor.size() + entry.canonical_identity.size();
        if (text_bytes_.size() > std::numeric_limits<std::uint64_t>::max() - maximum_text_growth)
            throw std::length_error{"Replacement semantic node identity offset exceeds its 64-bit range"};
        rows_.reserve(rows_.capacity());
        const auto [stable_offset, canonical_offset] =
            append_identity_text(entry.stable_anchor, entry.canonical_identity);
        SemanticNodeIndexRow replacement{
            entry.function_index, entry.kind, entry.stability, entry.local_id, entry.occurrence_index,
            stable_offset, static_cast<std::uint32_t>(entry.stable_anchor.size()), canonical_offset,
            static_cast<std::uint32_t>(entry.canonical_identity.size()), entry.exact_value_group,
            entry.semantic_domain};
        rows_.replace(index, replacement);
    }

    /// Releases all rows, payload bytes, and external backing ownership.
    /// @return No value; the table becomes empty and mutable.
    void clear() noexcept {
        rows_.clear();
        text_bytes_.clear();
        row_by_occurrence_.clear();
        std::vector<CanonicalIdentityInternSlot>{}.swap(canonical_identity_intern_slots_);
        canonical_identity_intern_entry_count_ = 0U;
        canonical_identity_intern_hit_count_ = 0U;
        canonical_identity_text_bytes_saved_ = 0U;
        canonical_identity_intern_peak_capacity_bytes_ = 0U;
        occurrence_order_matches_rows_ = true;
    }

    /// Exposes the fixed row segment to the service spill owner.
    /// @return Mutable segment before model publication or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticNodeIndexRow>& row_segment() noexcept { return rows_; }
    /// Exposes fixed identity rows to immutable storage diagnostics and snapshot consumers.
    /// @return Const view of the sorted row segment.
    [[nodiscard]] const SemanticRowTable<SemanticNodeIndexRow>& row_segment() const noexcept { return rows_; }

    /// Exposes the shared digest and collision-material bytes to the service spill owner.
    /// @return Mutable payload segment before model publication or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }
    /// Exposes shared identity bytes to immutable storage diagnostics and snapshot consumers.
    /// @return Const view of the flat text segment.
    [[nodiscard]] const SemanticRowTable<char>& text_segment() const noexcept { return text_bytes_; }

    /// Exposes the direct-handle permutation to the file-backed spill owner.
    /// @return Mutable segment rebuilt from sorted identity rows before publication.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& occurrence_index_segment() noexcept {
        return row_by_occurrence_;
    }
    /// Exposes the compact handle permutation to immutable storage diagnostics.
    /// @return Const view mapping dense occurrence ordinals to sorted identity rows.
    [[nodiscard]] const SemanticRowTable<std::uint32_t>& occurrence_index_segment() const noexcept {
        return row_by_occurrence_;
    }

private:
    /// Computes a deterministic noncryptographic dictionary key; exact byte comparison remains authoritative.
    /// @param text Canonical node descriptor to index.
    /// @return Nonzero 64-bit FNV-1a key used only by this temporary builder dictionary.
    [[nodiscard]] static std::uint64_t canonical_identity_hash(std::string_view text) noexcept {
        std::uint64_t hash = 14695981039346656037ULL;
        for (const unsigned char byte : text) {
            hash ^= byte;
            hash *= 1099511628211ULL;
        }
        return hash == 0U ? 1U : hash;
    }

    /// Finds a previously stored canonical descriptor without retaining pointers into a reallocating text vector.
    /// @param text Exact descriptor bytes being appended.
    /// @param hash Precomputed dictionary hash for `text`.
    /// @return Existing 32-bit arena offset only after a full byte comparison, or no value.
    [[nodiscard]] std::optional<std::uint32_t> find_interned_canonical_identity(
        std::string_view text, std::uint64_t hash) const {
        if (text.empty() || canonical_identity_intern_slots_.empty())
            return std::nullopt;
        const auto mask = canonical_identity_intern_slots_.size() - 1U;
        auto slot_index = static_cast<std::size_t>(hash) & mask;
        for (std::size_t probe = 0U; probe < canonical_identity_intern_slots_.size(); ++probe) {
            const auto& slot = canonical_identity_intern_slots_[slot_index];
            if (slot.hash == 0U)
                return std::nullopt;
            if (slot.hash == hash && slot.size == text.size()) {
                const auto arena_size = text_bytes_.size();
                if (slot.offset > arena_size || slot.size > arena_size - slot.offset)
                    throw std::logic_error{"Canonical identity interner points outside its text arena"};
                const auto* arena = text_bytes_.data();
                if (std::string_view{arena + slot.offset, slot.size} == text)
                    return slot.offset;
            }
            slot_index = (slot_index + 1U) & mask;
        }
        return std::nullopt;
    }

    /// Grows and rehashes the bounded dictionary before an exact new descriptor is stored.
    /// @return True when one more entry can be indexed, false after the configured cap is reached.
    bool prepare_canonical_identity_intern_slot() {
        constexpr std::size_t initial_capacity = 1024U;
        constexpr std::size_t maximum_capacity = 1U << 18U;
        if (canonical_identity_intern_slots_.empty()) {
            canonical_identity_intern_slots_.resize(initial_capacity);
            canonical_identity_intern_peak_capacity_bytes_ = std::max(
                canonical_identity_intern_peak_capacity_bytes_, canonical_identity_intern_table_capacity_bytes());
        }
        const auto exceeds_load = [](std::size_t entries, std::size_t capacity) {
            return entries * 10U > capacity * 7U;
        };
        if (exceeds_load(canonical_identity_intern_entry_count_ + 1U,
                         canonical_identity_intern_slots_.size()) &&
            canonical_identity_intern_slots_.size() < maximum_capacity) {
            const auto new_capacity = std::min(maximum_capacity, canonical_identity_intern_slots_.size() * 2U);
            std::vector<CanonicalIdentityInternSlot> replacement(new_capacity);
            const auto mask = new_capacity - 1U;
            for (const auto& existing : canonical_identity_intern_slots_) {
                if (existing.hash == 0U)
                    continue;
                auto slot_index = static_cast<std::size_t>(existing.hash) & mask;
                while (replacement[slot_index].hash != 0U)
                    slot_index = (slot_index + 1U) & mask;
                replacement[slot_index] = existing;
            }
            canonical_identity_intern_slots_.swap(replacement);
            canonical_identity_intern_peak_capacity_bytes_ = std::max(
                canonical_identity_intern_peak_capacity_bytes_, canonical_identity_intern_table_capacity_bytes());
        }
        return !exceeds_load(canonical_identity_intern_entry_count_ + 1U,
                             canonical_identity_intern_slots_.size());
    }

    /// Adds one exact canonical descriptor to an empty open-addressed slot after its bytes are safely appended.
    /// @param text Descriptor that now resides in the shared text arena.
    /// @param offset Its exact 32-bit arena offset.
    /// @param hash Nonzero FNV-1a key used for lookup.
    void insert_interned_canonical_identity(std::string_view text, std::uint32_t offset, std::uint64_t hash) {
        if (text.empty() || canonical_identity_intern_slots_.empty())
            return;
        const auto mask = canonical_identity_intern_slots_.size() - 1U;
        auto slot_index = static_cast<std::size_t>(hash) & mask;
        while (canonical_identity_intern_slots_[slot_index].hash != 0U)
            slot_index = (slot_index + 1U) & mask;
        canonical_identity_intern_slots_[slot_index] =
            CanonicalIdentityInternSlot{hash, offset, static_cast<std::uint32_t>(text.size())};
        ++canonical_identity_intern_entry_count_;
    }

    /// Appends digest bytes and either appends or exactly reuses canonical collision-verification bytes.
    /// @param stable_anchor Versioned digest label owned by the new identity row.
    /// @param canonical_identity Exact node-specific preimage retained for post-reload collision verification.
    /// @return Stable digest offset and canonical descriptor offset in the shared text arena.
    [[nodiscard]] std::pair<std::uint64_t, std::uint64_t> append_identity_text(
        std::string_view stable_anchor, std::string_view canonical_identity) {
        if (canonical_identity.size() > std::numeric_limits<std::size_t>::max() - stable_anchor.size() ||
            stable_anchor.size() > std::numeric_limits<std::uint32_t>::max() ||
            canonical_identity.size() > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic node identity text exceeds its supported per-row range"};
        // A caller may append to a copy-on-write table. Materialize before looking up offset-based entries so every
        // subsequent exact comparison sees a stable contiguous resident view.
        if (text_bytes_.is_backed())
            text_bytes_.reserve(text_bytes_.size());
        const auto hash = canonical_identity.empty() ? 0U : canonical_identity_hash(canonical_identity);
        const auto existing_offset = hash == 0U
            ? std::nullopt : find_interned_canonical_identity(canonical_identity, hash);
        const auto current_text_size = static_cast<std::uint64_t>(text_bytes_.size());
        if (stable_anchor.size() > std::numeric_limits<std::uint64_t>::max() - current_text_size)
            throw std::length_error{"Semantic node identity text exceeds its 64-bit arena range"};
        const auto new_canonical_offset = current_text_size + stable_anchor.size();
        const bool can_index_new_identity = !existing_offset && hash != 0U &&
            new_canonical_offset <= std::numeric_limits<std::uint32_t>::max() &&
            prepare_canonical_identity_intern_slot();
        const auto canonical_bytes_to_append = existing_offset ? 0U : canonical_identity.size();
        const auto text_growth = stable_anchor.size() + canonical_bytes_to_append;
        if (text_growth > std::numeric_limits<std::uint64_t>::max() - current_text_size)
            throw std::length_error{"Semantic node identity text exceeds the 64-bit arena range"};
        text_bytes_.reserve_for_append(text_growth);
        const auto stable_offset = static_cast<std::uint64_t>(text_bytes_.size());
        text_bytes_.append_range(stable_anchor.begin(), stable_anchor.end());
        const auto canonical_offset = existing_offset
            ? static_cast<std::uint64_t>(*existing_offset)
            : static_cast<std::uint64_t>(text_bytes_.size());
        if (!existing_offset) {
            text_bytes_.append_range(canonical_identity.begin(), canonical_identity.end());
            if (can_index_new_identity)
                insert_interned_canonical_identity(
                    canonical_identity, static_cast<std::uint32_t>(canonical_offset), hash);
        } else {
            ++canonical_identity_intern_hit_count_;
            const auto saved = static_cast<std::uint64_t>(canonical_identity.size());
            canonical_identity_text_bytes_saved_ = saved >
                std::numeric_limits<std::uint64_t>::max() - canonical_identity_text_bytes_saved_
                    ? std::numeric_limits<std::uint64_t>::max()
                    : canonical_identity_text_bytes_saved_ + saved;
        }
        return {stable_offset, canonical_offset};
    }

    /// Converts a dense occurrence handle into its sorted identity-row position.
    /// @param occurrence_index Dense occurrence handle stored in relations and fact rows.
    /// @return Identity row position corresponding to the requested occurrence.
    /// @errors Throws `std::out_of_range` for an absent occurrence or `std::logic_error` for an incomplete index.
    [[nodiscard]] std::size_t row_index_for_occurrence(std::size_t occurrence_index) const {
        if (occurrence_index >= size())
            throw std::out_of_range{"Semantic occurrence handle is out of range"};
        if (row_by_occurrence_.empty() && occurrence_order_matches_rows_)
            return occurrence_index;
        if (row_by_occurrence_.empty())
            throw std::logic_error{"Semantic occurrence permutation must be rebuilt after identity reordering"};
        if (row_by_occurrence_.size() != size())
            throw std::logic_error{"Semantic occurrence permutation is incomplete or corrupt"};
        const auto row_index = read_occurrence_row(occurrence_index);
        if (row_index >= size())
            throw std::logic_error{"Semantic occurrence permutation is incomplete or corrupt"};
        return row_index;
    }

    /// Reads one identity row by value when the shared bounded page cache backs the sorted directory.
    /// @param index Dense position in the sorted identity directory.
    /// @return Checked fixed row whose text offsets address the separately owned identity arena.
    /// @errors Throws `std::out_of_range` for a missing row and `std::runtime_error` for page-provider failures.
    [[nodiscard]] SemanticNodeIndexRow read_node_row(std::size_t index) const {
        if (!rows_.is_paged_backed())
            return rows_[index];
        auto row = rows_.read(index);
        if (!row)
            throw std::runtime_error{"A paged semantic node identity could not be read: " + row.error().message};
        return std::move(*row);
    }

    /// Reads one dense-occurrence permutation entry without pinning its backing page beyond the copy.
    /// @param occurrence_index Dense occurrence handle to resolve.
    /// @return Sorted identity-row ordinal for the requested occurrence.
    /// @errors Throws `std::out_of_range` for a missing entry and `std::runtime_error` for page-provider failures.
    [[nodiscard]] std::uint32_t read_occurrence_row(std::size_t occurrence_index) const {
        if (!row_by_occurrence_.is_paged_backed())
            return row_by_occurrence_[occurrence_index];
        auto row = row_by_occurrence_.read(occurrence_index);
        if (!row)
            throw std::runtime_error{"A paged semantic occurrence index could not be read: " + row.error().message};
        return std::move(*row);
    }

    /// Dense fixed-width directory rows sorted by function, node kind, and local graph identity.
    SemanticRowTable<SemanticNodeIndexRow> rows_;
    /// Stable digest labels and canonical collision-verification material in row-referenced ranges.
    SemanticRowTable<char> text_bytes_;
    /// Dense occurrence ordinal to sorted identity-row mapping, rebuilt from each row's stored ordinal.
    SemanticRowTable<std::uint32_t> row_by_occurrence_;
    /// Bounded build-only exact-text dictionary; it is released before the identity directory is published.
    std::vector<CanonicalIdentityInternSlot> canonical_identity_intern_slots_;
    /// Number of canonical preimages indexed by the temporary dictionary.
    std::size_t canonical_identity_intern_entry_count_{};
    /// Number of identity rows that reused exact canonical preimage bytes.
    std::uint64_t canonical_identity_intern_hit_count_{};
    /// Number of canonical preimage bytes omitted by exact reuse.
    std::uint64_t canonical_identity_text_bytes_saved_{};
    /// Peak temporary open-addressed dictionary payload for this table generation.
    std::uint64_t canonical_identity_intern_peak_capacity_bytes_{};
    /// True only while physical row order is known to match dense occurrence ordinals.
    bool occurrence_order_matches_rows_{true};
};

/// Maps one local CFG edge ordinal to a canonical, collision-verifiable edge identity.
struct SemanticCfgEdgeIdentity final {
    /// Function manifest index owning the local CFG edge.
    std::uint32_t function_index{};
    /// Current graph-local edge ID, meaningful only with the function content generation.
    GlobalDfgId local_id{};
    /// Versioned digest over function identity and exact source/target edge occurrence facts.
    std::string stable_anchor;
    /// Compact edge descriptor; the owner function is reconstructed for digest validation after reload.
    std::string canonical_identity;
    /// Whether both block endpoints and source coordinates were canonically identified.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};

    /// Compares the complete durable identity used by snapshot and relocation tests.
    friend bool operator==(const SemanticCfgEdgeIdentity&, const SemanticCfgEdgeIdentity&) = default;
};

/// Fixed-width coordinates for one durable CFG edge identity; both strings live in a shared text arena.
struct SemanticCfgEdgeIdentityRow final {
    /// Dense function manifest index and current function-local edge ID.
    std::uint32_t function_index{};
    GlobalDfgId local_id{};
    /// Byte ranges for the stable digest and canonical collision-verification material.
    std::uint32_t stable_anchor_offset{}, stable_anchor_size{};
    std::uint32_t canonical_identity_offset{}, canonical_identity_size{};
    /// Whether the edge identity used canonical endpoints or a local fallback.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};

    /// Compares every fixed coordinate and stability marker.
    friend bool operator==(const SemanticCfgEdgeIdentityRow&, const SemanticCfgEdgeIdentityRow&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticCfgEdgeIdentityRow>);

/// Owns the selected identity strings when a CFG-edge view reads from the evictable text arena.
struct SemanticCfgEdgeIdentityTextPayload final {
    /// Stable digest copied for one returned view.
    std::string stable_anchor;
    /// Canonical collision-verification material copied for one returned view.
    std::string canonical_identity;
};

/// View over a durable CFG edge identity, with selected text owned when read from evictable pages.
struct SemanticCfgEdgeIdentityView final {
    /// Owning function manifest row and function-local graph edge ID.
    std::uint32_t function_index{};
    GlobalDfgId local_id{};
    /// Stable digest and exact canonical descriptor retained for collision verification.
    std::string_view stable_anchor, canonical_identity;
    /// Whether the identity is canonical or a local-only fallback.
    SemanticIdentityStability stability{SemanticIdentityStability::local_fallback};
    /// Owns selected strings copied from evictable text pages; empty for resident or contiguous-backed text.
    std::shared_ptr<const SemanticCfgEdgeIdentityTextPayload> text_page_copy;

    /// Materializes the owning compatibility fact for APIs that outlive the model view.
    /// @return Independent identity strings and fixed coordinates.
    [[nodiscard]] SemanticCfgEdgeIdentity to_value() const {
        return SemanticCfgEdgeIdentity{function_index, local_id, std::string{stable_anchor},
                                       std::string{canonical_identity}, stability};
    }
};

/// Stores authoritative CFG-edge identity facts as fixed rows and a shared UTF-8 payload arena.
/// The row index remains the model's dense edge ordinal; query postings are derived accelerators only.
class SemanticCfgEdgeIdentityTable final {
public:
    /// Returns the number of persisted edge identity rows.
    /// @return Dense row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the identity directory has no rows.
    /// @return True when the dense row count is zero.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports fixed row and payload bytes currently supplied by external backing.
    /// @return Total mapped row and text bytes.
    [[nodiscard]] std::size_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + text_.backed_bytes();
    }

    /// Reports whether every nonempty segment uses immutable external backing.
    /// @return True when each populated row or text segment is backed.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (text_.empty() || text_.is_backed());
    }

    /// Returns logical resident capacity across fixed rows and shared identity text.
    /// @return Ordinary heap bytes; externally backed logical bytes are excluded.
    [[nodiscard]] std::size_t resident_capacity_bytes() const noexcept {
        return rows_.capacity() * sizeof(SemanticCfgEdgeIdentityRow) + text_.capacity() * sizeof(char);
    }

    /// Returns exact compact row and payload bytes, independent of backing.
    /// @return Fixed row bytes plus stable and canonical identity text bytes.
    [[nodiscard]] std::size_t payload_bytes() const noexcept {
        return rows_.size() * sizeof(SemanticCfgEdgeIdentityRow) + text_.size() * sizeof(char);
    }

    /// Reserves dense edge rows before a known-size identity build.
    /// @param capacity Desired total row capacity, not an additional count.
    /// @return No value; backing rows remain immutable and are materialized on mutation if needed.
    void reserve(std::size_t capacity) { rows_.reserve_for_append(capacity > size() ? capacity - size() : 0U); }

    /// Returns a checked identity view.
    /// @param index Dense edge identity ordinal.
    /// @return Fixed edge coordinates and strings backed by this table or copied into the view for paged text.
    /// @errors Throws std::out_of_range or std::logic_error for invalid indexes/ranges and std::runtime_error when
    /// a page-backed row cannot be read.
    [[nodiscard]] SemanticCfgEdgeIdentityView view(std::size_t index) const {
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A page-backed CFG edge identity row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        std::string_view stable_anchor;
        std::string_view canonical_identity;
        std::shared_ptr<const SemanticCfgEdgeIdentityTextPayload> text_page_copy;
        if (text_.is_paged_backed()) {
            auto copied_text = std::make_shared<SemanticCfgEdgeIdentityTextPayload>();
            copied_text->stable_anchor = copy_text_range(row.stable_anchor_offset, row.stable_anchor_size);
            copied_text->canonical_identity = copy_text_range(row.canonical_identity_offset,
                                                               row.canonical_identity_size);
            stable_anchor = copied_text->stable_anchor;
            canonical_identity = copied_text->canonical_identity;
            text_page_copy = std::move(copied_text);
        } else {
            stable_anchor = text_range(row.stable_anchor_offset, row.stable_anchor_size);
            canonical_identity = text_range(row.canonical_identity_offset, row.canonical_identity_size);
        }
        return SemanticCfgEdgeIdentityView{row.function_index, row.local_id, stable_anchor, canonical_identity,
                                           row.stability, std::move(text_page_copy)};
    }

    /// Materializes an owning compatibility fact.
    /// @param index Dense edge identity ordinal.
    /// @return Stable edge identity with independent strings.
    [[nodiscard]] SemanticCfgEdgeIdentity get(std::size_t index) const { return view(index).to_value(); }

    /// Provides indexed compatibility access for existing model clients.
    /// @param index Dense edge identity ordinal.
    /// @return Materialized edge identity.
    [[nodiscard]] SemanticCfgEdgeIdentity operator[](std::size_t index) const { return get(index); }

    /// Materializes the first row for legacy callers that need an owning edge fact.
    /// @return First dense edge identity.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticCfgEdgeIdentity front() const { return get(0U); }

    /// Materializes the last row for legacy callers that need an owning edge fact.
    /// @return Final dense edge identity.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticCfgEdgeIdentity back() const { return get(size() - 1U); }

    /// Encodes one owning identity into the fixed row and shared text segments.
    /// @param identity Edge identity appended after existing rows.
    /// @return No value; stable row order is preserved.
    /// @errors Throws std::length_error when text offsets exceed their 32-bit coordinates.
    void push_back(const SemanticCfgEdgeIdentity& identity) { append_view(SemanticCfgEdgeIdentityView{
        identity.function_index, identity.local_id, identity.stable_anchor, identity.canonical_identity,
        identity.stability}); }

    /// Encodes one moved identity into the fixed row and shared text segments.
    /// @param identity Source fact whose strings remain valid until this call returns.
    /// @return No value; text is copied into the compact table.
    void push_back(SemanticCfgEdgeIdentity&& identity) { push_back(identity); }

    /// Appends a decoded table batch and rebases every text range into this generation.
    /// @param source Temporary decoded batch that follows the existing row sequence.
    /// @return No value; canonical row order and local IDs are preserved.
    /// @sideeffects Clears resident source rows after success; externally backed rows remain immutable.
    void append_from(SemanticCfgEdgeIdentityTable& source) {
        if (this == &source || source.empty())
            return;
        rows_.reserve_for_append(source.size());
        for (std::size_t index = 0U; index < source.size(); ++index)
            append_view(source.view(index));
        if (!source.is_backed())
            source.clear();
    }

    /// Clears rows, text, and any retained backing owner.
    /// @return No value; the table is empty and reusable.
    void clear() noexcept {
        rows_.clear();
        text_.clear();
    }

    /// Releases ordinary capacity from empty segments after a successful spill.
    /// @return No value; nonempty rows and their backing are unchanged.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        text_.release_empty_resident_capacity();
    }

    /// Exposes fixed edge rows to the shared spill owner.
    /// @return Mutable row segment before backing or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticCfgEdgeIdentityRow>& row_segment() noexcept { return rows_; }

    /// Exposes stable and canonical identity bytes to the shared spill owner.
    /// @return Mutable UTF-8 text segment.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_; }

private:
    /// Checks whether a host byte count fits a compact 32-bit text coordinate.
    /// @param count Host byte offset or length.
    /// @return Checked coordinate.
    /// @errors Throws std::length_error when the text arena exceeds the compact row format.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"CFG edge identity text exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Resolves one identity string range from the shared text arena.
    /// @param offset First byte in the arena.
    /// @param length Number of bytes in the identity component.
    /// @return Non-owning identity text.
    /// @errors Throws std::logic_error when the range is outside the arena.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t length) const {
        if (offset > text_.size() || length > text_.size() - offset)
            throw std::logic_error{"CFG edge identity text range exceeds its shared arena"};
        if (text_.is_paged_backed())
            throw std::logic_error{"CFG edge page-backed identity text requires an owning range copy"};
        return length == 0U ? std::string_view{} : std::string_view{text_.data() + offset, length};
    }

    /// Copies one identity range without retaining an evictable text page.
    /// @param offset First byte in the shared identity arena.
    /// @param length Number of bytes in the identity component.
    /// @return Independently owned identity bytes.
    /// @errors Throws std::logic_error or std::runtime_error when a range is malformed or unavailable.
    [[nodiscard]] std::string copy_text_range(std::uint32_t offset, std::uint32_t length) const {
        if (offset > text_.size() || length > text_.size() - offset)
            throw std::logic_error{"CFG edge identity text range exceeds its shared arena"};
        const auto selected = text_.read_range(offset, length);
        if (!selected)
            throw std::runtime_error{"A page-backed CFG edge identity range could not be read: " +
                                     selected.error().message};
        return {selected->begin(), selected->end()};
    }

    /// Appends a non-owning fact after validating and rebasing its two text ranges.
    /// @param identity Source view whose strings remain live throughout this append.
    /// @return No value; the fixed row is committed after its text bytes.
    /// @errors Throws std::length_error when offsets or lengths exceed compact coordinates.
    void append_view(const SemanticCfgEdgeIdentityView& identity) {
        if (identity.stable_anchor.size() > std::numeric_limits<std::size_t>::max() -
                                                identity.canonical_identity.size())
            throw std::length_error{"CFG edge identity payload exceeds the host byte range"};
        const auto payload_size = identity.stable_anchor.size() + identity.canonical_identity.size();
        const auto anchor_offset = checked_count(text_.size());
        if (identity.stable_anchor.size() > std::numeric_limits<std::uint32_t>::max() ||
            identity.canonical_identity.size() > std::numeric_limits<std::uint32_t>::max() ||
            payload_size > std::numeric_limits<std::uint32_t>::max() - anchor_offset)
            throw std::length_error{"CFG edge identity payload exceeds compact text coordinates"};
        const auto anchor_size = checked_count(identity.stable_anchor.size());
        const auto canonical_offset = checked_count(text_.size() + identity.stable_anchor.size());
        const auto canonical_size = checked_count(identity.canonical_identity.size());
        rows_.reserve_for_append(1U);
        text_.reserve_for_append(payload_size);
        text_.append_range(identity.stable_anchor.begin(), identity.stable_anchor.end());
        text_.append_range(identity.canonical_identity.begin(), identity.canonical_identity.end());
        rows_.push_back(SemanticCfgEdgeIdentityRow{identity.function_index, identity.local_id, anchor_offset,
                                                   anchor_size, canonical_offset, canonical_size,
                                                   identity.stability});
    }

    /// Fixed owner-function, local-edge, text-range, and stability coordinates.
    SemanticRowTable<SemanticCfgEdgeIdentityRow> rows_;
    /// Stable digest and canonical collision-verification bytes.
    SemanticRowTable<char> text_;
};

/// Names an absolute or module-relative static storage range observed by one or more machine accesses.
struct SemanticGlobalStorageIdentity final {
    /// Versioned digest of the canonical module-relative or address-space-qualified range.
    std::string stable_anchor;
    /// Exact framed digest preimage retained for collision verification and provenance audits.
    std::string canonical_identity;
    /// Address space containing the represented bytes.
    std::string memory_space;
    /// Stable mapped module identity when the range falls inside a provider-supplied image mapping.
    std::optional<std::string> module_identity;
    /// Module-relative first byte when module_identity is present.
    std::optional<std::uint64_t> module_relative_start;
    /// Absolute first byte in the current image generation; retained for source display and legacy resolution.
    std::uint64_t absolute_start{};
    /// Number of bytes in the half-open storage range.
    std::uint64_t size_bytes{};
    /// Whether the range anchor uses module-relative coordinates or an absolute-address fallback.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};
    /// Source operation occurrences that accessed this interned range.
    std::vector<std::uint32_t> access_operation_occurrences;

    /// Compares stable coordinates and every exact access provenance handle.
    friend bool operator==(const SemanticGlobalStorageIdentity&, const SemanticGlobalStorageIdentity&) = default;
};

/// Fixed coordinates for one stable static-storage range; strings and access provenance remain in flat arenas.
struct SemanticGlobalStorageIdentityRow final {
    /// Offset and byte count of the stable digest in the shared text segment.
    std::uint32_t stable_anchor_offset{}, stable_anchor_size{};
    /// Offset and byte count of canonical collision-verification material in the shared text segment.
    std::uint32_t canonical_identity_offset{}, canonical_identity_size{};
    /// Interned low-cardinality address-space label index.
    std::uint32_t memory_space_index{};
    /// Interned module identity index when has_module_identity is set.
    std::uint32_t module_identity_index{};
    /// Offset and count of source operation handles in the flat access segment.
    std::uint64_t access_offset{}, access_count{};
    /// Module-relative and absolute first-byte coordinates.
    std::uint64_t module_relative_start{}, absolute_start{};
    /// Width of the half-open range in bytes.
    std::uint64_t size_bytes{};
    /// Explicit markers preserve optional module and RVA values, including zero.
    std::uint8_t has_module_identity{}, has_module_relative_start{};
    /// Relocation stability class for the durable range anchor.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};

    /// Compares every fixed coordinate and optional marker.
    friend bool operator==(const SemanticGlobalStorageIdentityRow&, const SemanticGlobalStorageIdentityRow&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticGlobalStorageIdentityRow>);

/// Describes one interned address-space or module-identity string in a table generation.
struct SemanticGlobalStorageStringRow final {
    /// Offset and byte length in the table's shared UTF-8 arena.
    std::uint32_t text_offset{}, text_size{};

    /// Compares the exact dictionary range.
    friend bool operator==(const SemanticGlobalStorageStringRow&, const SemanticGlobalStorageStringRow&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticGlobalStorageStringRow>);

/// Owns only the selected identity strings when their shared text arena uses evictable pages.
struct SemanticGlobalStorageIdentityTextPayload final {
    /// Stable digest bytes copied for one returned identity view.
    std::string stable_anchor;
    /// Canonical collision-verification preimage copied for one returned identity view.
    std::string canonical_identity;
    /// Interned address-space label copied for one returned identity view.
    std::string memory_space;
    /// Optional interned module identity copied for one returned identity view.
    std::string module_identity;
};

/// Non-owning view over one compact static-storage identity and its contributing accesses.
struct SemanticGlobalStorageIdentityView final {
    /// Stable digest and canonical collision-verification preimage.
    std::string_view stable_anchor, canonical_identity;
    /// Address-space label, interned once per table generation.
    std::string_view memory_space;
    /// Mapped module identity when present.
    std::optional<std::string_view> module_identity;
    /// Module-relative first byte when mapped.
    std::optional<std::uint64_t> module_relative_start;
    /// Absolute first byte in the current image generation.
    std::uint64_t absolute_start{}, size_bytes{};
    /// Whether coordinates survive image relocation.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};
    /// Source operation handles that access this interned range.
    std::span<const std::uint32_t> access_operation_occurrences;
    /// Owns access handles copied from evictable pages; empty for resident or contiguous-backed segments.
    std::shared_ptr<const std::vector<std::uint32_t>> access_page_copy;
    /// Owns selected strings copied from evictable text pages; empty for resident or contiguous-backed text.
    std::shared_ptr<const SemanticGlobalStorageIdentityTextPayload> text_page_copy;

    /// Materializes the public owning fact at API and snapshot boundaries.
    /// @return A standalone fact with independent strings and access vector.
    [[nodiscard]] SemanticGlobalStorageIdentity to_value() const {
        SemanticGlobalStorageIdentity result;
        result.stable_anchor = std::string{stable_anchor};
        result.canonical_identity = std::string{canonical_identity};
        result.memory_space = std::string{memory_space};
        if (module_identity)
            result.module_identity = std::string{*module_identity};
        result.module_relative_start = module_relative_start;
        result.absolute_start = absolute_start;
        result.size_bytes = size_bytes;
        result.stability = stability;
        result.access_operation_occurrences.assign(access_operation_occurrences.begin(),
                                                   access_operation_occurrences.end());
        return result;
    }
};

/// Stores canonical global-storage facts as fixed rows plus interned labels and flat provenance handles.
/// It remains the authoritative source for stable storage references; query postings only accelerate its lookup.
class SemanticGlobalStorageIdentityTable final {
public:
    /// Returns the number of interned storage ranges.
    /// @return Dense row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Returns whether this table contains no range facts.
    /// @return True when the dense row count is zero.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Returns fixed row and payload bytes currently supplied by external backing.
    /// @return Total mapped bytes across rows, dictionary, text, and access handles.
    [[nodiscard]] std::size_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + strings_.backed_bytes() + text_.backed_bytes() + accesses_.backed_bytes();
    }

    /// Reports whether every nonempty table segment uses immutable external backing.
    /// @return True when every nonempty segment is backed by its shared immutable mapping.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (strings_.empty() || strings_.is_backed()) &&
               (text_.empty() || text_.is_backed()) && (accesses_.empty() || accesses_.is_backed());
    }

    /// Returns logical resident vector capacity across all segments.
    /// @return Heap bytes; externally backed logical rows are excluded.
    [[nodiscard]] std::size_t resident_capacity_bytes() const noexcept {
        return rows_.capacity() * sizeof(SemanticGlobalStorageIdentityRow) +
               strings_.capacity() * sizeof(SemanticGlobalStorageStringRow) + text_.capacity() * sizeof(char) +
               accesses_.capacity() * sizeof(std::uint32_t);
    }

    /// Returns fixed payload byte size independent of its current backing.
    /// @return Exact row, dictionary, text, and provenance bytes.
    [[nodiscard]] std::size_t payload_bytes() const noexcept {
        return rows_.size() * sizeof(SemanticGlobalStorageIdentityRow) +
               strings_.size() * sizeof(SemanticGlobalStorageStringRow) + text_.size() * sizeof(char) +
               accesses_.size() * sizeof(std::uint32_t);
    }

    /// Returns a checked non-owning fact view.
    /// @param index Dense storage-range ordinal.
    /// @return Stable strings and access handles; page-backed payloads are copied into the returned view's owners.
    /// @errors Throws std::out_of_range or std::logic_error for invalid ranges and std::runtime_error when a paged
    /// row or access range cannot be read.
    [[nodiscard]] SemanticGlobalStorageIdentityView view(std::size_t index) const {
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A page-backed global-storage identity row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        if (row.memory_space_index >= strings_.size() ||
            (row.has_module_identity != 0U && row.module_identity_index >= strings_.size()) ||
            row.access_offset > accesses_.size() || row.access_count > accesses_.size() - row.access_offset)
            throw std::logic_error{"Global-storage row references an invalid dictionary or access range"};
        std::optional<std::string_view> module;
        std::string_view stable_anchor;
        std::string_view canonical_identity;
        std::string_view memory_space;
        std::shared_ptr<const SemanticGlobalStorageIdentityTextPayload> text_page_copy;
        if (text_.is_paged_backed()) {
            auto owned_text = std::make_shared<SemanticGlobalStorageIdentityTextPayload>();
            const auto copy_text = [&](std::uint32_t offset, std::uint32_t size, std::string& destination,
                                       std::string_view description) {
                auto selected = text_.read_range(static_cast<std::size_t>(offset),
                                                 static_cast<std::size_t>(size));
                if (!selected)
                    throw std::runtime_error{"Global-storage " + std::string{description} +
                                             " text could not be read: " + selected.error().message};
                destination.assign(selected->begin(), selected->end());
            };
            const auto copy_dictionary_text = [&](std::size_t dictionary_index, std::string& destination,
                                                  std::string_view description) {
                auto descriptor = strings_.read(dictionary_index);
                if (!descriptor)
                    throw std::runtime_error{"Global-storage " + std::string{description} +
                                             " descriptor could not be read: " + descriptor.error().message};
                if (descriptor->text_offset > text_.size() ||
                    descriptor->text_size > text_.size() - descriptor->text_offset)
                    throw std::logic_error{"Global-storage dictionary text exceeds its shared arena"};
                copy_text(descriptor->text_offset, descriptor->text_size, destination, description);
            };
            copy_text(row.stable_anchor_offset, row.stable_anchor_size, owned_text->stable_anchor,
                      "stable-anchor");
            copy_text(row.canonical_identity_offset, row.canonical_identity_size,
                      owned_text->canonical_identity, "canonical-identity");
            copy_dictionary_text(row.memory_space_index, owned_text->memory_space, "address-space");
            if (row.has_module_identity != 0U) {
                copy_dictionary_text(row.module_identity_index, owned_text->module_identity, "module-identity");
                module = owned_text->module_identity;
            }
            stable_anchor = owned_text->stable_anchor;
            canonical_identity = owned_text->canonical_identity;
            memory_space = owned_text->memory_space;
            text_page_copy = std::move(owned_text);
        } else {
            stable_anchor = text_range(row.stable_anchor_offset, row.stable_anchor_size);
            canonical_identity = text_range(row.canonical_identity_offset, row.canonical_identity_size);
            memory_space = dictionary_text(row.memory_space_index);
            if (row.has_module_identity != 0U)
                module = dictionary_text(row.module_identity_index);
        }
        std::shared_ptr<const std::vector<std::uint32_t>> access_page_copy;
        std::span<const std::uint32_t> accesses;
        if (row.access_count != 0U) {
            if (accesses_.is_paged_backed()) {
                auto access_rows = accesses_.read_range(static_cast<std::size_t>(row.access_offset),
                                                        static_cast<std::size_t>(row.access_count));
                if (!access_rows)
                    throw std::runtime_error{"Global-storage access provenance could not be read: " +
                                             access_rows.error().message};
                access_page_copy = std::make_shared<const std::vector<std::uint32_t>>(std::move(*access_rows));
                accesses = *access_page_copy;
            } else {
                const auto* access_data = accesses_.data();
                accesses = std::span<const std::uint32_t>{access_data + row.access_offset,
                                                          static_cast<std::size_t>(row.access_count)};
            }
        }
        return SemanticGlobalStorageIdentityView{
            stable_anchor, canonical_identity, memory_space, module,
            row.has_module_relative_start != 0U ? std::optional<std::uint64_t>{row.module_relative_start}
                                                : std::nullopt,
            row.absolute_start, row.size_bytes, row.stability, accesses, std::move(access_page_copy),
            std::move(text_page_copy)};
    }

    /// Materializes an owning fact for callers that require independent storage.
    /// @param index Dense storage-range ordinal.
    /// @return Compatibility value with copied labels and provenance handles.
    [[nodiscard]] SemanticGlobalStorageIdentity get(std::size_t index) const { return view(index).to_value(); }

    /// Provides the legacy indexed owning-value surface.
    /// @param index Dense storage-range ordinal.
    /// @return Materialized identity fact.
    [[nodiscard]] SemanticGlobalStorageIdentity operator[](std::size_t index) const { return get(index); }

    /// Encodes one owning fact into fixed rows and shared arenas.
    /// @param identity Stable global-storage identity to append.
    /// @return No value; it receives the next dense row ordinal.
    /// @errors Throws std::length_error when a text or arena range exceeds its 32-bit coordinates.
    void push_back(const SemanticGlobalStorageIdentity& identity) { append(identity); }

    /// Encodes one moved fact into fixed rows and shared arenas.
    /// @param identity Stable fact whose strings remain valid until this call returns.
    /// @return No value; payload is copied into the compact table.
    void push_back(SemanticGlobalStorageIdentity&& identity) { append(identity); }

    /// Appends a decoded batch and rebases every payload range into this generation.
    /// @param source Temporary decoded batch ordered after the existing rows.
    /// @return No value; canonical row order and stable identities are preserved.
    /// @sideeffects Clears resident source rows after successful copy; backed source tables remain immutable.
    void append_from(SemanticGlobalStorageIdentityTable& source) {
        if (this == &source || source.empty())
            return;
        rows_.reserve_for_append(source.size());
        for (std::size_t index = 0U; index < source.size(); ++index)
            append_view(source.view(index));
        if (!source.is_backed())
            source.clear();
    }

    /// Clears row and payload segments and releases any backing owners.
    /// @return No value; the table is empty and reusable.
    void clear() noexcept {
        rows_.clear();
        strings_.clear();
        text_.clear();
        accesses_.clear();
    }

    /// Releases ordinary capacity from empty segments.
    /// @return No value; nonempty facts and their backing are unchanged.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        strings_.release_empty_resident_capacity();
        text_.release_empty_resident_capacity();
        accesses_.release_empty_resident_capacity();
    }

    /// Exposes fixed rows to the shared spill owner.
    /// @return Mutable row segment before backing or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticGlobalStorageIdentityRow>& row_segment() noexcept { return rows_; }

    /// Exposes interned label descriptors to the shared spill owner.
    /// @return Mutable dictionary segment.
    [[nodiscard]] SemanticRowTable<SemanticGlobalStorageStringRow>& string_segment() noexcept { return strings_; }

    /// Exposes all label and identity bytes to the shared spill owner.
    /// @return Mutable UTF-8 payload segment.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_; }

    /// Exposes source access provenance to the shared spill owner.
    /// @return Mutable flat occurrence segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& access_segment() noexcept { return accesses_; }

private:
    /// Checks whether a host count fits compact snapshot coordinates.
    /// @param count Host row, byte, or dictionary count.
    /// @return Checked 32-bit count.
    /// @errors Throws std::length_error when count exceeds the row format.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Global-storage compact payload exceeds 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Returns a checked shared-text range.
    /// @param offset First text byte.
    /// @param length Byte length of the text.
    /// @return Non-owning UTF-8 view.
    /// @errors Throws std::logic_error when the range exceeds the arena.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t length) const {
        if (offset > text_.size() || length > text_.size() - offset)
            throw std::logic_error{"Global-storage text range exceeds its shared arena"};
        return length == 0U ? std::string_view{} : std::string_view{text_.data() + offset, length};
    }

    /// Resolves one interned label.
    /// @param index Dictionary index.
    /// @return Non-owning label view.
    /// @errors Throws std::out_of_range or std::logic_error for invalid dictionary ranges.
    [[nodiscard]] std::string_view dictionary_text(std::size_t index) const {
        const auto row_result = strings_.read(index);
        if (!row_result)
            throw std::runtime_error{"A page-backed global-storage string descriptor could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        return text_range(row.text_offset, row.text_size);
    }

    /// Finds or appends one repeated low-cardinality label.
    /// @param value Address-space or module identity to intern.
    /// @return Existing or newly assigned dictionary index.
    /// @errors Throws std::length_error if the label cannot be represented.
    std::uint32_t intern(std::string_view value) {
        for (std::uint32_t index = 0U; index < strings_.size(); ++index) {
            if (text_.is_paged_backed()) {
                const auto descriptor = strings_.read(index);
                if (!descriptor)
                    throw std::runtime_error{"Global-storage string descriptor could not be read: " +
                                             descriptor.error().message};
                if (descriptor->text_offset > text_.size() ||
                    descriptor->text_size > text_.size() - descriptor->text_offset)
                    throw std::logic_error{"Global-storage dictionary text exceeds its shared arena"};
                const auto selected = text_.read_range(descriptor->text_offset, descriptor->text_size);
                if (!selected)
                    throw std::runtime_error{"Global-storage interned label could not be read: " +
                                             selected.error().message};
                if (selected->size() == value.size() && std::ranges::equal(*selected, value))
                    return index;
            } else if (dictionary_text(index) == value) {
                return index;
            }
        }
        const auto offset = checked_count(text_.size());
        const auto length = checked_count(value.size());
        if (value.size() > std::numeric_limits<std::uint32_t>::max() - offset)
            throw std::length_error{"Global-storage interned label exceeds compact coordinates"};
        const auto index = checked_count(strings_.size());
        text_.reserve_for_append(value.size());
        strings_.reserve_for_append(1U);
        text_.append_range(value.begin(), value.end());
        strings_.push_back(SemanticGlobalStorageStringRow{offset, length});
        return index;
    }

    /// Appends a view by copying its text and flat access range into this table's arenas.
    /// @param fact Non-owning source fact whose ranges remain live during this call.
    /// @return No value; the row is appended after all payload coordinates are known.
    void append_view(const SemanticGlobalStorageIdentityView& fact) {
        // Interned labels share the same text arena, so append them before recording identity offsets.
        const auto memory_space = intern(fact.memory_space);
        const auto module_identity = fact.module_identity ? intern(*fact.module_identity) : 0U;
        if (fact.stable_anchor.size() > std::numeric_limits<std::size_t>::max() -
                                            fact.canonical_identity.size())
            throw std::length_error{"Global-storage identity payload size exceeds the host range"};
        const auto identity_text_bytes = fact.stable_anchor.size() + fact.canonical_identity.size();
        if (fact.stable_anchor.size() > std::numeric_limits<std::uint32_t>::max() ||
            fact.canonical_identity.size() > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Global-storage identity payload exceeds compact text coordinates"};
        const auto anchor_offset = checked_count(text_.size());
        if (identity_text_bytes > std::numeric_limits<std::uint32_t>::max() - anchor_offset)
            throw std::length_error{"Global-storage identity payload exceeds compact text coordinates"};
        const auto anchor_size = checked_count(fact.stable_anchor.size());
        const auto canonical_offset = checked_count(text_.size() + fact.stable_anchor.size());
        const auto canonical_size = checked_count(fact.canonical_identity.size());
        text_.reserve_for_append(identity_text_bytes);
        const auto access_offset = static_cast<std::uint64_t>(accesses_.size());
        accesses_.reserve_for_append(fact.access_operation_occurrences.size());
        rows_.reserve_for_append(1U);
        text_.append_range(fact.stable_anchor.begin(), fact.stable_anchor.end());
        text_.append_range(fact.canonical_identity.begin(), fact.canonical_identity.end());
        accesses_.append_range(fact.access_operation_occurrences.begin(), fact.access_operation_occurrences.end());
        rows_.push_back(SemanticGlobalStorageIdentityRow{
            anchor_offset, anchor_size, canonical_offset, canonical_size, memory_space, module_identity,
            access_offset, fact.access_operation_occurrences.size(), fact.module_relative_start.value_or(0U),
            fact.absolute_start, fact.size_bytes, static_cast<std::uint8_t>(fact.module_identity.has_value()),
            static_cast<std::uint8_t>(fact.module_relative_start.has_value()), fact.stability});
    }

    /// Flattens an owning compatibility value into a non-owning view for one append.
    /// @param identity Owning source fact.
    /// @return No value; all payload bytes move into table-owned segments by copy.
    void append(const SemanticGlobalStorageIdentity& identity) {
        const auto module_identity = identity.module_identity
                                         ? std::optional<std::string_view>{*identity.module_identity}
                                         : std::nullopt;
        append_view(SemanticGlobalStorageIdentityView{
            identity.stable_anchor, identity.canonical_identity, identity.memory_space, module_identity,
            identity.module_relative_start, identity.absolute_start, identity.size_bytes, identity.stability,
            identity.access_operation_occurrences});
    }

    /// Fixed storage range coordinates.
    SemanticRowTable<SemanticGlobalStorageIdentityRow> rows_;
    /// Interned address-space and module-name labels.
    SemanticRowTable<SemanticGlobalStorageStringRow> strings_;
    /// Stable digest, collision material, and dictionary string bytes.
    SemanticRowTable<char> text_;
    /// Source operation occurrences grouped by storage identity.
    SemanticRowTable<std::uint32_t> accesses_;
};

/// Resolves one durable CFG edge through the current Program Semantic Model generation.
struct StableGlobalDfgEdgeRef final {
    /// Stable owner-function identity used to find the current manifest row.
    std::string function_anchor;
    /// Exact current local-body content ID; rejects rebinding after body or ABI changes.
    std::string function_content_id;
    /// Canonical CFG edge occurrence digest, distinct for parallel outgoing and incoming routes.
    std::string edge_anchor;
    /// Graph-local edge ID retained as a compatibility fallback for older snapshots.
    GlobalDfgId local_id{};
};

/// Names a deduplicated static storage range without depending on the current graph installation or load base.
struct StableGlobalStorageRef final {
    /// Versioned content digest of the module-relative or exact absolute range.
    std::string storage_anchor;
    /// Exact canonical range preimage used to reject digest collisions and stale references.
    std::string canonical_identity;
    /// Indicates whether the reference survives image relocation or depends on an absolute address.
    SemanticIdentityStability stability{SemanticIdentityStability::absolute_fallback};
};

/// Stores members whose selected machine bits are proven identical in the represented model.
struct SemanticExactValueGroup final {
    /// Dense generation-local group identity.
    std::uint32_t id{};
    /// Occurrence indexes in this group; all members have compatible full-width identity evidence.
    std::vector<std::uint32_t> members;
};

/// Stores one exact-value identity group while its occurrence members live in a flat model-owned arena.
struct SemanticExactValueGroupRow final {
    /// Dense generation-local group identity.
    std::uint32_t id{};
    /// First member occurrence in ProgramSemanticModel::exact_value_group_members.
    std::uint64_t member_offset{};
    /// Number of contiguous member occurrence handles beginning at member_offset.
    std::uint64_t member_count{};

    /// Compares the stable group identity and range coordinates in the canonical row.
    friend bool operator==(const SemanticExactValueGroupRow&, const SemanticExactValueGroupRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticExactValueGroupRow>);

/// Names one policy-approved transfer rule for values in a shared semantic quantity domain.
/// The stable string spelling remains part of the snapshot and model identity; this compact code avoids storing a
/// heap-allocated string in every domain.
enum class SemanticDomainRuleKind : std::uint8_t {
    /// Same-width COPY transfers preserve the represented quantity.
    copy_same_width_bits,
    /// Floating-point addition/subtraction by a constant preserves quantity meaning.
    float_constant_quantity_update,
    /// Integer addition/subtraction by a constant preserves quantity meaning.
    integer_constant_quantity_update,
};

/// Stores one semantic quantity domain while its members and rule codes live in model-owned flat arenas.
struct SemanticDomainRow final {
    /// Dense generation-local domain identity.
    std::uint32_t id{};
    /// First value occurrence in ProgramSemanticModel::semantic_domain_members.
    std::uint64_t member_offset{};
    /// Number of contiguous value occurrence handles beginning at member_offset.
    std::uint64_t member_count{};
    /// First policy rule code in ProgramSemanticModel::semantic_domain_rules.
    std::uint64_t rule_offset{};
    /// Number of contiguous policy rule codes beginning at rule_offset.
    std::uint64_t rule_count{};

    /// Compares identity and both flat arena ranges in the canonical row.
    friend bool operator==(const SemanticDomainRow&, const SemanticDomainRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticDomainRow>);

/// Stores values that can represent one semantic quantity while retaining distinct bit-level identities.
/// This owning form is used at value-oriented boundaries; ProgramSemanticModel keeps compact rows and arenas.
struct SemanticDomain final {
    /// Dense generation-local domain identity.
    std::uint32_t id{};
    /// Value occurrence indexes associated by a policy-qualified transfer relation.
    std::vector<std::uint32_t> members;
    /// Stable rule names that justify the non-identity semantic transfer.
    std::vector<std::string> propagation_rules;
};

/// Identifies one semantic tag assignment independently of its machine spelling or source symbol.
struct SemanticTagAssignment final {
    /// Canonical client-defined tag, such as Ammo or Entity.
    std::string tag;
    /// Semantic-domain identity receiving the assignment.
    std::uint32_t semantic_domain{};
    /// Context limiting where the assignment applies, or UINT32_MAX for the whole model view.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Whether propagation follows only exact identity or an approved semantic policy.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};

    /// Compares the complete client-visible assignment value.
    friend bool operator==(const SemanticTagAssignment&, const SemanticTagAssignment&) = default;
};

/// Fixed row for one tag assignment; tag names are interned in a generation-local dictionary.
struct SemanticTagAssignmentRow final {
    /// Dictionary slot containing the canonical client tag.
    std::uint32_t tag_name_index{};
    /// Semantic-domain identity receiving the assignment.
    std::uint32_t semantic_domain{};
    /// Context limit, or UINT32_MAX when the assignment covers every context.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Strength controls whether uncertain assignment evidence may be propagated.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};

    /// Compares all fixed assignment coordinates.
    friend bool operator==(const SemanticTagAssignmentRow&, const SemanticTagAssignmentRow&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticTagAssignmentRow>);

/// Text range for one distinct canonical client tag in a table generation.
struct SemanticTagNameRow final {
    /// Offset and byte size in the shared tag-name UTF-8 arena.
    std::uint32_t text_offset{}, text_size{};

    /// Compares the interned tag-name range.
    friend bool operator==(const SemanticTagNameRow&, const SemanticTagNameRow&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticTagNameRow>);

/// Owns one semantic-tag label copied from the evictable text page cache.
struct SemanticTagAssignmentTextPayload final {
    /// Selected interned UTF-8 label.
    std::string tag;
};

/// View over one semantic tag assignment and its interned label.
struct SemanticTagAssignmentView final {
    /// Canonical client-defined tag, such as Ammo or Entity.
    std::string_view tag;
    /// Semantic-domain identity receiving the assignment.
    std::uint32_t semantic_domain{};
    /// Context limit, or UINT32_MAX when the assignment covers every context.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Strength controls whether uncertain assignment evidence may be propagated.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Owns the label if it was copied from an evictable page; empty for resident or contiguous-backed text.
    std::shared_ptr<const SemanticTagAssignmentTextPayload> text_page_copy;

    /// Materializes the owning assignment at API and snapshot compatibility boundaries.
    /// @return Independent string storage and unchanged numeric scope/strength fields.
    [[nodiscard]] SemanticTagAssignment to_value() const {
        return SemanticTagAssignment{std::string{tag}, semantic_domain, context_id, strength};
    }
};

/// Stores semantic-tag assignment facts as fixed rows, an interned label directory, and one shared text arena.
/// The row ordinal remains the snapshot/API handle; repeated client labels are stored once per generation.
class SemanticTagAssignmentTable final {
public:
    /// Returns the number of assigned semantic domains.
    /// @return Dense assignment row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether no semantic tags are assigned.
    /// @return True when the row segment is empty.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Returns exact row, dictionary, and UTF-8 payload bytes supplied by external backing.
    /// @return Total mapped bytes across all three segments.
    [[nodiscard]] std::size_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + names_.backed_bytes() + text_.backed_bytes();
    }

    /// Reports whether every populated segment uses immutable external backing.
    /// @return True when each nonempty row, dictionary, and text segment is backed.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (names_.empty() || names_.is_backed()) && (text_.empty() || text_.is_backed());
    }

    /// Returns ordinary vector capacity across the row, label, and text segments.
    /// @return Resident heap capacity in bytes; external mapping bytes are excluded.
    [[nodiscard]] std::size_t resident_capacity_bytes() const noexcept {
        return rows_.capacity() * sizeof(SemanticTagAssignmentRow) +
               names_.capacity() * sizeof(SemanticTagNameRow) + text_.capacity() * sizeof(char);
    }

    /// Returns exact compact payload size independent of segment backing.
    /// @return Row bytes plus distinct label descriptors and UTF-8 tag names.
    [[nodiscard]] std::size_t payload_bytes() const noexcept {
        return rows_.size() * sizeof(SemanticTagAssignmentRow) +
               names_.size() * sizeof(SemanticTagNameRow) + text_.size() * sizeof(char);
    }

    /// Reserves row capacity for a known-size snapshot batch or build.
    /// @param capacity Desired total row capacity, not an additional count.
    /// @return No value; backing rows are materialized before mutation when necessary.
    void reserve(std::size_t capacity) { rows_.reserve_for_append(capacity > size() ? capacity - size() : 0U); }

    /// Returns a checked non-owning assignment view.
    /// @param index Dense assignment ordinal.
    /// @return Numeric assignment fields and an interned tag-name view.
    /// @errors Throws std::out_of_range or std::logic_error for invalid indexes/ranges and std::runtime_error when
    /// a page-backed row or interned-name descriptor cannot be read.
    [[nodiscard]] SemanticTagAssignmentView view(std::size_t index) const {
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A page-backed semantic tag assignment row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        if (row.tag_name_index >= names_.size())
            throw std::logic_error{"Semantic tag row references an invalid interned-name index"};
        const auto name_result = names_.read(row.tag_name_index);
        if (!name_result)
            throw std::runtime_error{"A page-backed semantic tag-name row could not be read: " +
                                     name_result.error().message};
        const auto& name = *name_result;
        if (name.text_offset > text_.size() || name.text_size > text_.size() - name.text_offset)
            throw std::logic_error{"Semantic tag name points outside its shared text arena"};
        std::string_view tag;
        std::shared_ptr<const SemanticTagAssignmentTextPayload> text_page_copy;
        if (text_.is_paged_backed()) {
            auto copied_text = std::make_shared<SemanticTagAssignmentTextPayload>();
            copied_text->tag = copy_text_range(name.text_offset, name.text_size);
            tag = copied_text->tag;
            text_page_copy = std::move(copied_text);
        } else {
            tag = text_range(name.text_offset, name.text_size);
        }
        return SemanticTagAssignmentView{tag, row.semantic_domain, row.context_id, row.strength,
                                        std::move(text_page_copy)};
    }

    /// Materializes an owning assignment for long-lived callers.
    /// @param index Dense assignment ordinal.
    /// @return Public compatibility value with its own tag string.
    [[nodiscard]] SemanticTagAssignment get(std::size_t index) const { return view(index).to_value(); }

    /// Provides indexed compatibility access.
    /// @param index Dense assignment ordinal.
    /// @return Materialized assignment value.
    [[nodiscard]] SemanticTagAssignment operator[](std::size_t index) const { return get(index); }

    /// Materializes the first assignment for compatibility callers.
    /// @return First tag assignment.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticTagAssignment front() const { return get(0U); }

    /// Materializes the final assignment for compatibility callers.
    /// @return Last tag assignment.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticTagAssignment back() const { return get(size() - 1U); }

    /// Encodes one owning tag assignment into its row and interned-name arenas.
    /// @param assignment Client tag and the domain/context it qualifies.
    /// @return No value; its dense row follows earlier assignments.
    /// @errors Throws std::length_error when a name or arena range exceeds 32-bit coordinates.
    void push_back(const SemanticTagAssignment& assignment) {
        append_view(SemanticTagAssignmentView{assignment.tag, assignment.semantic_domain,
                                              assignment.context_id, assignment.strength});
    }

    /// Encodes a moved assignment into its row and interned-name arenas.
    /// @param assignment Source assignment whose tag remains valid until the call returns.
    /// @return No value; the label bytes are copied into the compact generation.
    void push_back(SemanticTagAssignment&& assignment) { push_back(assignment); }

    /// Appends a decoded batch while reusing duplicate labels and rebasing their text ranges.
    /// @param source Temporary row batch following the current assignment sequence.
    /// @return No value; existing and appended row ordinals remain stable.
    /// @sideeffects Clears resident source rows on success; a backed source generation remains immutable.
    void append_from(SemanticTagAssignmentTable& source) {
        if (this == &source || source.empty())
            return;
        rows_.reserve_for_append(source.size());
        for (std::size_t index = 0U; index < source.size(); ++index)
            append_view(source.view(index));
        if (!source.is_backed())
            source.clear();
    }

    /// Clears rows, interned labels, text bytes, and any backing owners.
    /// @return No value; the table is empty and reusable.
    void clear() noexcept {
        rows_.clear();
        names_.clear();
        text_.clear();
    }

    /// Releases ordinary capacity from empty segments after a spill.
    /// @return No value; populated rows and their immutable backing remain unchanged.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        names_.release_empty_resident_capacity();
        text_.release_empty_resident_capacity();
    }

    /// Exposes fixed assignment rows to the shared spill owner.
    /// @return Mutable row segment before backing or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticTagAssignmentRow>& row_segment() noexcept { return rows_; }
    /// Returns a read-only assignment row segment.
    /// @return Immutable compact assignment rows.
    [[nodiscard]] const SemanticRowTable<SemanticTagAssignmentRow>& row_segment() const noexcept { return rows_; }

    /// Exposes interned tag-name descriptors to the shared spill owner.
    /// @return Mutable dictionary segment.
    [[nodiscard]] SemanticRowTable<SemanticTagNameRow>& name_segment() noexcept { return names_; }
    /// Returns the interned tag-name dictionary for read-only inspection.
    /// @return Immutable label descriptors.
    [[nodiscard]] const SemanticRowTable<SemanticTagNameRow>& name_segment() const noexcept { return names_; }

    /// Exposes canonical tag-label bytes to the shared spill owner.
    /// @return Mutable UTF-8 text segment.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_; }
    /// Returns the canonical tag-label bytes for read-only inspection.
    /// @return Immutable shared UTF-8 arena.
    [[nodiscard]] const SemanticRowTable<char>& text_segment() const noexcept { return text_; }

private:
    /// Returns a checked interned-name view while its backing arena is contiguous.
    /// @param offset First byte in the shared text arena.
    /// @param size Number of bytes in the selected UTF-8 label.
    /// @return Non-owning label view.
    /// @errors Throws std::logic_error when the range is malformed or the arena is page-backed.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_.size() || size > text_.size() - offset)
            throw std::logic_error{"Semantic tag text range exceeds its shared arena"};
        if (text_.is_paged_backed())
            throw std::logic_error{"Semantic tag page-backed text requires an owning range copy"};
        return size == 0U ? std::string_view{} : std::string_view{text_.data() + offset, size};
    }

    /// Copies one interned label without retaining an evictable cache page.
    /// @param offset First byte in the shared text arena.
    /// @param size Number of bytes in the selected UTF-8 label.
    /// @return Independently owned label bytes.
    /// @errors Throws std::logic_error or std::runtime_error when the range is malformed or unavailable.
    [[nodiscard]] std::string copy_text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_.size() || size > text_.size() - offset)
            throw std::logic_error{"Semantic tag text range exceeds its shared arena"};
        const auto selected = text_.read_range(offset, size);
        if (!selected)
            throw std::runtime_error{"A page-backed semantic tag label could not be read: " +
                                     selected.error().message};
        return {selected->begin(), selected->end()};
    }

    /// Compares one interned label without allocating when the text arena is contiguous.
    /// @param name Interned-name descriptor selected from the directory.
    /// @param candidate Client-defined label being interned.
    /// @return True when the stored bytes exactly match the candidate.
    /// @errors Throws std::logic_error or std::runtime_error for malformed or unavailable text ranges.
    [[nodiscard]] bool tag_name_matches(const SemanticTagNameRow& name, std::string_view candidate) const {
        if (name.text_offset > text_.size() || name.text_size > text_.size() - name.text_offset)
            throw std::logic_error{"Semantic tag dictionary points outside its shared text arena"};
        if (name.text_size != candidate.size())
            return false;
        if (!text_.is_paged_backed())
            return text_range(name.text_offset, name.text_size) == candidate;
        const auto selected = text_.read_range(name.text_offset, name.text_size);
        if (!selected)
            throw std::runtime_error{"A page-backed semantic tag name could not be compared: " +
                                     selected.error().message};
        return selected->size() == candidate.size() && std::ranges::equal(*selected, candidate);
    }

    /// Checks that a host offset or text length fits the mapped 32-bit row format.
    /// @param count Host byte count.
    /// @return Compact coordinate.
    /// @errors Throws std::length_error when the coordinate exceeds UINT32_MAX.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic tag-name text exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Finds or inserts one repeated client-defined tag label.
    /// @param tag Canonical label to intern.
    /// @return Existing or newly assigned dictionary index.
    /// @errors Throws std::length_error when the dictionary or text arena exceeds compact coordinates.
    std::uint32_t intern(std::string_view tag) {
        for (std::uint32_t index = 0U; index < names_.size(); ++index) {
            const auto name_result = names_.read(index);
            if (!name_result)
                throw std::runtime_error{"A page-backed semantic tag-name row could not be read: " +
                                         name_result.error().message};
            const auto& name = *name_result;
            if (tag_name_matches(name, tag))
                return index;
        }
        const auto offset = checked_count(text_.size());
        if (tag.size() > std::numeric_limits<std::uint32_t>::max() - offset)
            throw std::length_error{"Semantic tag-name text exceeds compact coordinates"};
        const auto tag_size = checked_count(tag.size());
        const auto name_index = checked_count(names_.size());
        text_.reserve_for_append(tag.size());
        names_.reserve_for_append(1U);
        text_.append_range(tag.begin(), tag.end());
        names_.push_back(SemanticTagNameRow{offset, tag_size});
        return name_index;
    }

    /// Appends a non-owning assignment after its canonical tag label has a dictionary slot.
    /// @param assignment Source tag view whose label remains live until this call returns.
    /// @return No value; the fixed row references the interned name.
    void append_view(const SemanticTagAssignmentView& assignment) {
        const auto tag_name_index = intern(assignment.tag);
        rows_.reserve_for_append(1U);
        rows_.push_back(SemanticTagAssignmentRow{tag_name_index, assignment.semantic_domain,
                                                 assignment.context_id, assignment.strength});
    }

    /// Fixed assignment coordinates.
    SemanticRowTable<SemanticTagAssignmentRow> rows_;
    /// One row per distinct client tag in this generation.
    SemanticRowTable<SemanticTagNameRow> names_;
    /// UTF-8 bytes for interned client tag labels.
    SemanticRowTable<char> text_;
};

/// Defines which already-proven semantic relations may carry a client tag beyond its seed node.
struct SemanticTagPropagationPolicy final {
    /// Propagate through full-width exact bit identity groups.
    bool through_exact_bits{true};
    /// Propagate through policy-approved semantic quantity domains such as an integer counter update.
    bool through_semantic_domains{};
    /// Propagate through same-object relations; this never implies same-type propagation.
    bool through_same_object{};
    /// Propagate through explicit SameType facts; compatible-only evidence is excluded.
    bool through_same_type{};
    /// Preserve only MUST relations when true; MAY/HYPOTHESIS relations remain listed but do not carry the tag.
    bool require_must{true};
};

/// Names one client-supplied semantic tag seed on a content-qualified model occurrence.
struct SemanticTagSeed final {
    /// Canonical client label such as Ammo, Entity, or FileHandle.
    std::string tag;
    /// Value or operation occurrence chosen by the client as the tag's initial evidence point.
    std::uint32_t occurrence{};
    /// Optional context limiting the seed, or UINT32_MAX for every execution context.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
};

/// Records one node-level tag binding and the seed that justifies its propagation.
struct SemanticTagBinding final {
    /// Canonical client label copied from a requested seed.
    std::string tag;
    /// Occurrence that receives the scoped tag in this immutable overlay.
    std::uint32_t occurrence{};
    /// Context limiting this binding, or UINT32_MAX for all contexts.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Evidence strength of the path from seed to occurrence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Original user-selected seed occurrence.
    std::uint32_t seed_occurrence{};
    /// Relation class that justified propagation; seed bindings use exact_bits as the identity path.
    SemanticRelationKind propagation_relation{SemanticRelationKind::exact_bits};
};

/// Stores tag propagation results separately from the immutable machine-derived model generation.
struct SemanticTagOverlay final {
    /// Model generation this client-owned overlay was derived from.
    std::string model_id;
    /// Deterministically ordered scoped tag bindings with their seed provenance.
    std::vector<SemanticTagBinding> bindings;
};

/// Stores one dynamic address term in an affine field path.
struct SemanticAddressIndexTerm final {
    /// Value occurrence supplying the array or table index.
    std::uint32_t index_occurrence{};
    /// Signed byte stride multiplied by this index.
    std::int64_t stride_bytes{};
};

/// Names the interpretation evidence collected for one value without selecting a source declaration.
enum class SemanticTypeKind : std::uint8_t {
    /// No narrower interpretation is supported by current evidence.
    unknown_bits,
    /// Integer arithmetic, comparison-operand, or bit-pattern use evidence.
    integer,
    /// IEEE or architecture-specific floating-point use evidence.
    floating_point,
    /// Data address use evidence, with pointee type left as an independent variable.
    data_pointer,
    /// Code address use evidence from a call or branch target role.
    code_pointer,
    /// Vector or lane use evidence without an invented source vector declaration.
    vector_value,
    /// Aggregate or byte-layout use evidence from memory operations.
    aggregate,
    /// Predicate or condition value produced by comparisons or Boolean operations.
    boolean_value,
};

/// States whether one type fact describes a produced alternative or a consumer requirement.
enum class SemanticTypeBoundKind : std::uint8_t {
    /// Historical observation whose direction was not persisted; retain symmetric propagation when loading it.
    legacy_symmetric,
    /// A lower alternative is assignable to downstream values along the directed machine transfer.
    lower_alternative,
    /// An upper requirement flows backward from the constrained value to its producers.
    upper_requirement,
};

/// Names the pointee-memory capability demanded when a value is used as an access address.
enum class SemanticPointerAccessCapability : std::uint8_t {
    /// This type fact constrains a pointer's data address but does not carry a pointee access effect.
    none,
    /// A memory read requires the pointed-to location to be readable along this contextual route.
    read_pointee,
    /// A memory write requires the pointed-to location to be writable along this contextual route.
    write_pointee,
};

/// Maximum node budget accepted for one query-built regular type graph.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_node_budget{4096U};
/// Maximum edge budget accepted for one query-built regular type graph.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_edge_budget{16384U};
/// Maximum machine type-use facts attached to one query-built regular type graph.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_type_evidence_budget{65536U};
/// Maximum type-assignability pointer alternatives examined and returned by one regular type-graph query.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_type_constraint_budget{16384U};
/// Maximum packed-bit mapping rows copied or compared by one recursive regular-type constraint query.
inline constexpr std::uint32_t semantic_regular_type_graph_maximum_constraint_mapping_rows{1048576U};

/// Preserves one machine-use constraint and the provenance needed to explain it.
struct SemanticTypeEvidence final {
    /// Occurrence whose interpretation is constrained.
    std::uint32_t subject_occurrence{};
    /// Machine-use category supported by this evidence site.
    SemanticTypeKind kind{SemanticTypeKind::unknown_bits};
    /// Machine bit width consumed or produced by the evidence site.
    std::uint32_t bit_width{};
    /// Source instruction or access establishing the use.
    std::uint32_t provenance_occurrence{};
    /// Strength of the interpretation in its machine context.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context ID qualifying conditional uses, or UINT32_MAX when no context was recovered.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Directional constraint polarity; legacy rows preserve the pre-v30 symmetric interpretation.
    SemanticTypeBoundKind bound_kind{SemanticTypeBoundKind::legacy_symmetric};
    /// Pointee read/write requirement carried by pointer-use evidence, or none for ordinary type observations.
    SemanticPointerAccessCapability pointer_capability{SemanticPointerAccessCapability::none};
};

/// Classifies how one source value participates at a machine operation or resolved interprocedural boundary.
enum class SemanticUseRole : std::uint8_t {
    /// Value occupies an ordinary Low P-code input slot whose more specific role is not modeled.
    operation_operand,
    /// Value computes the address read by a LOAD or written by a STORE.
    memory_address,
    /// Value supplies the payload written by a STORE.
    memory_write_value,
    /// Value is the result materialized by a LOAD from the addressed memory range.
    memory_read_value,
    /// Value computes the target of a CALL or CALLIND.
    call_target,
    /// Caller value is transferred into one exact callee entry by a resolved ABI binding.
    call_argument,
    /// Callee value is selected as the result crossing a matched return boundary.
    returned_value,
    /// Value selects a BRANCH or CBRANCH destination.
    branch_target,
    /// Value controls whether a CBRANCH takes its selected edge.
    branch_condition,
    /// Value supplies one alternative of a PHI-like merge.
    phi_alternative,
    /// Value is explicitly related to an asynchronous callback's captured context entry.
    callback_context,
    /// Value is explicitly related to an asynchronous callback's dispatched event entry.
    callback_event,
};

/// Retains one value-use role with exact source, boundary, range, context, and relation provenance.
struct SemanticUseObservation final {
    /// Value occurrence that occupies or supplies this role.
    std::uint32_t subject_occurrence{};
    /// Operation, merge result, or call-boundary occurrence that establishes the role.
    std::uint32_t provenance_occurrence{};
    /// Machine or interprocedural role assigned from graph facts, never from a source declaration.
    SemanticUseRole role{SemanticUseRole::operation_operand};
    /// Low P-code operand ordinal for a local operation role, absent for roles derived only from a boundary fact.
    std::optional<std::uint32_t> operation_input_ordinal;
    /// ABI argument ordinal when the exact value-storage-to-profile-slot mapping is available from graph facts.
    std::optional<std::uint32_t> abi_argument_ordinal;
    /// Related value occurrence, such as a callee entry or the other endpoint of a PHI/call relation.
    std::optional<std::uint32_t> related_occurrence;
    /// Relation-table row that proves an interprocedural or PHI role; absent for direct local operand uses.
    std::optional<std::uint32_t> relation_index;
    /// Subject bit interval when the role names a proper slice rather than the complete value.
    std::optional<SemanticBitRange> subject_bits;
    /// Storage width of the value in bits, or zero when the graph does not provide a bounded width.
    std::uint32_t bit_width{};
    /// Context qualifying this particular role, or UINT32_MAX when the source facts are unconditional/unknown.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Certainty of the role relation, kept distinct from the value's inferred source type.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};

    /// Compares every provenance and context coordinate so distinct call alternatives remain separate.
    friend bool operator==(const SemanticUseObservation&, const SemanticUseObservation&) = default;
};

/// Describes one canonical byte/bit slot in a machine-observed aggregate layout candidate.
struct SemanticObservedLayoutField final {
    /// Signed byte displacement from the candidate view's current origin.
    std::int64_t byte_offset{};
    /// Physical byte width accessed by the contributing LOAD or STORE operations.
    std::uint32_t access_width_bytes{};
    /// One contiguous physical memory range; absent for whole accesses and physically scattered lanes.
    std::optional<SemanticBitRange> logical_bits;
    /// Paired value/memory coordinates when the logical value range differs from its physical interval or scatters.
    std::vector<SemanticBitRangeMapping> bit_mappings;
    /// Canonically ordered affine index strides; the index values remain in field provenance rows.
    std::vector<std::int64_t> index_strides;
    /// Distinct machine-use interpretations observed for the accessed contents, if any.
    std::vector<SemanticTypeKind> value_kinds;
    /// Whether at least one read observation contributes to this slot.
    bool read_observed{};
    /// Whether at least one write observation contributes to this slot.
    bool write_observed{};

    /// Compares the full observed slot description, not a guessed source-language declaration.
    friend bool operator==(const SemanticObservedLayoutField&, const SemanticObservedLayoutField&) = default;
};

/// Deduplicates object views with the same observed layout while explicitly avoiding nominal type equality claims.
struct SemanticObservedLayoutShape final {
    /// Dense generation-local candidate identity.
    std::uint32_t id{};
    /// Canonically ordered byte/bit slots observed across all member views.
    std::vector<SemanticObservedLayoutField> fields;
    /// Object views with exactly this observed field signature; their runtime and type identities remain separate.
    std::vector<std::uint32_t> object_groups;
    /// Source field rows supporting this deduplicated shape, sorted by model field index.
    std::vector<std::uint32_t> support_field_indexes;
    /// True only when every member object view has no known unresolved owner/path frontier.
    bool all_member_groups_complete{};

    /// Compares the full observed signature, provenance membership, and its completeness claim.
    friend bool operator==(const SemanticObservedLayoutShape&, const SemanticObservedLayoutShape&) = default;
};

/// Fixed row for one observed machine-access slot inside a deduplicated layout shape.
struct SemanticObservedLayoutFieldRow final {
    /// Signed byte displacement from the candidate view's current origin.
    std::int64_t byte_offset{};
    /// Physical byte width accessed by contributing LOAD or STORE operations.
    std::uint32_t access_width_bytes{};
    /// First value-to-memory bit mapping in the table-wide mapping segment.
    std::uint32_t bit_mapping_offset{};
    /// Number of value-to-memory bit mappings for this slot.
    std::uint32_t bit_mapping_count{};
    /// First affine index stride in the table-wide stride segment.
    std::uint32_t index_stride_offset{};
    /// Number of affine index strides for this slot.
    std::uint32_t index_stride_count{};
    /// First observed machine-use kind in the table-wide type-kind segment.
    std::uint32_t value_kind_offset{};
    /// Number of distinct observed machine-use kinds for this slot.
    std::uint32_t value_kind_count{};
    /// Inclusive start of an exact logical bit interval when one was observed.
    std::uint32_t logical_bits_begin{};
    /// Exclusive end of an exact logical bit interval when one was observed.
    std::uint32_t logical_bits_end{};
    /// Whether the row carries an exact contiguous logical bit interval.
    std::uint8_t has_logical_bits{};
    /// Whether a source LOAD contributes to the slot.
    std::uint8_t read_observed{};
    /// Whether a source STORE contributes to the slot.
    std::uint8_t write_observed{};
};

/// Fixed row for one observed-layout signature and its three flat membership ranges.
struct SemanticObservedLayoutShapeRow final {
    /// Dense generation-local candidate identity retained by the public snapshot contract.
    std::uint32_t id{};
    /// First slot row in the table-wide observed-field segment.
    std::uint32_t field_offset{};
    /// Number of canonical slots in this layout signature.
    std::uint32_t field_count{};
    /// First member object view in the table-wide object-membership segment.
    std::uint32_t object_group_offset{};
    /// Number of object views sharing this exact observed signature.
    std::uint32_t object_group_count{};
    /// First supporting field row in the table-wide provenance-membership segment.
    std::uint32_t support_field_offset{};
    /// Number of distinct supporting field rows.
    std::uint32_t support_field_count{};
    /// True only when every member object view has no unresolved owner/path frontier.
    std::uint8_t all_member_groups_complete{};
};

/// Lazy view over one canonical slot and its flattened descriptive arrays.
struct SemanticObservedLayoutFieldFactView final {
    /// Signed byte displacement from the candidate view's current origin.
    std::int64_t byte_offset{};
    /// Physical byte width accessed by contributing LOAD or STORE operations.
    std::uint32_t access_width_bytes{};
    /// One contiguous logical value range, absent for whole or scattered accesses.
    std::optional<SemanticBitRange> logical_bits;
    /// Paired logical and physical bit intervals for packed/scattered slots.
    SemanticRowRangeView<SemanticBitRangeMapping> bit_mappings;
    /// Canonically ordered affine index strides; index values remain in field provenance.
    SemanticRowRangeView<std::int64_t> index_strides;
    /// Distinct machine-use interpretations observed for slot contents.
    SemanticRowRangeView<SemanticTypeKind> value_kinds;
    /// Whether at least one read observation contributes to this slot.
    bool read_observed{};
    /// Whether at least one write observation contributes to this slot.
    bool write_observed{};

    /// Copies the compact view into the existing owning public fact shape.
    /// @return Independent field row with owning mapping, stride, and kind vectors.
    [[nodiscard]] SemanticObservedLayoutField to_value() const {
        return SemanticObservedLayoutField{byte_offset, access_width_bytes, logical_bits,
                                           {bit_mappings.begin(), bit_mappings.end()},
                                           {index_strides.begin(), index_strides.end()},
                                           {value_kinds.begin(), value_kinds.end()},
                                           read_observed, write_observed};
    }
};

/// Checked lazy view over one shape row and its flat field/provenance memberships.
struct SemanticObservedLayoutShapeFactView final {
    /// Dense generation-local candidate identity.
    std::uint32_t id{};
    /// Whether every member object view is free of a known unresolved path or field frontier.
    bool all_member_groups_complete{};
    /// Canonical slot rows owned by this shape; page-backed rows are copied one at a time by the range iterator.
    /// Borrowed contiguous rows remain valid for the owning table generation.
    SemanticRowRangeView<SemanticObservedLayoutFieldRow> fields;
    /// Object views sharing the signature; membership does not imply SameType.
    SemanticRowRangeView<std::uint32_t> object_groups;
    /// Source field rows supporting the signature.
    SemanticRowRangeView<std::uint32_t> support_field_indexes;
    /// Lazy payload arenas used by the slot rows above; page-backed iteration never pins a frame.
    /// Each selected range retains the page-source descriptor independently of this fact-view object.
    SemanticRowRangeView<SemanticBitRangeMapping> bit_mapping_arena;
    SemanticRowRangeView<std::int64_t> index_stride_arena;
    SemanticRowRangeView<SemanticTypeKind> value_kind_arena;

    /// Resolves one slot row into its exact non-owning payload ranges.
    /// @param index Dense slot ordinal inside this shape.
    /// @return Slot coordinates with lazy ranges retaining their source without pinning page frames.
    /// @errors Throws std::out_of_range for a missing slot and std::logic_error for an invalid range.
    [[nodiscard]] SemanticObservedLayoutFieldFactView field(std::size_t index) const {
        if (index >= fields.size())
            throw std::out_of_range{"Observed-layout field view index is out of range"};
        const auto row = fields[index];
        const auto checked_payload = [](auto arena, std::uint32_t offset, std::uint32_t count,
                                        std::string_view label) {
            if (offset > arena.size() || count > arena.size() - offset)
                throw std::logic_error{std::string{"Observed-layout field has an invalid "} +
                                       std::string{label} + " range"};
            return count == 0U ? decltype(arena){} : arena.subrange(offset, count);
        };
        if (row.has_logical_bits > 1U || row.read_observed > 1U || row.write_observed > 1U ||
            (row.has_logical_bits != 0U && row.logical_bits_begin >= row.logical_bits_end))
            throw std::logic_error{"Observed-layout field row has invalid scalar flags or bit coordinates"};
        return SemanticObservedLayoutFieldFactView{
            row.byte_offset, row.access_width_bytes,
            row.has_logical_bits != 0U
                ? std::optional<SemanticBitRange>{SemanticBitRange{row.logical_bits_begin,
                                                                    row.logical_bits_end}}
                : std::nullopt,
            checked_payload(bit_mapping_arena, row.bit_mapping_offset, row.bit_mapping_count, "bit-mapping"),
            checked_payload(index_stride_arena, row.index_stride_offset, row.index_stride_count, "stride"),
            checked_payload(value_kind_arena, row.value_kind_offset, row.value_kind_count, "type-kind"),
            row.read_observed != 0U, row.write_observed != 0U};
    }

    /// Materializes one compatibility shape without changing the canonical table.
    /// @return Owning layout shape with independent vectors.
    [[nodiscard]] SemanticObservedLayoutShape to_value() const {
        SemanticObservedLayoutShape result;
        result.id = id;
        result.all_member_groups_complete = all_member_groups_complete;
        result.object_groups.assign(object_groups.begin(), object_groups.end());
        result.support_field_indexes.assign(support_field_indexes.begin(), support_field_indexes.end());
        result.fields.reserve(fields.size());
        for (std::size_t index = 0U; index < fields.size(); ++index)
            result.fields.push_back(field(index).to_value());
        return result;
    }
};

/// Stores observed-layout shape facts as fixed rows and flat slot, membership, and bit/type payload segments.
/// Shape headers and numeric payloads may be independently page-backed; snapshot/API boundaries retain the prior
/// nested owning representation while internal ranges remain lazy and do not pin evictable pages.
class SemanticObservedLayoutShapeTable final {
public:
    /// Returns the number of deduplicated layout signatures.
    /// @return Dense shape row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether no layout signatures are present.
    /// @return True when the fixed shape-row segment is empty.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether every nonempty segment uses immutable external backing.
    /// @return True when all populated rows, memberships, and payloads are backed together.
    [[nodiscard]] bool is_backed() const noexcept {
        return (rows_.empty() || rows_.is_backed()) && (fields_.empty() || fields_.is_backed()) &&
               (object_groups_.empty() || object_groups_.is_backed()) &&
               (support_fields_.empty() || support_fields_.is_backed()) &&
               (bit_mappings_.empty() || bit_mappings_.is_backed()) &&
               (index_strides_.empty() || index_strides_.is_backed()) &&
               (value_kinds_.empty() || value_kinds_.is_backed());
    }

    /// Returns exact bytes provided by immutable external backing.
    /// @return Sum of all seven mapped row/payload segments.
    [[nodiscard]] std::size_t backed_bytes() const noexcept {
        std::size_t total{};
        for (const auto bytes : {rows_.backed_bytes(), fields_.backed_bytes(), object_groups_.backed_bytes(),
                                 support_fields_.backed_bytes(), bit_mappings_.backed_bytes(),
                                 index_strides_.backed_bytes(), value_kinds_.backed_bytes()})
            total = saturated_add(total, bytes);
        return total;
    }

    /// Reports resident vector capacity for every fixed row and flat payload segment.
    /// @return Heap capacity bytes; mapped bytes are excluded.
    [[nodiscard]] std::size_t resident_capacity_bytes() const noexcept {
        std::size_t total{};
        total = saturated_add(total, saturated_multiply(rows_.capacity(), sizeof(SemanticObservedLayoutShapeRow)));
        total = saturated_add(total, saturated_multiply(fields_.capacity(), sizeof(SemanticObservedLayoutFieldRow)));
        total = saturated_add(total, saturated_multiply(object_groups_.capacity(), sizeof(std::uint32_t)));
        total = saturated_add(total, saturated_multiply(support_fields_.capacity(), sizeof(std::uint32_t)));
        total = saturated_add(total, saturated_multiply(bit_mappings_.capacity(), sizeof(SemanticBitRangeMapping)));
        total = saturated_add(total, saturated_multiply(index_strides_.capacity(), sizeof(std::int64_t)));
        total = saturated_add(total, saturated_multiply(value_kinds_.capacity(), sizeof(SemanticTypeKind)));
        return total;
    }

    /// Returns exact compact payload bytes independent of current backing.
    /// @return Fixed row, membership, and nested-slot bytes.
    [[nodiscard]] std::size_t payload_bytes() const noexcept {
        std::size_t total{};
        total = saturated_add(total, saturated_multiply(rows_.size(), sizeof(SemanticObservedLayoutShapeRow)));
        total = saturated_add(total, saturated_multiply(fields_.size(), sizeof(SemanticObservedLayoutFieldRow)));
        total = saturated_add(total, saturated_multiply(object_groups_.size(), sizeof(std::uint32_t)));
        total = saturated_add(total, saturated_multiply(support_fields_.size(), sizeof(std::uint32_t)));
        total = saturated_add(total, saturated_multiply(bit_mappings_.size(), sizeof(SemanticBitRangeMapping)));
        total = saturated_add(total, saturated_multiply(index_strides_.size(), sizeof(std::int64_t)));
        total = saturated_add(total, saturated_multiply(value_kinds_.size(), sizeof(SemanticTypeKind)));
        return total;
    }

    /// Returns one checked shape view whose flat payload ranges retain this table's storage descriptors.
    /// @param index Dense layout-shape ordinal.
    /// @return Shape coordinates and flat payload ranges.
    /// @errors Throws std::out_of_range for a missing row, std::logic_error for malformed payload ranges, and
    /// std::runtime_error when a page-backed row cannot be read.
    [[nodiscard]] SemanticObservedLayoutShapeFactView view(std::size_t index) const {
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"An observed-layout shape row could not be read: " + row_result.error().message};
        const auto& row = *row_result;
        if (row.all_member_groups_complete > 1U)
            throw std::logic_error{"Observed-layout shape has an invalid completeness flag"};
        return SemanticObservedLayoutShapeFactView{
            row.id, row.all_member_groups_complete != 0U,
            checked_slice(fields_, row.field_offset, row.field_count),
            checked_slice(object_groups_, row.object_group_offset, row.object_group_count),
            checked_slice(support_fields_, row.support_field_offset, row.support_field_count),
            full_range(bit_mappings_), full_range(index_strides_), full_range(value_kinds_)};
    }

    /// Materializes one owning compatibility shape.
    /// @param index Dense layout-shape ordinal.
    /// @return Existing public nested value shape.
    [[nodiscard]] SemanticObservedLayoutShape get(std::size_t index) const { return view(index).to_value(); }

    /// Provides the legacy indexed owning-value surface.
    /// @param index Dense layout-shape ordinal.
    /// @return Materialized observed layout.
    [[nodiscard]] SemanticObservedLayoutShape operator[](std::size_t index) const { return get(index); }

    /// Encodes one owning shape into fixed rows and flat payload segments.
    /// @param shape Canonical observed shape appended after prior rows.
    /// @return No value; its dense ID and memberships are preserved.
    /// @errors Throws std::length_error when a segment range exceeds compact 32-bit coordinates.
    void push_back(const SemanticObservedLayoutShape& shape) {
        const auto field_offset = checked_count(fields_.size());
        const auto field_count = checked_count(shape.fields.size());
        const auto object_offset = checked_count(object_groups_.size());
        const auto object_count = checked_count(shape.object_groups.size());
        const auto support_offset = checked_count(support_fields_.size());
        const auto support_count = checked_count(shape.support_field_indexes.size());
        const auto append_count = [&](std::size_t current, std::size_t additional) {
            if (current > std::numeric_limits<std::uint32_t>::max() ||
                additional > std::numeric_limits<std::uint32_t>::max() - current)
                throw std::length_error{"Observed-layout payload exceeds compact 32-bit coordinates"};
        };
        append_count(fields_.size(), shape.fields.size());
        append_count(object_groups_.size(), shape.object_groups.size());
        append_count(support_fields_.size(), shape.support_field_indexes.size());
        std::size_t total_mappings{};
        std::size_t total_strides{};
        std::size_t total_kinds{};
        const auto accumulate_payload = [](std::size_t& total, std::size_t additional) {
            if (total > std::numeric_limits<std::uint32_t>::max() ||
                additional > std::numeric_limits<std::uint32_t>::max() - total)
                throw std::length_error{"Observed-layout nested payload exceeds compact coordinates"};
            total += additional;
        };
        for (const auto& field : shape.fields) {
            accumulate_payload(total_mappings, field.bit_mappings.size());
            accumulate_payload(total_strides, field.index_strides.size());
            accumulate_payload(total_kinds, field.value_kinds.size());
        }
        append_count(bit_mappings_.size(), total_mappings);
        append_count(index_strides_.size(), total_strides);
        append_count(value_kinds_.size(), total_kinds);
        fields_.reserve_for_append(shape.fields.size());
        object_groups_.reserve_for_append(shape.object_groups.size());
        support_fields_.reserve_for_append(shape.support_field_indexes.size());
        bit_mappings_.reserve_for_append(total_mappings);
        index_strides_.reserve_for_append(total_strides);
        value_kinds_.reserve_for_append(total_kinds);
        SemanticObservedLayoutShapeRow shape_row{
            shape.id, field_offset, field_count, object_offset, object_count,
            support_offset, support_count, static_cast<std::uint8_t>(shape.all_member_groups_complete)};
        for (const auto& field : shape.fields) {
            const auto mapping_offset = checked_count(bit_mappings_.size());
            const auto mapping_count = checked_count(field.bit_mappings.size());
            const auto stride_offset = checked_count(index_strides_.size());
            const auto stride_count = checked_count(field.index_strides.size());
            const auto kind_offset = checked_count(value_kinds_.size());
            const auto kind_count = checked_count(field.value_kinds.size());
            SemanticObservedLayoutFieldRow field_row;
            field_row.byte_offset = field.byte_offset;
            field_row.access_width_bytes = field.access_width_bytes;
            field_row.bit_mapping_offset = mapping_offset;
            field_row.bit_mapping_count = mapping_count;
            field_row.index_stride_offset = stride_offset;
            field_row.index_stride_count = stride_count;
            field_row.value_kind_offset = kind_offset;
            field_row.value_kind_count = kind_count;
            field_row.has_logical_bits = field.logical_bits.has_value();
            if (field.logical_bits) {
                field_row.logical_bits_begin = field.logical_bits->begin_bit;
                field_row.logical_bits_end = field.logical_bits->end_bit;
            }
            field_row.read_observed = field.read_observed;
            field_row.write_observed = field.write_observed;
            fields_.push_back(field_row);
            bit_mappings_.append_range(field.bit_mappings.begin(), field.bit_mappings.end());
            index_strides_.append_range(field.index_strides.begin(), field.index_strides.end());
            value_kinds_.append_range(field.value_kinds.begin(), field.value_kinds.end());
        }
        object_groups_.append_range(shape.object_groups.begin(), shape.object_groups.end());
        support_fields_.append_range(shape.support_field_indexes.begin(), shape.support_field_indexes.end());
        rows_.push_back(shape_row);
    }

    /// Encodes a moved decoded shape without retaining its nested vector allocations.
    /// @param shape Temporary decoded value whose vectors are copied into flat segments.
    /// @return No value; the caller may release the source value immediately after append.
    void push_back(SemanticObservedLayoutShape&& shape) { push_back(static_cast<const SemanticObservedLayoutShape&>(shape)); }

    /// Appends a decoded shape table while rebasing all fixed and nested ranges.
    /// @param source Temporary shape rows following the destination's existing IDs.
    /// @return No value; source storage is released after a successful resident append.
    /// @sideeffects Clears resident source rows after a successful append while retaining reusable empty capacity;
    ///              backed sources remain immutable and attached to their mapping.
    void append_from(SemanticObservedLayoutShapeTable& source) {
        if (this == &source || source.empty())
            return;
        rows_.reserve_for_append(source.size());
        for (std::size_t index = 0U; index < source.size(); ++index)
            append_view(source.view(index));
        if (!source.is_backed())
            source.clear();
    }

    /// Replaces the table from a canonical build staging vector and releases each nested row after copying.
    /// @param source Build-owned values in stable dense ID order.
    /// @return No value; this table owns compact copies and source staging is empty.
    void assign_from(std::vector<SemanticObservedLayoutShape>& source) {
        clear();
        rows_.reserve_for_append(source.size());
        for (auto& shape : source) {
            push_back(shape);
            shape = {};
        }
        std::vector<SemanticObservedLayoutShape>{}.swap(source);
    }

    /// Clears every row and nested payload segment.
    /// @return No value; the table is empty and reusable.
    void clear() noexcept {
        rows_.clear();
        fields_.clear();
        object_groups_.clear();
        support_fields_.clear();
        bit_mappings_.clear();
        index_strides_.clear();
        value_kinds_.clear();
    }

    /// Releases ordinary capacity from empty segments after a successful spill.
    /// @return No value; populated rows and immutable backing remain unchanged.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        fields_.release_empty_resident_capacity();
        object_groups_.release_empty_resident_capacity();
        support_fields_.release_empty_resident_capacity();
        bit_mappings_.release_empty_resident_capacity();
        index_strides_.release_empty_resident_capacity();
        value_kinds_.release_empty_resident_capacity();
    }

    /// Exposes fixed shape rows to the shared spill owner.
    /// @return Mutable segment before backing or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticObservedLayoutShapeRow>& row_segment() noexcept { return rows_; }
    /// Returns fixed shape rows for read-only inspection.
    /// @return Immutable shape-row segment.
    [[nodiscard]] const SemanticRowTable<SemanticObservedLayoutShapeRow>& row_segment() const noexcept { return rows_; }
    /// Exposes canonical slot rows to the shared spill owner.
    /// @return Mutable segment before backing or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticObservedLayoutFieldRow>& field_segment() noexcept { return fields_; }
    /// Provides canonical slot rows for read-only inspection.
    /// @return Immutable observed-slot segment.
    [[nodiscard]] const SemanticRowTable<SemanticObservedLayoutFieldRow>& field_segment() const noexcept { return fields_; }
    /// Exposes object-view memberships to the shared spill owner.
    /// @return Mutable 32-bit object-group membership segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& object_group_segment() noexcept { return object_groups_; }
    /// Provides object-view memberships for read-only inspection.
    /// @return Immutable object-group membership segment.
    [[nodiscard]] const SemanticRowTable<std::uint32_t>& object_group_segment() const noexcept { return object_groups_; }
    /// Exposes source-field provenance to the shared spill owner.
    /// @return Mutable 32-bit support-field membership segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& support_field_segment() noexcept { return support_fields_; }
    /// Provides source-field provenance for read-only inspection.
    /// @return Immutable support-field membership segment.
    [[nodiscard]] const SemanticRowTable<std::uint32_t>& support_field_segment() const noexcept { return support_fields_; }
    /// Exposes paired value/memory bit coordinates to the shared spill owner.
    /// @return Mutable bit-mapping payload segment.
    [[nodiscard]] SemanticRowTable<SemanticBitRangeMapping>& bit_mapping_segment() noexcept { return bit_mappings_; }
    /// Provides packed value/memory coordinates for read-only inspection.
    /// @return Immutable bit-mapping payload segment.
    [[nodiscard]] const SemanticRowTable<SemanticBitRangeMapping>& bit_mapping_segment() const noexcept { return bit_mappings_; }
    /// Exposes affine array strides to the shared spill owner.
    /// @return Mutable signed stride payload segment.
    [[nodiscard]] SemanticRowTable<std::int64_t>& index_stride_segment() noexcept { return index_strides_; }
    /// Provides affine array strides for read-only inspection.
    /// @return Immutable index-stride payload segment.
    [[nodiscard]] const SemanticRowTable<std::int64_t>& index_stride_segment() const noexcept { return index_strides_; }
    /// Exposes observed machine-use interpretations to the shared spill owner.
    /// @return Mutable type-kind payload segment.
    [[nodiscard]] SemanticRowTable<SemanticTypeKind>& value_kind_segment() noexcept { return value_kinds_; }
    /// Provides machine-use type interpretations for read-only inspection.
    /// @return Immutable value-kind payload segment.
    [[nodiscard]] const SemanticRowTable<SemanticTypeKind>& value_kind_segment() const noexcept { return value_kinds_; }

private:
    /// Adds byte counts without allowing capacity telemetry to wrap at the host address-space limit.
    /// @param left Existing accumulated byte count.
    /// @param right Newly measured segment bytes.
    /// @return Exact sum or `size_t` maximum when the sum is unrepresentable.
    [[nodiscard]] static std::size_t saturated_add(std::size_t left, std::size_t right) noexcept {
        return right > std::numeric_limits<std::size_t>::max() - left
                   ? std::numeric_limits<std::size_t>::max() : left + right;
    }

    /// Multiplies a segment count by its fixed row size with overflow saturation.
    /// @param count Number of rows or payload items.
    /// @param item_size Bytes occupied by each item.
    /// @return Exact byte count or `size_t` maximum when unrepresentable.
    [[nodiscard]] static std::size_t saturated_multiply(std::size_t count, std::size_t item_size) noexcept {
        return item_size != 0U && count > std::numeric_limits<std::size_t>::max() / item_size
                   ? std::numeric_limits<std::size_t>::max() : count * item_size;
    }

    /// Checks one host count before storing it in a 32-bit segment coordinate.
    /// @param count Host element count.
    /// @return Compact table coordinate.
    /// @errors Throws std::length_error if the table exceeds the mapped row format.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Observed-layout table exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Returns a checked subrange from one fixed row segment.
    /// @tparam Row Segment row type.
    /// @param table Canonical flat row segment.
    /// @param offset First referenced row.
    /// @param count Number of referenced rows.
    /// @return Non-owning immutable row range.
    /// @errors Throws std::logic_error if a shape row points outside the segment.
    template <typename Row>
    [[nodiscard]] static SemanticRowRangeView<Row> checked_slice(const SemanticRowTable<Row>& table,
                                                                  std::uint32_t offset, std::uint32_t count) {
        if (offset > table.size() || count > table.size() - offset)
            throw std::logic_error{"Observed-layout shape references an invalid flat row range"};
        if (count == 0U)
            return {};
        return table.read_range_view(offset, count);
    }

    /// Returns a lazy view over the complete immutable payload arena used by field rows.
    /// @tparam Row Segment row type.
    /// @param table Canonical payload segment.
    /// @return Lazy page-safe row range or zero-copy contiguous range.
    template <typename Row>
    [[nodiscard]] static SemanticRowRangeView<Row> full_range(const SemanticRowTable<Row>& table) {
        return table.empty() ? SemanticRowRangeView<Row>{} : table.read_range_view(0U, table.size());
    }

    /// Encodes a non-owning batch-decoded shape view into rebased flat segments.
    /// @param shape Source shape and its nested ranges pinned by the source table.
    /// @return No value; destination ranges are rebased to this generation.
    void append_view(const SemanticObservedLayoutShapeFactView& shape) {
        SemanticObservedLayoutShape row;
        row.id = shape.id;
        row.all_member_groups_complete = shape.all_member_groups_complete;
        row.object_groups.assign(shape.object_groups.begin(), shape.object_groups.end());
        row.support_field_indexes.assign(shape.support_field_indexes.begin(), shape.support_field_indexes.end());
        row.fields.reserve(shape.fields.size());
        for (std::size_t index = 0U; index < shape.fields.size(); ++index)
            row.fields.push_back(shape.field(index).to_value());
        push_back(row);
    }

    /// Fixed shape descriptors and all flattened slot/membership payloads.
    SemanticRowTable<SemanticObservedLayoutShapeRow> rows_;
    SemanticRowTable<SemanticObservedLayoutFieldRow> fields_;
    SemanticRowTable<std::uint32_t> object_groups_;
    SemanticRowTable<std::uint32_t> support_fields_;
    SemanticRowTable<SemanticBitRangeMapping> bit_mappings_;
    SemanticRowTable<std::int64_t> index_strides_;
    SemanticRowTable<SemanticTypeKind> value_kinds_;
};

/// Classifies a machine-supported storage origin without asserting source-level allocation or nominal type identity.
enum class SemanticObjectOriginKind : std::uint8_t {
    /// The available value and memory facts do not establish a stable region or lifetime.
    unknown,
    /// A value addresses one exact location in a process-wide absolute memory space.
    absolute_storage,
    /// An explicitly identified TLS address space names a per-thread storage template.
    thread_local_storage,
    /// A normalized entry stack pointer names function-scoped frame coordinates, not one dynamic invocation.
    stack_frame,
};

/// Names conservative memory regions independently from object-view and source-type candidates.
enum class SemanticAbstractRegionKind : std::uint8_t {
    /// Unresolved pointer values share one open external region so distinct SSA names are never assumed disjoint.
    unknown_external,
    /// One process-wide address-space-qualified static storage coordinate, with extent left open unless proven.
    absolute_storage,
    /// One TLS template coordinate whose runtime instance is selected per thread.
    thread_local_template,
    /// A function-scoped abstract frame for an inferred lifetime epoch; repeated runtime activations are not distinct.
    stack_frame,
};

/// Records one point-to-set membership without claiming object-view equality or a source-language pointer type.
struct SemanticPointsToFact final {
    /// Pointer-valued occurrence whose possible target set contains the selected abstract region.
    std::uint32_t pointer_occurrence{};
    /// Abstract region selected by this inclusion fact.
    std::uint32_t region_id{};
    /// Candidate view that supplied the target interpretation, absent for the shared unknown region.
    std::optional<std::uint32_t> target_object_group;
    /// Context qualifying this possible target, or UINT32_MAX for an unconditional route.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Local field or transfer evidence that introduced this membership, including the parent value occurrence when
    /// propagated; clients can follow that parent row to reconstruct a route without storing every ancestor here.
    std::vector<std::uint32_t> support_occurrences;
    /// Certainty of this one target membership, independent of other targets in the set.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True while the set can contain targets that are not represented by explicit region rows.
    bool target_set_open{true};
    /// Signed byte coordinate within the selected region, absent when only region membership is known.
    std::optional<std::int64_t> byte_displacement;

    /// Compares the pointer, target, context, provenance, and openness of one inclusion constraint.
    friend bool operator==(const SemanticPointsToFact&, const SemanticPointsToFact&) = default;
};

/// Stores the fixed-layout portion of one points-to fact; support handles live in the model's flat support table.
struct SemanticPointsToFactRow final {
    /// Pointer-valued occurrence whose possible target set contains the selected abstract region.
    std::uint32_t pointer_occurrence{};
    /// Abstract region selected by this inclusion fact.
    std::uint32_t region_id{};
    /// Candidate view that supplied the target interpretation, absent for the shared unknown region.
    std::optional<std::uint32_t> target_object_group;
    /// Context qualifying this possible target, or UINT32_MAX for an unconditional route.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First support occurrence in ProgramSemanticModel::points_to_support_occurrences.
    std::uint64_t support_occurrence_offset{};
    /// Number of contiguous support occurrences beginning at support_occurrence_offset.
    std::uint64_t support_occurrence_count{};
    /// Certainty of this one target membership, independent of other targets in the set.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True while the set can contain targets that are not represented by explicit region rows.
    bool target_set_open{true};
    /// Signed byte coordinate within the selected region, absent when only region membership is known.
    std::optional<std::int64_t> byte_displacement;

    /// Compares the target membership and stable support-range coordinates stored in one canonical row.
    friend bool operator==(const SemanticPointsToFactRow&, const SemanticPointsToFactRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticPointsToFactRow>);

/// Captures one deferred pointer-inclusion delta without retaining a graph pointer or process-local node ID.
/// Source membership is repeated as a compact value key so canonical point-table sorting cannot invalidate it.
struct SemanticPendingDependency final {
    /// Source pointer occurrence whose possible region must cross one relation.
    std::uint32_t source_pointer_occurrence{};
    /// Source region membership selected by this delta.
    std::uint32_t source_region_id{};
    /// Candidate source object view, absent for the shared unknown region.
    std::optional<std::uint32_t> source_target_object_group;
    /// Context on the source region membership before applying the relation.
    std::uint32_t source_context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Certainty of the source membership whose delta is waiting.
    SemanticEvidenceStrength source_strength{SemanticEvidenceStrength::unknown};
    /// Whether the source membership has unresolved targets beyond represented regions.
    bool source_target_set_open{true};
    /// Signed coordinate of the source pointer inside its region, when known.
    std::optional<std::int64_t> source_byte_displacement;
    /// Relation row supplying transfer direction and provenance within this immutable model generation.
    std::uint32_t relation_index{};
    /// Destination pointer occurrence selected by the relation direction.
    std::uint32_t destination_occurrence{};
    /// Exact source bits demanded by this relation, absent when the whole pointer value is used.
    std::optional<SemanticBitRange> bit_demand;
    /// Machine role that keeps this dependency distinct from another interpretation of the same value.
    SemanticUseRole role{SemanticUseRole::operation_operand};
    /// Context to attach to the derived target membership, or UINT32_MAX when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Memory-state fact handle within the owning ProgramSemanticModel memory epoch, when a memory relation has one.
    std::optional<std::uint32_t> memory_epoch_fact_index;
    /// Zero-based position in this source membership's deterministic outgoing-transfer list. A present ordinal marks
    /// the compact cursor format; absence preserves legacy snapshots that stored one row per relation.
    std::optional<std::uint64_t> transfer_ordinal;

    /// Compares the complete persisted dependency key used for identity and snapshot round-trips.
    friend bool operator==(const SemanticPendingDependency&, const SemanticPendingDependency&) = default;
};

/// Identifies how a represented region becomes observable outside its current local analysis boundary.
enum class SemanticEscapeSink : std::uint8_t {
    /// Pointer is written into process-wide absolute storage.
    global_storage,
    /// Pointer is written into a thread-local storage template.
    thread_local_storage,
    /// Pointer is returned from its defining function.
    function_return,
    /// Pointer is passed to a call with an unresolved or externally modeled effect.
    unknown_call_argument,
    /// Pointer is retained by an explicitly modeled asynchronous callback capture.
    callback_capture,
};

/// Preserves one possible lifetime escape with the exact pointer and sink provenance that supports it.
struct SemanticEscapeFact final {
    /// Abstract region whose lifetime may be observed beyond its current local boundary.
    std::uint32_t region_id{};
    /// Pointer value occurrence that is published, returned, or supplied to an opaque boundary.
    std::uint32_t pointer_occurrence{};
    /// Sink category that makes the region reachable outside its current local scope.
    SemanticEscapeSink sink{SemanticEscapeSink::unknown_call_argument};
    /// STORE, RETURN, CALL, or callback relation that establishes the publication route, when available.
    std::optional<std::uint32_t> boundary_occurrence;
    /// Context qualifying the route, or UINT32_MAX when path context is unavailable.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Evidence strength of this escape possibility; it does not prove the pointer is dereferenced later.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True when the current target/effect set is open and other escaped regions may exist.
    bool target_set_open{true};
    /// Signed target coordinate within region, absent when the escaped address is not field-sensitive.
    std::optional<std::int64_t> byte_displacement;

    /// Compares the region, publishing value, sink, context, and uncertainty of this escape route.
    friend bool operator==(const SemanticEscapeFact&, const SemanticEscapeFact&) = default;
};

/// Stores one interned memory region independently from contextual object and type views.
struct SemanticAbstractRegion final {
    /// Dense generation-local region identity referenced by points-to and escape rows.
    std::uint32_t id{};
    /// Region storage class grounded by machine origin facts.
    SemanticAbstractRegionKind kind{SemanticAbstractRegionKind::unknown_external};
    /// Stable abstract-region identity material; this is not a runtime object or dynamic activation handle.
    std::string stable_identity;
    /// Address-space-qualified location for static/TLS regions; absent for unknown and activation-local frames.
    std::optional<Address> address;
    /// Function manifest ordinal that scopes a stack-frame abstraction; it does not identify a dynamic invocation.
    std::optional<std::uint32_t> function_scope;
    /// Inferred static stack lifetime epoch; repeated or recursive runtime activations remain indistinguishable here.
    std::uint32_t lifetime_epoch{};
    /// True when the region's represented target set or extent is deliberately open to unmodeled memory.
    bool open_world{true};

    /// Compares every stable region coordinate and uncertainty marker.
    friend bool operator==(const SemanticAbstractRegion&, const SemanticAbstractRegion&) = default;
};

/// Stores one abstract region in a fixed row while its identity and address-space labels share a text arena.
struct SemanticAbstractRegionRow final {
    /// Dense generation-local region identity referenced by points-to and escape rows.
    std::uint32_t id{};
    /// First byte of the stable identity string in the shared UTF-8 arena.
    std::uint32_t stable_identity_offset{};
    /// Number of bytes in the stable identity string.
    std::uint32_t stable_identity_size{};
    /// Optional function manifest index; interpreted only when `has_function_scope` is set.
    std::uint32_t function_scope{};
    /// Interned address-space dictionary index; interpreted only when `has_address` is set.
    std::uint32_t address_space_index{};
    /// Numeric address offset within the interned address space.
    std::uint64_t address_offset{};
    /// Machine-grounded storage class for the abstract region.
    SemanticAbstractRegionKind kind{SemanticAbstractRegionKind::unknown_external};
    /// One when an exact address is present, otherwise zero.
    std::uint8_t has_address{};
    /// One when function_scope is present, otherwise zero.
    std::uint8_t has_function_scope{};
    /// One when represented targets or extents remain open-world, otherwise zero.
    std::uint8_t open_world{1U};
    /// Inferred lifetime epoch for a function-scoped abstract frame.
    std::uint32_t lifetime_epoch{};

    /// Compares stable coordinates and explicit optional-value markers.
    friend bool operator==(const SemanticAbstractRegionRow&, const SemanticAbstractRegionRow&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticAbstractRegionRow>);

/// Stores one interned address-space name used by an optional abstract-region address.
struct SemanticAbstractRegionAddressSpaceRow final {
    /// Start byte of the UTF-8 name in the shared text arena.
    std::uint32_t text_offset{};
    /// Number of bytes in the UTF-8 name.
    std::uint32_t text_size{};
};
static_assert(std::is_trivially_copyable_v<SemanticAbstractRegionAddressSpaceRow>);

/// Owns selected strings when an abstract-region view reads from an evictable text page.
struct SemanticAbstractRegionTextPayload final {
    /// Stable identity copied for one returned view.
    std::string stable_identity;
    /// Address-space label copied for one returned view when an address exists.
    std::string address_space;
};

/// Non-owning view over one compact abstract-region row and its optional address.
struct SemanticAbstractRegionView final {
    /// Dense generation-local region identity.
    std::uint32_t id{};
    /// Machine-grounded storage class.
    SemanticAbstractRegionKind kind{SemanticAbstractRegionKind::unknown_external};
    /// Stable region identity material stored in the shared UTF-8 arena.
    std::string_view stable_identity;
    /// Whether an exact address is available.
    bool has_address{};
    /// Interned address-space name, empty when no address is present.
    std::string_view address_space;
    /// Address offset within address_space.
    std::uint64_t address_offset{};
    /// Function manifest index delimiting an activation-local frame, when available.
    std::optional<std::uint32_t> function_scope;
    /// Inferred static stack-lifetime epoch.
    std::uint32_t lifetime_epoch{};
    /// Whether the represented target set or extent remains open-world.
    bool open_world{true};
    /// Owns selected strings copied from evictable pages; empty for resident or contiguous-backed text.
    std::shared_ptr<const SemanticAbstractRegionTextPayload> text_page_copy;

    /// Materializes the existing owning API value at a public or snapshot boundary.
    /// @return Abstract region with independent strings and optional address storage.
    [[nodiscard]] SemanticAbstractRegion to_value() const {
        SemanticAbstractRegion result;
        result.id = id;
        result.kind = kind;
        result.stable_identity = std::string{stable_identity};
        if (has_address)
            result.address = Address{AddressSpaceId{std::string{address_space}}, address_offset};
        result.function_scope = function_scope;
        result.lifetime_epoch = lifetime_epoch;
        result.open_world = open_world;
        return result;
    }
};

/// Owns abstract-region facts as fixed rows and shared identity/address-space bytes.
/// The table removes one string allocation and one optional Address/string object per region while preserving the
/// existing owning fact at compatibility boundaries. Its segments participate in bounded model spill and COW.
/// @invariants Every row's identity and optional address-space ranges fit the text arena, and address-space names are
///             unique within a table generation.
class SemanticAbstractRegionTable final {
public:
    /// Owning compatibility value yielded by the input cursor and indexed accessors.
    using value_type = SemanticAbstractRegion;

    /// Input cursor that materializes one owning region until the cursor advances.
    class const_iterator final {
    public:
        /// Value exposed by cursor dereference.
        using value_type = SemanticAbstractRegion;
        /// Signed cursor displacement type.
        using difference_type = std::ptrdiff_t;
        /// Cached dereference makes this a single-pass input cursor.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy iterator category matching the input-only lifetime contract.
        using iterator_category = std::input_iterator_tag;
        /// Reference to the cursor-owned current region.
        using reference = const value_type&;
        /// Pointer to the cursor-owned current region.
        using pointer = const value_type*;

        /// Creates an unbound cursor for standard range algorithms.
        const_iterator() = default;

        /// Binds a cursor to one region row.
        /// @param table Immutable table owning the row and text segments.
        /// @param index Dense row index, including the one-past-end position.
        const_iterator(const SemanticAbstractRegionTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the row only when the caller dereferences this position.
        /// @return Cursor-owned region whose strings remain valid until advancement.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer-style access to the cursor's materialized row.
        /// @return Pointer valid until this cursor advances.
        pointer operator->() const { return &operator*(); }

        /// Advances and releases the current row's owned compatibility strings.
        /// @return This cursor after advancing.
        const_iterator& operator++() noexcept {
            ++index_;
            cached_valid_ = false;
            return *this;
        }

        /// Copies the current cursor and advances this cursor.
        /// @return Cursor positioned at the prior row.
        const_iterator operator++(int) noexcept {
            auto prior = *this;
            ++*this;
            return prior;
        }

        /// Compares table identity and dense row position.
        /// @param left First cursor.
        /// @param right Second cursor.
        /// @return True when both identify the same row or end position.
        friend bool operator==(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Parent table retaining the generation-owned rows and text.
        const SemanticAbstractRegionTable* table_{};
        /// Current dense region index.
        std::size_t index_{};
        /// One-row owning cache used only while this cursor remains at index_.
        mutable value_type cached_row_;
        /// Whether cached_row_ corresponds to index_.
        mutable bool cached_valid_{};
    };

    /// Creates an empty region table.
    SemanticAbstractRegionTable() = default;

    /// Returns the number of abstract regions.
    /// @return Dense row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the table contains no regions.
    /// @return True when no fixed row is present.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether all nonempty row and payload segments use external immutable backing.
    /// @return True when no region payload remains in ordinary resident vectors.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (address_spaces_.empty() || address_spaces_.is_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Returns exact bytes supplied by external backing across rows, dictionary entries, and text.
    /// @return Backed payload size excluding mapping headers and alignment.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        const auto rows = static_cast<std::uint64_t>(rows_.backed_bytes());
        const auto spaces = static_cast<std::uint64_t>(address_spaces_.backed_bytes());
        const auto text = static_cast<std::uint64_t>(text_bytes_.backed_bytes());
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        const auto first = spaces > maximum - rows ? maximum : rows + spaces;
        return text > maximum - first ? maximum : first + text;
    }

    /// Returns resident capacity used by the shared semantic model spill threshold.
    /// @return Fixed-row, dictionary, and text-vector capacity bytes.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        const auto capacity_for = []<typename Row>(const SemanticRowTable<Row>& table) -> std::uint64_t {
            if (table.capacity() > maximum / sizeof(Row))
                return maximum;
            return static_cast<std::uint64_t>(table.capacity()) * sizeof(Row);
        };
        auto total = capacity_for(rows_);
        const auto add = [&](std::uint64_t value) {
            total = value > maximum - total ? maximum : total + value;
        };
        add(capacity_for(address_spaces_));
        add(static_cast<std::uint64_t>(text_bytes_.capacity()));
        return total;
    }

    /// Returns capacity bytes under the shared model-table accounting convention.
    /// @return Same bounded resident estimate as resident_capacity_bytes().
    [[nodiscard]] std::uint64_t capacity_bytes() const noexcept { return resident_capacity_bytes(); }

    /// Reserves fixed-row capacity before a deterministic region build pass.
    /// @param capacity Desired total row capacity.
    /// @return No value; payload arenas grow lazily as rows are appended.
    void reserve(std::size_t capacity) { rows_.reserve_for_append(capacity > size() ? capacity - size() : 0U); }

    /// Returns a checked non-owning region view.
    /// @param index Dense row index.
    /// @return View into generation-owned text, or text owned by the view when the arena is page-backed.
    /// @errors Throws std::out_of_range or std::logic_error for invalid indexes/ranges and std::runtime_error when
    /// a page-backed row or address-space descriptor cannot be read.
    [[nodiscard]] SemanticAbstractRegionView view(std::size_t index) const {
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A page-backed abstract-region row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        validate_row(row);
        std::string_view stable_identity;
        std::string_view address_space;
        std::shared_ptr<const SemanticAbstractRegionTextPayload> text_page_copy;
        if (text_bytes_.is_paged_backed()) {
            auto copied_text = std::make_shared<SemanticAbstractRegionTextPayload>();
            copied_text->stable_identity = copy_text_range(row.stable_identity_offset, row.stable_identity_size);
            if (row.has_address != 0U)
                copied_text->address_space = address_space_name_copy(row.address_space_index);
            stable_identity = copied_text->stable_identity;
            address_space = copied_text->address_space;
            text_page_copy = std::move(copied_text);
        } else {
            stable_identity = text_range(row.stable_identity_offset, row.stable_identity_size);
            if (row.has_address != 0U)
                address_space = address_space_name_view(row.address_space_index);
        }
        return SemanticAbstractRegionView{
            row.id, row.kind, stable_identity, row.has_address != 0U, address_space, row.address_offset,
            row.has_function_scope != 0U ? std::optional<std::uint32_t>{row.function_scope} : std::nullopt,
            row.lifetime_epoch, row.open_world != 0U, std::move(text_page_copy)};
    }

    /// Reads one independently owned region from its fixed row and text ranges.
    /// @param index Dense row index.
    /// @return Region with independent identity and address-space strings.
    [[nodiscard]] SemanticAbstractRegion get(std::size_t index) const { return view(index).to_value(); }

    /// Provides vector-compatible read access as an owning value.
    /// @param index Dense row index.
    /// @return Independent region copy.
    [[nodiscard]] SemanticAbstractRegion operator[](std::size_t index) const { return get(index); }

    /// Returns an input cursor at the first row.
    /// @return Begin cursor.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }

    /// Returns the one-past-end cursor.
    /// @return End cursor.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Appends a region and interns any repeated address-space name.
    /// @param region Source region whose identity and optional address become compact arena ranges.
    /// @return No value; the region receives the next dense row index.
    /// @errors Throws std::length_error when compact row, dictionary, or text coordinates overflow.
    void push_back(const SemanticAbstractRegion& region) { append(region); }

    /// Appends a moved region while consuming its identity text when possible.
    /// @param region Source region whose owned identity may be moved into the text arena.
    /// @return No value; the region receives the next dense row index.
    /// @errors Throws std::length_error when compact row, dictionary, or text coordinates overflow.
    void push_back(SemanticAbstractRegion&& region) { append(std::move(region)); }

    /// Appends a snapshot batch and rebases its text and interned address-space references.
    /// @param source Temporary decoded batch ordered after the destination's current rows.
    /// @return No value; source rows are copied or transferred without changing their meaning.
    /// @sideeffects Clears a resident source batch after copying; an externally backed source remains immutable.
    void append_from(SemanticAbstractRegionTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto row_base = checked_count(rows_.size());
        const auto text_base = checked_count(text_bytes_.size());
        ensure_count(row_base, source.rows_.size());
        ensure_count(text_base, source.text_bytes_.size());
        ensure_count(checked_count(address_spaces_.size()), source.address_spaces_.size());
        for (const auto& row : source.rows_)
            source.validate_row(row);
        std::vector<std::uint32_t> address_space_remap(source.address_spaces_.size());
        std::vector<SemanticAbstractRegionAddressSpaceRow> new_spaces;
        new_spaces.reserve(source.address_spaces_.size());
        for (std::size_t index = 0U; index < source.address_spaces_.size(); ++index) {
            const auto source_space_result = source.address_spaces_.read(index);
            if (!source_space_result)
                throw std::runtime_error{"A page-backed abstract-region address-space row could not be read: " +
                                         source_space_result.error().message};
            const auto& source_space = *source_space_result;
            if (source_space.text_offset > source.text_bytes_.size() ||
                source_space.text_size > source.text_bytes_.size() - source_space.text_offset)
                throw std::logic_error{"Decoded abstract-region address-space range exceeds its text arena"};
            const auto name = source.address_space_name_copy(index);
            const auto existing = find_address_space(name);
            if (existing) {
                address_space_remap[index] = *existing;
                continue;
            }
            const auto remapped_index = checked_count(address_spaces_.size() + new_spaces.size());
            address_space_remap[index] = remapped_index;
            new_spaces.push_back(SemanticAbstractRegionAddressSpaceRow{
                static_cast<std::uint32_t>(text_base + source_space.text_offset), source_space.text_size});
        }
        rows_.reserve_for_append(source.rows_.size());
        address_spaces_.reserve_for_append(new_spaces.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        address_spaces_.append_range(new_spaces.begin(), new_spaces.end());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.stable_identity_offset += text_base;
            if (row.has_address != 0U) {
                if (row.address_space_index >= address_space_remap.size())
                    throw std::logic_error{"Decoded abstract-region row references a missing address space"};
                row.address_space_index = address_space_remap[row.address_space_index];
            }
            rows_.push_back(row);
        }
        if (!source.is_backed())
            source.clear();
    }

    /// Clears fixed rows, the address-space dictionary, shared text, and backing owners.
    /// @return No value; the table becomes empty and reusable.
    void clear() noexcept {
        rows_.clear();
        address_spaces_.clear();
        text_bytes_.clear();
    }

    /// Releases ordinary capacity from empty segments without touching nonempty facts.
    /// @return No value; empty resident row and arena vectors release capacity.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        address_spaces_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Exposes the fixed region rows to the shared spill owner.
    /// @return Mutable row segment before publication or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticAbstractRegionRow>& row_segment() noexcept { return rows_; }

    /// Exposes interned address-space entries to the shared spill owner.
    /// @return Mutable dictionary segment paired with row and text segments.
    [[nodiscard]] SemanticRowTable<SemanticAbstractRegionAddressSpaceRow>& address_space_segment() noexcept {
        return address_spaces_;
    }

    /// Exposes stable identities and address-space names to the shared spill owner.
    /// @return Mutable shared UTF-8 text segment paired with rows and dictionary entries.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

private:
    /// Converts a host size into the compact table's checked coordinate type.
    /// @param count Row count, dictionary index, or text coordinate.
    /// @return Checked 32-bit coordinate.
    /// @errors Throws std::length_error when count exceeds the representable table range.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Abstract-region table exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Checks that a base offset and appended range remain representable.
    /// @param base Current compact range end.
    /// @param additional Number of appended rows or bytes.
    /// @return No value when the resulting end fits in 32 bits.
    /// @errors Throws std::length_error when the appended range overflows.
    static void ensure_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Abstract-region payload exceeds compact 32-bit coordinates"};
    }

    /// Returns a checked string view from the shared UTF-8 arena.
    /// @param offset First byte in the text arena.
    /// @param size Number of bytes in the string.
    /// @return Non-owning UTF-8 byte range.
    /// @errors Throws std::logic_error when the range is malformed.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_bytes_.size() || size > text_bytes_.size() - offset)
            throw std::logic_error{"Abstract-region text range exceeds its arena"};
        if (text_bytes_.is_paged_backed())
            throw std::logic_error{"Abstract-region page-backed text requires an owning range copy"};
        return size == 0U ? std::string_view{}
            : std::string_view{text_bytes_.data() + offset, size};
    }

    /// Copies one checked text range without retaining an evictable page.
    /// @param offset First byte in the shared UTF-8 arena.
    /// @param size Number of bytes in the selected range.
    /// @return Independently owned bytes for the selected range.
    /// @errors Throws std::logic_error or std::runtime_error when the range is malformed or unavailable.
    [[nodiscard]] std::string copy_text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_bytes_.size() || size > text_bytes_.size() - offset)
            throw std::logic_error{"Abstract-region text range exceeds its arena"};
        const auto selected = text_bytes_.read_range(offset, size);
        if (!selected)
            throw std::runtime_error{"A page-backed abstract-region text range could not be read: " +
                                     selected.error().message};
        return {selected->begin(), selected->end()};
    }

    /// Reads one checked address-space dictionary row.
    /// @param index Dictionary entry index.
    /// @return Compact fixed-width descriptor.
    /// @errors Throws std::runtime_error when a page-backed descriptor cannot be read.
    [[nodiscard]] SemanticAbstractRegionAddressSpaceRow address_space_row(std::size_t index) const {
        const auto row_result = address_spaces_.read(index);
        if (!row_result)
            throw std::runtime_error{"A page-backed abstract-region address-space row could not be read: " +
                                     row_result.error().message};
        return *row_result;
    }

    /// Returns a stable address-space view when the text arena is contiguous.
    /// @param index Dictionary entry index.
    /// @return Non-owning address-space label.
    /// @errors Throws std::logic_error when the shared text is page-backed.
    [[nodiscard]] std::string_view address_space_name_view(std::size_t index) const {
        const auto row = address_space_row(index);
        return text_range(row.text_offset, row.text_size);
    }

    /// Copies an address-space label for lookup or a page-backed public view.
    /// @param index Dictionary entry index.
    /// @return Independently owned address-space label.
    [[nodiscard]] std::string address_space_name_copy(std::size_t index) const {
        const auto row = address_space_row(index);
        return copy_text_range(row.text_offset, row.text_size);
    }

    /// Compares one interned label without allocating when the shared arena is contiguous.
    /// @param index Dictionary entry index.
    /// @param name Candidate address-space label.
    /// @return True when the selected label matches the candidate bytes.
    [[nodiscard]] bool address_space_name_matches(std::size_t index, std::string_view name) const {
        const auto row = address_space_row(index);
        if (row.text_offset > text_bytes_.size() || row.text_size > text_bytes_.size() - row.text_offset)
            throw std::logic_error{"Abstract-region address-space text range exceeds its arena"};
        if (!text_bytes_.is_paged_backed())
            return text_range(row.text_offset, row.text_size) == name;
        const auto selected = text_bytes_.read_range(row.text_offset, row.text_size);
        if (!selected)
            throw std::runtime_error{"A page-backed abstract-region address-space label could not be read: " +
                                     selected.error().message};
        return selected->size() == name.size() && std::ranges::equal(*selected, name);
    }

    /// Finds an already interned address-space entry without changing table state.
    /// @param name Name to find.
    /// @return Existing entry index, or no value when this is the first use.
    [[nodiscard]] std::optional<std::uint32_t> find_address_space(std::string_view name) const {
        for (std::size_t index = 0U; index < address_spaces_.size(); ++index)
            if (address_space_name_matches(index, name))
                return checked_count(index);
        return std::nullopt;
    }

    /// Interns an address-space name so multiple region addresses share its text bytes.
    /// @param name Address-space label from the source address.
    /// @return Stable dictionary index.
    /// @errors Throws std::length_error when its index or text range exceeds 32 bits.
    std::uint32_t intern_address_space(std::string_view name) {
        if (const auto existing = find_address_space(name))
            return *existing;
        const auto index = checked_count(address_spaces_.size());
        const auto offset = checked_count(text_bytes_.size());
        ensure_count(offset, name.size());
        text_bytes_.reserve_for_append(name.size());
        address_spaces_.reserve_for_append(1U);
        text_bytes_.append_range(name.begin(), name.end());
        address_spaces_.push_back(SemanticAbstractRegionAddressSpaceRow{offset, checked_count(name.size())});
        return index;
    }

    /// Encodes an owning compatibility fact into its fixed row and flat text ranges.
    /// @tparam Region Lvalue or rvalue semantic region supplied to push_back.
    /// @param region Source region to flatten.
    /// @return No value; the row is published after payload ranges are recorded.
    /// @errors Throws std::length_error when compact row or text coordinates overflow.
    template <typename Region>
    void append(Region&& region) {
        const auto row_index = checked_count(rows_.size());
        const auto identity_offset = checked_count(text_bytes_.size());
        ensure_count(identity_offset, region.stable_identity.size());
        ensure_count(row_index, 1U);
        SemanticAbstractRegionRow row;
        row.id = region.id;
        row.stable_identity_offset = identity_offset;
        row.stable_identity_size = checked_count(region.stable_identity.size());
        row.kind = region.kind;
        row.lifetime_epoch = region.lifetime_epoch;
        row.open_world = static_cast<std::uint8_t>(region.open_world);
        if (region.function_scope) {
            row.function_scope = *region.function_scope;
            row.has_function_scope = 1U;
        }
        rows_.reserve_for_append(1U);
        address_spaces_.reserve_for_append(region.address ? 1U : 0U);
        text_bytes_.reserve_for_append(region.stable_identity.size());
        text_bytes_.append_range(std::make_move_iterator(region.stable_identity.begin()),
                                 std::make_move_iterator(region.stable_identity.end()));
        if (region.address) {
            row.has_address = 1U;
            row.address_space_index = intern_address_space(region.address->space.name());
            row.address_offset = region.address->offset;
        }
        rows_.push_back(row);
    }

    /// Checks enum/boolean markers and all fixed-row ranges before exposing a view.
    /// @param row Row to validate.
    /// @return No value when all stored coordinates are valid.
    /// @errors Throws std::logic_error when a marker, enum, or text/dictionary reference is malformed.
    void validate_row(const SemanticAbstractRegionRow& row) const {
        if (std::to_underlying(row.kind) > std::to_underlying(SemanticAbstractRegionKind::stack_frame) ||
            row.has_address > 1U || row.has_function_scope > 1U || row.open_world > 1U)
            throw std::logic_error{"Abstract-region row contains an invalid category or marker"};
        if (row.stable_identity_offset > text_bytes_.size() ||
            row.stable_identity_size > text_bytes_.size() - row.stable_identity_offset)
            throw std::logic_error{"Abstract-region text range exceeds its arena"};
        if (row.has_address != 0U) {
            const auto address_space = address_space_row(row.address_space_index);
            if (address_space.text_offset > text_bytes_.size() ||
                address_space.text_size > text_bytes_.size() - address_space.text_offset)
                throw std::logic_error{"Abstract-region address-space text range exceeds its arena"};
        }
    }

    /// Fixed abstract-region facts with explicit optional-coordinate markers.
    SemanticRowTable<SemanticAbstractRegionRow> rows_;
    /// Deduplicated address-space labels referenced by rows with an exact static/TLS address.
    SemanticRowTable<SemanticAbstractRegionAddressSpaceRow> address_spaces_;
    /// Shared stable identities and interned address-space name bytes.
    SemanticRowTable<char> text_bytes_;
};

/// Gives a candidate object view a durable, evidence-qualified storage origin.
struct SemanticObjectOrigin final {
    /// Machine-derived origin category; it never names a source type or proves a heap allocation.
    SemanticObjectOriginKind kind{SemanticObjectOriginKind::unknown};
    /// Exact address for absolute or explicitly TLS-addressed storage; absent for frame-local roots.
    std::optional<Address> address;
    /// Function-manifest scope for activation-local origins; absent for process-wide addressed locations.
    std::optional<std::uint32_t> function_scope;
    /// Strength of the machine facts that establish this origin classification.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};

    /// Compares every persisted origin coordinate and its certainty.
    friend bool operator==(const SemanticObjectOrigin&, const SemanticObjectOrigin&) = default;
};

/// Groups field observations by a candidate object interpretation while preserving ambiguous alternatives.
struct SemanticObjectGroup final {
    /// Dense generation-local object/type-view identity.
    std::uint32_t id{};
    /// Machine values that can serve as roots for this object interpretation.
    std::vector<std::uint32_t> root_occurrences;
    /// Indexes into ProgramSemanticModel::fields owned by this view.
    std::vector<std::uint32_t> field_indexes;
    /// Context-qualified parent views that may describe the same allocation or subobject.
    std::vector<std::uint32_t> related_object_groups;
    /// Whether the group has a field, alias, root, or context frontier.
    bool incomplete{};
    /// True when this function belongs to a proven recursive call-graph component, so this abstract stack frame may
    /// represent multiple dynamic activations and equal frame-relative offsets cannot establish must-alias.
    bool stack_activation_ambiguous{};
    /// Observed layout-shape candidate; this is compatibility evidence and never proves SameType.
    std::optional<std::uint32_t> observed_layout_shape;
    /// Explicit storage origin when its address space or frame root is supported by machine facts.
    std::optional<SemanticObjectOrigin> origin;
    /// Abstract memory region containing this view; the region does not imply SameObject or SameType.
    std::optional<std::uint32_t> abstract_region;
    /// Stack-view epoch used to avoid merging reused frame slots into one allocation lifetime.
    std::uint32_t lifetime_epoch{};
    /// Indices into ProgramSemanticModel::memory_state_facts owned by this object view.
    std::vector<std::uint32_t> memory_state_fact_indexes;

    /// Compares complete candidate-view facts, including every variable-length membership.
    friend bool operator==(const SemanticObjectGroup&, const SemanticObjectGroup&) = default;
};

/// Adds two storage measurements without wrapping at the addressable-size limit.
/// @param left First byte or element-count measurement.
/// @param right Second byte or element-count measurement.
/// @return Their sum, saturated at the largest representable size.
[[nodiscard]] constexpr std::size_t semantic_object_group_saturated_add(std::size_t left,
                                                                         std::size_t right) noexcept {
    return right > std::numeric_limits<std::size_t>::max() - left
        ? std::numeric_limits<std::size_t>::max()
        : left + right;
}

/// Multiplies an allocated element count by its row width without wrapping telemetry accounting.
/// @param count Number of allocated elements.
/// @param item_size Bytes per element.
/// @return Product, saturated at the largest representable size.
[[nodiscard]] constexpr std::size_t semantic_object_group_saturated_multiply(std::size_t count,
                                                                              std::size_t item_size) noexcept {
    return item_size != 0U && count > std::numeric_limits<std::size_t>::max() / item_size
        ? std::numeric_limits<std::size_t>::max()
        : count * item_size;
}

/// Fixed row for one object interpretation; all variable-size memberships live in adjacent flat segments.
/// Candidate groups are semantic facts, not nominal source types, so this row preserves competing views and explicit
/// uncertainty while compacting roots, fields, relations, and memory-state links into shared generation storage.
struct SemanticObjectGroupRow final {
    /// Dense generation-local object/type-view identity.
    std::uint32_t id{};
    /// First root occurrence in the shared root-membership segment.
    std::uint32_t root_offset{};
    /// Number of root occurrences in the shared root-membership segment.
    std::uint32_t root_count{};
    /// First owned field index in the shared field-membership segment.
    std::uint32_t field_offset{};
    /// Number of owned field indexes in the shared field-membership segment.
    std::uint32_t field_count{};
    /// First related group ID in the shared relation-membership segment.
    std::uint32_t related_offset{};
    /// Number of related group IDs in the shared relation-membership segment.
    std::uint32_t related_count{};
    /// First memory-state fact index in the shared memory-state membership segment.
    std::uint32_t memory_state_offset{};
    /// Number of memory-state fact indexes in the shared membership segment.
    std::uint32_t memory_state_count{};
    /// Observed-layout candidate ID, meaningful only when `has_observed_layout_shape` is set.
    std::uint32_t observed_layout_shape{};
    /// Abstract memory-region ID, meaningful only when `has_abstract_region` is set.
    std::uint32_t abstract_region{};
    /// Interned address-space index for an exact origin address, meaningful only when its marker is set.
    std::uint32_t origin_address_space{};
    /// Function-manifest scope for an activation-local origin, meaningful only when its marker is set.
    std::uint32_t origin_function_scope{};
    /// Exact origin address offset, meaningful only when `has_origin_address` is set.
    std::uint64_t origin_address_offset{};
    /// Stack-view epoch used to distinguish reused frame slots.
    std::uint32_t lifetime_epoch{};
    /// Origin category retained when `has_origin` is set.
    SemanticObjectOriginKind origin_kind{SemanticObjectOriginKind::unknown};
    /// Confidence in the origin classification retained when `has_origin` is set.
    SemanticEvidenceStrength origin_strength{SemanticEvidenceStrength::unknown};
    /// Whether an observed layout-shape candidate is present.
    std::uint8_t has_observed_layout_shape{};
    /// Whether the group is incomplete because a modeled frontier remains.
    std::uint8_t incomplete{};
    /// Whether recursive stack activations keep equal frame offsets ambiguous.
    std::uint8_t stack_activation_ambiguous{};
    /// Whether an explicit machine-grounded origin is present.
    std::uint8_t has_origin{};
    /// Whether the origin contains an exact address.
    std::uint8_t has_origin_address{};
    /// Whether the origin contains a function scope.
    std::uint8_t has_origin_function_scope{};
    /// Whether an abstract region is attached.
    std::uint8_t has_abstract_region{};
};
static_assert(std::is_trivially_copyable_v<SemanticObjectGroupRow>);

/// Allocation-light view of one object-group row and its four zero-copy or lazy page-backed membership ranges.
struct SemanticObjectGroupStorageView final {
    /// Dense generation-local object/type-view identity.
    std::uint32_t id{};
    /// Machine values that can serve as roots for this interpretation.
    SemanticRowRangeView<std::uint32_t> root_occurrences;
    /// Indexes into the owning model's field table.
    SemanticRowRangeView<std::uint32_t> field_indexes;
    /// Context-qualified parent or subobject views related to this candidate.
    SemanticRowRangeView<std::uint32_t> related_object_groups;
    /// Whether an unresolved field, alias, root, or context frontier affects this group.
    bool incomplete{};
    /// Whether recursive stack activations make same-frame offsets non-aliasing evidence inconclusive.
    bool stack_activation_ambiguous{};
    /// Observed layout candidate; this is compatibility evidence, not proof of nominal type identity.
    std::optional<std::uint32_t> observed_layout_shape;
    /// Explicit storage-origin evidence; its infrequent address-space text is copied for eviction safety.
    std::optional<SemanticObjectOrigin> origin;
    /// Abstract memory region; shared region membership alone does not establish SameObject or SameType.
    std::optional<std::uint32_t> abstract_region;
    /// Stack-view epoch used to keep frame-slot reuse separate.
    std::uint32_t lifetime_epoch{};
    /// Indexes into the owning model's memory-state fact table.
    SemanticRowRangeView<std::uint32_t> memory_state_fact_indexes;

    /// Materializes the compatibility value expected by snapshot and client boundaries.
    /// @return Independently owned group and nested membership vectors.
    [[nodiscard]] SemanticObjectGroup to_value() const {
        SemanticObjectGroup value;
        value.id = id;
        value.root_occurrences.assign(root_occurrences.begin(), root_occurrences.end());
        value.field_indexes.assign(field_indexes.begin(), field_indexes.end());
        value.related_object_groups.assign(related_object_groups.begin(), related_object_groups.end());
        value.incomplete = incomplete;
        value.stack_activation_ambiguous = stack_activation_ambiguous;
        value.observed_layout_shape = observed_layout_shape;
        value.origin = origin;
        value.abstract_region = abstract_region;
        value.lifetime_epoch = lifetime_epoch;
        value.memory_state_fact_indexes.assign(memory_state_fact_indexes.begin(),
                                               memory_state_fact_indexes.end());
        return value;
    }
};

/// Stores candidate object views as fixed rows and flat memberships while retaining owning-value compatibility.
/// Build-time mutation uses a temporary vector; `compact()` releases each nested allocation before publication.
/// Published copies share immutable mapped segments, and `edit()` first thaws a private generation before mutation.
/// @invariants Dense IDs and row order are preserved; every offset/count pair stays within its own segment; snapshot
///             and client APIs may materialize values without making the owning representation authoritative.
class SemanticObjectGroupTable final {
public:
    /// Fixed dictionary row for an interned origin address-space label.
    struct SemanticObjectGroupAddressSpaceRow final {
        /// First byte in the shared text arena.
        std::uint32_t text_offset{};
        /// Number of UTF-8 bytes in the address-space label.
        std::uint32_t text_size{};
    };

    /// Owning value type exposed by compatibility iterators.
    using value_type = SemanticObjectGroup;

    /// Input iterator that caches one materialized compatibility group for range-based readers.
    class const_iterator final {
    public:
        /// Iterator category needed by standard range algorithms.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy iterator category for standard algorithms.
        using iterator_category = std::input_iterator_tag;
        /// Value produced by dereferencing this iterator.
        using value_type = SemanticObjectGroup;
        /// Signed ordinal difference type.
        using difference_type = std::ptrdiff_t;
        /// Reference to the iterator-owned current compatibility value.
        using reference = const SemanticObjectGroup&;
        /// Pointer to the iterator-owned current compatibility value.
        using pointer = const SemanticObjectGroup*;

        /// Creates an empty end-compatible iterator.
        const_iterator() = default;

        /// Creates a cursor at one dense row in a parent table.
        /// @param table Immutable owner of the canonical object-group sequence.
        /// @param index Current row ordinal, which may equal the table size for end().
        const_iterator(const SemanticObjectGroupTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current group into iterator-local storage for legacy range consumers.
        /// @return Reference valid until this iterator advances or is destroyed.
        /// @errors Throws std::out_of_range when dereferencing the end iterator.
        reference operator*() const {
            cache_ = table_->get(index_);
            return cache_;
        }

        /// Returns the address of the current iterator-local compatibility value.
        /// @return Pointer valid until this iterator advances or is destroyed.
        /// @errors Throws std::out_of_range when dereferencing the end iterator.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense row.
        /// @return This iterator after increment.
        const_iterator& operator++() noexcept {
            ++index_;
            return *this;
        }

        /// Advances while returning the prior cursor value.
        /// @return Copy of the cursor before increment.
        const_iterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }

        /// Compares parent table and row ordinal for range termination.
        /// @param other Cursor to compare.
        /// @return True when both cursors designate the same table position.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Table whose canonical row is read on dereference.
        const SemanticObjectGroupTable* table_{};
        /// Current dense row ordinal.
        std::size_t index_{};
        /// Compatibility object retained only for the lifetime of this cursor position.
        mutable SemanticObjectGroup cache_;
    };

    /// Reports the number of candidate views in either build staging or compact storage.
    /// @return Dense group count.
    [[nodiscard]] std::size_t size() const noexcept { return compacted_ ? rows_.size() : staging_.size(); }

    /// Reports whether no candidate views are stored.
    /// @return True when both staging and compact rows are empty.
    [[nodiscard]] bool empty() const noexcept { return size() == 0U; }

    /// Reports whether every candidate has crossed the fixed-row publication boundary.
    /// @return True when immutable row and flat membership segments are authoritative.
    [[nodiscard]] bool is_compacted() const noexcept { return compacted_; }

    /// Reports whether the compact rows and every populated membership/text segment are externally backed.
    /// @return True for a compact table whose nonempty segments share immutable mapping storage.
    [[nodiscard]] bool is_backed() const noexcept {
        return compacted_ && (rows_.empty() || rows_.is_backed()) &&
               (roots_.empty() || roots_.is_backed()) && (fields_.empty() || fields_.is_backed()) &&
               (related_groups_.empty() || related_groups_.is_backed()) &&
               (memory_state_facts_.empty() || memory_state_facts_.is_backed()) &&
               (address_spaces_.empty() || address_spaces_.is_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Sums exact mapped payload bytes across fixed rows, membership ranges, dictionary, and shared text.
    /// @return Mapped bytes excluding file headers, alignment, and allocator metadata.
    [[nodiscard]] std::size_t backed_bytes() const noexcept {
        std::size_t total{};
        for (const auto bytes : {rows_.backed_bytes(), roots_.backed_bytes(), fields_.backed_bytes(),
                                 related_groups_.backed_bytes(), memory_state_facts_.backed_bytes(),
                                 address_spaces_.backed_bytes(), text_bytes_.backed_bytes()})
            total = semantic_object_group_saturated_add(total, bytes);
        return total;
    }

    /// Accounts for resident row, membership, dictionary, text, and still-staged nested vector capacities.
    /// @return Ordinary vector-capacity bytes, excluding allocator headers and mapped backing.
    [[nodiscard]] std::size_t resident_capacity_bytes() const noexcept {
        std::size_t total{};
        total = semantic_object_group_saturated_add(
            total, semantic_object_group_saturated_multiply(rows_.capacity(), sizeof(SemanticObjectGroupRow)));
        total = semantic_object_group_saturated_add(
            total, semantic_object_group_saturated_multiply(roots_.capacity(), sizeof(std::uint32_t)));
        total = semantic_object_group_saturated_add(
            total, semantic_object_group_saturated_multiply(fields_.capacity(), sizeof(std::uint32_t)));
        total = semantic_object_group_saturated_add(
            total, semantic_object_group_saturated_multiply(related_groups_.capacity(), sizeof(std::uint32_t)));
        total = semantic_object_group_saturated_add(
            total, semantic_object_group_saturated_multiply(memory_state_facts_.capacity(), sizeof(std::uint32_t)));
        total = semantic_object_group_saturated_add(
            total, semantic_object_group_saturated_multiply(address_spaces_.capacity(),
                                                              sizeof(SemanticObjectGroupAddressSpaceRow)));
        total = semantic_object_group_saturated_add(total, text_bytes_.capacity());
        total = semantic_object_group_saturated_add(
            total, semantic_object_group_saturated_multiply(staging_.capacity(), sizeof(SemanticObjectGroup)));
        for (const auto& group : staging_) {
            for (const auto capacity : {group.root_occurrences.capacity(), group.field_indexes.capacity(),
                                        group.related_object_groups.capacity(),
                                        group.memory_state_fact_indexes.capacity()})
                total = semantic_object_group_saturated_add(
                    total, semantic_object_group_saturated_multiply(capacity, sizeof(std::uint32_t)));
            if (group.origin && group.origin->address)
                total = semantic_object_group_saturated_add(total, group.origin->address->space.name().capacity());
        }
        return total;
    }

    /// Counts the exact populated bytes represented by the compact row and all flat segments.
    /// @return Payload bytes independent of whether rows are resident or mapped.
    [[nodiscard]] std::size_t payload_bytes() const noexcept {
        if (!compacted_)
            return resident_capacity_bytes();
        std::size_t total{};
        for (const auto bytes : {semantic_object_group_saturated_multiply(rows_.size(), sizeof(SemanticObjectGroupRow)),
                                 semantic_object_group_saturated_multiply(roots_.size(), sizeof(std::uint32_t)),
                                 semantic_object_group_saturated_multiply(fields_.size(), sizeof(std::uint32_t)),
                                 semantic_object_group_saturated_multiply(related_groups_.size(), sizeof(std::uint32_t)),
                                 semantic_object_group_saturated_multiply(memory_state_facts_.size(), sizeof(std::uint32_t)),
                                 semantic_object_group_saturated_multiply(address_spaces_.size(), sizeof(SemanticObjectGroupAddressSpaceRow)),
                                 text_bytes_.size()})
            total = semantic_object_group_saturated_add(total, bytes);
        return total;
    }

    /// Returns one checked view over a staged or compact group; compact scalar headers are copied from their row.
    /// @param index Dense object-group ordinal.
    /// @return View of scalar semantics and root/field/relation/memory memberships.
    /// @errors Throws std::out_of_range for a missing row, std::logic_error for malformed ranges/markers, and
    /// std::runtime_error when a page-backed row cannot be read.
    [[nodiscard]] SemanticObjectGroupStorageView view(std::size_t index) const {
        if (!compacted_) {
            const auto& group = staging_.at(index);
            const auto origin = group.origin;
            return SemanticObjectGroupStorageView{group.id,
                                           SemanticRowRangeView<std::uint32_t>::borrowed(
                                               std::span<const std::uint32_t>{group.root_occurrences}),
                                           SemanticRowRangeView<std::uint32_t>::borrowed(
                                               std::span<const std::uint32_t>{group.field_indexes}),
                                           SemanticRowRangeView<std::uint32_t>::borrowed(
                                               std::span<const std::uint32_t>{group.related_object_groups}),
                                           group.incomplete,
                                           group.stack_activation_ambiguous, group.observed_layout_shape,
                                           std::move(origin), group.abstract_region, group.lifetime_epoch,
                                           SemanticRowRangeView<std::uint32_t>::borrowed(
                                               std::span<const std::uint32_t>{
                                                   group.memory_state_fact_indexes})};
        }
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A compact object-group row could not be read: " + row_result.error().message};
        const auto& row = *row_result;
        // A decode batch can contain a slice of the generation and therefore start with a nonzero global group ID.
        // Row position is local to this table instance; do not confuse it with that persisted identity.
        if (row.incomplete > 1U || row.stack_activation_ambiguous > 1U ||
            row.has_observed_layout_shape > 1U || row.has_origin > 1U || row.has_origin_address > 1U ||
            row.has_origin_function_scope > 1U || row.has_abstract_region > 1U ||
            (row.has_origin_address != 0U && row.has_origin == 0U) ||
            (row.has_origin_function_scope != 0U && row.has_origin == 0U) ||
            (row.has_origin == 0U &&
             (row.origin_kind != SemanticObjectOriginKind::unknown ||
              row.origin_strength != SemanticEvidenceStrength::unknown || row.origin_address_space != 0U ||
              row.origin_function_scope != 0U || row.origin_address_offset != 0U)) ||
            (row.has_origin_address == 0U && (row.origin_address_space != 0U || row.origin_address_offset != 0U)) ||
            (row.has_origin_function_scope == 0U && row.origin_function_scope != 0U) ||
            (row.has_observed_layout_shape == 0U && row.observed_layout_shape != 0U) ||
            (row.has_abstract_region == 0U && row.abstract_region != 0U))
            throw std::logic_error{
                "Object-group row contains inconsistent optional markers at row " + std::to_string(index) +
                " (id=" + std::to_string(row.id) + ", origin=" + std::to_string(row.has_origin) +
                ", address=" + std::to_string(row.has_origin_address) +
                ", scope=" + std::to_string(row.has_origin_function_scope) +
                ", layout=" + std::to_string(row.has_observed_layout_shape) +
                ", region=" + std::to_string(row.has_abstract_region) +
                ", origin_kind=" + std::to_string(std::to_underlying(row.origin_kind)) +
                ", origin_strength=" + std::to_string(std::to_underlying(row.origin_strength)) +
                ", address_space=" + std::to_string(row.origin_address_space) +
                ", address_offset=" + std::to_string(row.origin_address_offset) +
                ", function_scope=" + std::to_string(row.origin_function_scope) +
                ", layout_id=" + std::to_string(row.observed_layout_shape) +
                ", region_id=" + std::to_string(row.abstract_region) + ")"};
        std::optional<SemanticObjectOrigin> origin;
        if (row.has_origin != 0U) {
            if (std::to_underlying(row.origin_kind) > std::to_underlying(SemanticObjectOriginKind::stack_frame) ||
                std::to_underlying(row.origin_strength) > std::to_underlying(SemanticEvidenceStrength::unknown))
                throw std::logic_error{"Object-group row contains an invalid origin classification"};
            std::optional<Address> address;
            if (row.has_origin_address != 0U)
                address = Address{AddressSpaceId{address_space_name_copy(row.origin_address_space)},
                                  row.origin_address_offset};
            origin = SemanticObjectOrigin{
                row.origin_kind, address,
                row.has_origin_function_scope != 0U ? std::optional<std::uint32_t>{row.origin_function_scope}
                                                    : std::nullopt,
                row.origin_strength};
        }
        return SemanticObjectGroupStorageView{
            row.id, roots_.read_range_view(row.root_offset, row.root_count),
            fields_.read_range_view(row.field_offset, row.field_count),
            related_groups_.read_range_view(row.related_offset, row.related_count), row.incomplete != 0U,
            row.stack_activation_ambiguous != 0U,
            row.has_observed_layout_shape != 0U ? std::optional<std::uint32_t>{row.observed_layout_shape}
                                                : std::nullopt,
            std::move(origin),
            row.has_abstract_region != 0U ? std::optional<std::uint32_t>{row.abstract_region} : std::nullopt,
            row.lifetime_epoch, memory_state_facts_.read_range_view(row.memory_state_offset,
                                                                    row.memory_state_count)};
    }

    /// Materializes one independently owned compatibility group.
    /// @param index Dense object-group ordinal.
    /// @return Owning group with all four membership vectors restored.
    [[nodiscard]] SemanticObjectGroup get(std::size_t index) const { return view(index).to_value(); }

    /// Provides allocation-light immutable indexed access while the model remains alive.
    /// @param index Dense object-group ordinal.
    /// @return Scalar and membership view retaining its backing owner; mutation must go through `edit`.
    [[nodiscard]] SemanticObjectGroupStorageView operator[](std::size_t index) const { return view(index); }

    /// Returns the first compatibility group.
    /// @return Non-owning first group view.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticObjectGroupStorageView front() const { return view(0U); }

    /// Returns the last compatibility group.
    /// @return Non-owning final group view.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticObjectGroupStorageView back() const { return view(size() - 1U); }

    /// Returns an input cursor at the first row for compatibility range algorithms.
    /// @return Cursor whose dereference owns a temporary compatibility group.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0U}; }

    /// Returns the range end cursor.
    /// @return Cursor one past the final object-group row.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size()}; }

    /// Reserves build staging rows before discovery emits candidate object views.
    /// @param count Expected minimum number of rows.
    /// @return No value; compact storage is thawed before capacity changes.
    void reserve(std::size_t count) {
        thaw();
        staging_.reserve(count);
    }

    /// Appends one candidate group to the mutable build staging sequence.
    /// @param group Owning candidate view and its current memberships.
    /// @return No value; compact storage is thawed before the append.
    void push_back(SemanticObjectGroup group) {
        thaw();
        staging_.push_back(std::move(group));
    }

    /// Applies one bounded mutable edit after detaching any shared compact generation.
    /// @tparam Editor Callable receiving the selected owning group by mutable reference.
    /// @param index Dense object-group ordinal to update.
    /// @param editor Function that changes only the requested candidate's semantic facts.
    /// @return No value; published copies remain unchanged because compact rows are thawed before mutation.
    /// @errors Throws std::out_of_range or propagates allocation failure while thawing.
    template <typename Editor>
    void edit(std::size_t index, Editor&& editor) {
        thaw();
        std::invoke(std::forward<Editor>(editor), staging_.at(index));
    }

    /// Appends the canonical staging rows into fixed rows and flat payload arenas.
    /// @return No value; this is a build-generation publication boundary and releases nested vector capacities.
    /// @errors Throws std::length_error when any payload range exceeds the compact coordinate limit.
    void compact() {
        if (compacted_)
            return;
        rows_.reserve_for_append(staging_.size());
        for (auto& group : staging_)
            append_value(group);
        std::vector<SemanticObjectGroup>{}.swap(staging_);
        compacted_ = true;
    }

    /// Appends a decoded or resumed table while rebasing all membership and dictionary coordinates.
    /// @param source Temporary table whose dense groups follow existing destination rows.
    /// @return No value; resident source staging is released after successful transfer.
    void append_from(SemanticObjectGroupTable& source) {
        if (this == &source || source.empty())
            return;
        if (!source.compacted_) {
            thaw();
            staging_.reserve(staging_.size() + source.staging_.size());
            for (auto& group : source.staging_)
                staging_.push_back(std::move(group));
            source.clear();
            return;
        }
        compact();
        for (std::size_t index = 0U; index < source.size(); ++index)
            append_view(source.view(index));
        if (!source.is_backed())
            source.clear();
    }

    /// Clears staged rows and every compact payload segment.
    /// @return No value; the table is empty and ready for construction.
    void clear() noexcept {
        std::vector<SemanticObjectGroup>{}.swap(staging_);
        rows_.clear();
        roots_.clear();
        fields_.clear();
        related_groups_.clear();
        memory_state_facts_.clear();
        address_spaces_.clear();
        text_bytes_.clear();
        compacted_ = false;
    }

    /// Releases unused capacity from empty segments after a model spill succeeds.
    /// @return No value; populated segments retain their immutable backing.
    void release_empty_resident_capacity() noexcept {
        if (staging_.empty())
            std::vector<SemanticObjectGroup>{}.swap(staging_);
        rows_.release_empty_resident_capacity();
        roots_.release_empty_resident_capacity();
        fields_.release_empty_resident_capacity();
        related_groups_.release_empty_resident_capacity();
        memory_state_facts_.release_empty_resident_capacity();
        address_spaces_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Exposes fixed object-group rows to the model's shared spill owner.
    /// @return Mutable fixed-row segment before backing or during copy-on-write mutation.
    [[nodiscard]] SemanticRowTable<SemanticObjectGroupRow>& row_segment() noexcept { return rows_; }

    /// Provides fixed rows for read-only inspection.
    /// @return Immutable object-group row segment.
    [[nodiscard]] const SemanticRowTable<SemanticObjectGroupRow>& row_segment() const noexcept { return rows_; }

    /// Exposes root handles for shared spill binding.
    /// @return Mutable flat root-occurrence segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& root_segment() noexcept { return roots_; }

    /// Provides root handles for read-only inspection.
    /// @return Immutable flat root-occurrence segment.
    [[nodiscard]] const SemanticRowTable<std::uint32_t>& root_segment() const noexcept { return roots_; }

    /// Exposes owned-field handles for shared spill binding.
    /// @return Mutable flat field-index segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& field_segment() noexcept { return fields_; }

    /// Provides owned-field handles for read-only inspection.
    /// @return Immutable flat field-index segment.
    [[nodiscard]] const SemanticRowTable<std::uint32_t>& field_segment() const noexcept { return fields_; }

    /// Exposes related object-group handles for shared spill binding.
    /// @return Mutable flat related-group segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& related_group_segment() noexcept { return related_groups_; }

    /// Provides related group handles for read-only inspection.
    /// @return Immutable flat related-group segment.
    [[nodiscard]] const SemanticRowTable<std::uint32_t>& related_group_segment() const noexcept {
        return related_groups_;
    }

    /// Exposes memory-state handles for shared spill binding.
    /// @return Mutable flat memory-state fact segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& memory_state_segment() noexcept { return memory_state_facts_; }

    /// Provides memory-state handles for read-only inspection.
    /// @return Immutable flat memory-state fact segment.
    [[nodiscard]] const SemanticRowTable<std::uint32_t>& memory_state_segment() const noexcept {
        return memory_state_facts_;
    }

    /// Exposes address-space dictionary rows for shared spill binding.
    /// @return Mutable dictionary range segment.
    [[nodiscard]] SemanticRowTable<SemanticObjectGroupAddressSpaceRow>& address_space_segment() noexcept {
        return address_spaces_;
    }

    /// Provides address-space dictionary rows for read-only inspection.
    /// @return Immutable dictionary range segment.
    [[nodiscard]] const SemanticRowTable<SemanticObjectGroupAddressSpaceRow>& address_space_segment() const noexcept {
        return address_spaces_;
    }

    /// Exposes shared origin address-space text to the spill owner.
    /// @return Mutable UTF-8 byte segment.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

    /// Provides shared origin address-space text for read-only inspection.
    /// @return Immutable UTF-8 byte segment.
    [[nodiscard]] const SemanticRowTable<char>& text_segment() const noexcept { return text_bytes_; }

private:
    /// Makes a backed table mutable by materializing owning values exactly once.
    /// @return No value; prior published copies retain their immutable backing.
    void thaw() {
        if (!compacted_)
            return;
        std::vector<SemanticObjectGroup> replacement;
        replacement.reserve(rows_.size());
        for (std::size_t index = 0U; index < rows_.size(); ++index)
            replacement.push_back(get(index));
        clear_compact_segments();
        staging_ = std::move(replacement);
        compacted_ = false;
    }

    /// Drops only compact rows and payloads while retaining the current staging sequence.
    /// @return No value; the caller changes compacted_ after the replacement is ready.
    void clear_compact_segments() noexcept {
        rows_.clear();
        roots_.clear();
        fields_.clear();
        related_groups_.clear();
        memory_state_facts_.clear();
        address_spaces_.clear();
        text_bytes_.clear();
    }

    /// Returns a checked UTF-8 view from the interned origin address-space arena.
    /// @param offset First byte in the text arena.
    /// @param size Number of bytes in the address-space label.
    /// @return Non-owning address-space name.
    /// @errors Throws std::logic_error when the dictionary entry points outside the arena.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_bytes_.size() || size > text_bytes_.size() - offset)
            throw std::logic_error{"Object-group address-space text range is invalid"};
        if (text_bytes_.is_paged_backed())
            throw std::logic_error{"Page-backed object-group origin text requires an owning range copy"};
        return size == 0U ? std::string_view{}
                          : std::string_view{text_bytes_.data() + offset, size};
    }

    /// Copies one checked text range without retaining an evictable page.
    /// @param offset First byte in the interned address-space arena.
    /// @param size Exact UTF-8 byte length.
    /// @return Independently owned address-space name bytes.
    /// @errors Throws std::logic_error or std::runtime_error for an invalid range or failed page read.
    [[nodiscard]] std::string copy_text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_bytes_.size() || size > text_bytes_.size() - offset)
            throw std::logic_error{"Object-group address-space text range is invalid"};
        if (size == 0U)
            return {};
        if (!text_bytes_.is_paged_backed())
            return {text_bytes_.data() + offset, size};
        const auto selected = text_bytes_.read_range(offset, size);
        if (!selected)
            throw std::runtime_error{"A page-backed object-group address-space label could not be read: " +
                                     selected.error().message};
        return {selected->begin(), selected->end()};
    }

    /// Reads one checked address-space dictionary descriptor.
    /// @param index Address-space dictionary ordinal.
    /// @return Fixed-width descriptor copied from resident, mapped, or paged storage.
    /// @errors Throws std::runtime_error when a page-backed descriptor cannot be read.
    [[nodiscard]] SemanticObjectGroupAddressSpaceRow address_space_row(std::size_t index) const {
        const auto row_result = address_spaces_.read(index);
        if (!row_result)
            throw std::runtime_error{"A page-backed object-group address-space row could not be read: " +
                                     row_result.error().message};
        return *row_result;
    }

    /// Copies one interned address-space label for an eviction-safe owning view.
    /// @param index Address-space dictionary ordinal.
    /// @return Independently owned UTF-8 label.
    [[nodiscard]] std::string address_space_name_copy(std::size_t index) const {
        const auto row = address_space_row(index);
        return copy_text_range(row.text_offset, row.text_size);
    }

    /// Compares an interned label without requiring a stable pointer into page-cache memory.
    /// @param index Address-space dictionary ordinal.
    /// @param name Candidate label to compare.
    /// @return True when the dictionary entry contains exactly the candidate bytes.
    [[nodiscard]] bool address_space_name_matches(std::size_t index, std::string_view name) const {
        const auto row = address_space_row(index);
        if (row.text_offset > text_bytes_.size() || row.text_size > text_bytes_.size() - row.text_offset)
            throw std::logic_error{"Object-group address-space text range is invalid"};
        if (!text_bytes_.is_paged_backed())
            return text_range(row.text_offset, row.text_size) == name;
        if (row.text_size != name.size())
            return false;
        const auto selected = text_bytes_.read_range(row.text_offset, row.text_size);
        if (!selected)
            throw std::runtime_error{"A page-backed object-group address-space label could not be read: " +
                                     selected.error().message};
        return std::ranges::equal(*selected, name);
    }

    /// Finds or inserts an address-space label so equal origins share one text range.
    /// @param name Stable named address space from the source origin.
    /// @return Interned dictionary ordinal.
    /// @errors Throws std::length_error when text or dictionary coordinates exceed compact limits.
    std::uint32_t intern_address_space(std::string_view name) {
        for (std::size_t index = 0U; index < address_spaces_.size(); ++index)
            if (address_space_name_matches(index, name))
                return checked_count(index);
        const auto text_offset = checked_count(text_bytes_.size());
        const auto text_size = checked_count(name.size());
        ensure_count(text_offset, name.size());
        ensure_count(address_spaces_.size(), 1U);
        text_bytes_.reserve_for_append(name.size());
        address_spaces_.reserve_for_append(1U);
        text_bytes_.append_range(name.begin(), name.end());
        address_spaces_.push_back(SemanticObjectGroupAddressSpaceRow{text_offset, text_size});
        return checked_count(address_spaces_.size() - 1U);
    }

    /// Checks a flat membership range and returns its stable non-owning slice.
    /// @tparam Row Segment row type.
    /// @param rows Flat membership segment.
    /// @param offset First row in the segment.
    /// @param count Number of rows in the range.
    /// @return Span over the validated membership range.
    /// @errors Throws std::logic_error when the range exceeds its segment.
    template <typename Row>
    [[nodiscard]] static std::span<const Row> checked_slice(const SemanticRowTable<Row>& rows,
                                                             std::uint32_t offset, std::uint32_t count) {
        if (offset > rows.size() || count > rows.size() - offset)
            throw std::logic_error{"Object-group membership range exceeds its segment"};
        return count == 0U ? std::span<const Row>{} : std::span<const Row>{rows.data() + offset, count};
    }

    /// Appends one owning candidate into fixed rows and flat payload arenas.
    /// @param group Source value whose vectors remain available until the row is complete.
    /// @return No value; its variable-sized members are copied into shared flat segments.
    /// @errors Throws std::length_error when a segment cannot be represented by 32-bit offsets.
    void append_value(const SemanticObjectGroup& group) {
        ensure_count(rows_.size(), 1U);
        ensure_count(roots_.size(), group.root_occurrences.size());
        ensure_count(fields_.size(), group.field_indexes.size());
        ensure_count(related_groups_.size(), group.related_object_groups.size());
        ensure_count(memory_state_facts_.size(), group.memory_state_fact_indexes.size());
        SemanticObjectGroupRow row;
        row.id = group.id;
        row.root_offset = checked_count(roots_.size());
        row.root_count = checked_count(group.root_occurrences.size());
        row.field_offset = checked_count(fields_.size());
        row.field_count = checked_count(group.field_indexes.size());
        row.related_offset = checked_count(related_groups_.size());
        row.related_count = checked_count(group.related_object_groups.size());
        row.memory_state_offset = checked_count(memory_state_facts_.size());
        row.memory_state_count = checked_count(group.memory_state_fact_indexes.size());
        row.incomplete = static_cast<std::uint8_t>(group.incomplete);
        row.stack_activation_ambiguous = static_cast<std::uint8_t>(group.stack_activation_ambiguous);
        row.lifetime_epoch = group.lifetime_epoch;
        if (group.observed_layout_shape) {
            row.has_observed_layout_shape = 1U;
            row.observed_layout_shape = *group.observed_layout_shape;
        }
        if (group.abstract_region) {
            row.has_abstract_region = 1U;
            row.abstract_region = *group.abstract_region;
        }
        if (group.origin) {
            row.has_origin = 1U;
            row.origin_kind = group.origin->kind;
            row.origin_strength = group.origin->strength;
            if (group.origin->address) {
                row.has_origin_address = 1U;
                row.origin_address_space = intern_address_space(group.origin->address->space.name());
                row.origin_address_offset = group.origin->address->offset;
            }
            if (group.origin->function_scope) {
                row.has_origin_function_scope = 1U;
                row.origin_function_scope = *group.origin->function_scope;
            }
        }
        roots_.reserve_for_append(group.root_occurrences.size());
        fields_.reserve_for_append(group.field_indexes.size());
        related_groups_.reserve_for_append(group.related_object_groups.size());
        memory_state_facts_.reserve_for_append(group.memory_state_fact_indexes.size());
        rows_.push_back(row);
        roots_.append_range(group.root_occurrences.begin(), group.root_occurrences.end());
        fields_.append_range(group.field_indexes.begin(), group.field_indexes.end());
        related_groups_.append_range(group.related_object_groups.begin(), group.related_object_groups.end());
        memory_state_facts_.append_range(group.memory_state_fact_indexes.begin(),
                                         group.memory_state_fact_indexes.end());
    }

    /// Appends a compact view while rebasing all segment coordinates into the destination table.
    /// @param group Source view whose ranges remain valid for the call duration.
    /// @return No value; source scalar facts and memberships retain their values.
    void append_view(const SemanticObjectGroupStorageView& group) {
        ensure_count(rows_.size(), 1U);
        ensure_count(roots_.size(), group.root_occurrences.size());
        ensure_count(fields_.size(), group.field_indexes.size());
        ensure_count(related_groups_.size(), group.related_object_groups.size());
        ensure_count(memory_state_facts_.size(), group.memory_state_fact_indexes.size());
        SemanticObjectGroupRow row;
        row.id = group.id;
        row.root_offset = checked_count(roots_.size());
        row.root_count = checked_count(group.root_occurrences.size());
        row.field_offset = checked_count(fields_.size());
        row.field_count = checked_count(group.field_indexes.size());
        row.related_offset = checked_count(related_groups_.size());
        row.related_count = checked_count(group.related_object_groups.size());
        row.memory_state_offset = checked_count(memory_state_facts_.size());
        row.memory_state_count = checked_count(group.memory_state_fact_indexes.size());
        row.incomplete = static_cast<std::uint8_t>(group.incomplete);
        row.stack_activation_ambiguous = static_cast<std::uint8_t>(group.stack_activation_ambiguous);
        row.lifetime_epoch = group.lifetime_epoch;
        if (group.observed_layout_shape) {
            row.has_observed_layout_shape = 1U;
            row.observed_layout_shape = *group.observed_layout_shape;
        }
        if (group.abstract_region) {
            row.has_abstract_region = 1U;
            row.abstract_region = *group.abstract_region;
        }
        if (group.origin) {
            row.has_origin = 1U;
            row.origin_kind = group.origin->kind;
            row.origin_strength = group.origin->strength;
            if (group.origin->address) {
                row.has_origin_address = 1U;
                row.origin_address_space = intern_address_space(group.origin->address->space.name());
                row.origin_address_offset = group.origin->address->offset;
            }
            if (group.origin->function_scope) {
                row.has_origin_function_scope = 1U;
                row.origin_function_scope = *group.origin->function_scope;
            }
        }
        roots_.reserve_for_append(group.root_occurrences.size());
        fields_.reserve_for_append(group.field_indexes.size());
        related_groups_.reserve_for_append(group.related_object_groups.size());
        memory_state_facts_.reserve_for_append(group.memory_state_fact_indexes.size());
        rows_.push_back(row);
        roots_.append_range(group.root_occurrences.begin(), group.root_occurrences.end());
        fields_.append_range(group.field_indexes.begin(), group.field_indexes.end());
        related_groups_.append_range(group.related_object_groups.begin(), group.related_object_groups.end());
        memory_state_facts_.append_range(group.memory_state_fact_indexes.begin(),
                                         group.memory_state_fact_indexes.end());
    }

    /// Checks a compact range before it is added to a 32-bit-offset segment.
    /// @param current Existing segment length.
    /// @param additional Number of rows to append.
    /// @return No value when the resulting end offset remains representable.
    /// @errors Throws std::length_error when the range exceeds compact coordinates.
    static void ensure_count(std::size_t current, std::size_t additional) {
        if (current > std::numeric_limits<std::uint32_t>::max() ||
            additional > std::numeric_limits<std::uint32_t>::max() - current)
            throw std::length_error{"Object-group segment exceeds compact 32-bit coordinates"};
    }

    /// Converts a checked row count or range offset into its fixed-width representation.
    /// @param count Host-size count to persist.
    /// @return 32-bit coordinate.
    /// @errors Throws std::length_error when the value is too large.
    static std::uint32_t checked_count(std::size_t count) {
        ensure_count(count, 0U);
        return static_cast<std::uint32_t>(count);
    }

    /// Mutable build staging values; released after compact() publishes fixed rows.
    std::vector<SemanticObjectGroup> staging_;
    /// Fixed object-group facts.
    SemanticRowTable<SemanticObjectGroupRow> rows_;
    /// Root occurrence memberships referenced by row ranges.
    SemanticRowTable<std::uint32_t> roots_;
    /// Owned field memberships referenced by row ranges.
    SemanticRowTable<std::uint32_t> fields_;
    /// Related candidate-group memberships referenced by row ranges.
    SemanticRowTable<std::uint32_t> related_groups_;
    /// Memory-state fact memberships referenced by row ranges.
    SemanticRowTable<std::uint32_t> memory_state_facts_;
    /// Interned origin address-space dictionary.
    SemanticRowTable<SemanticObjectGroupAddressSpaceRow> address_spaces_;
    /// Shared origin address-space UTF-8 labels.
    SemanticRowTable<char> text_bytes_;
    /// Distinguishes an intentionally compact empty table from an active builder.
    bool compacted_{};
};

/// Describes one byte or bit observation from a memory read or write.
struct SemanticFieldObservation final {
    /// Candidate owner group for this relative offset; alternatives remain separate groups.
    std::uint32_t owner_group{};
    /// Signed byte displacement from the current owner or rebased subobject origin.
    std::int64_t byte_offset{};
    /// Physical memory access width, in bytes.
    std::uint32_t access_width_bytes{};
    /// One contiguous physical memory range; absent for whole accesses and physically scattered observations.
    std::optional<SemanticBitRange> logical_bits;
    /// Coordinate-paired ranges when a packed field's value range differs from its physical memory interval.
    std::vector<SemanticBitRangeMapping> bit_mappings;
    /// Byte stride for an affine indexed field observation, when proven.
    std::optional<std::int64_t> array_stride_bytes;
    /// Independent index terms for multidimensional or strength-reduced accesses.
    std::vector<SemanticAddressIndexTerm> address_terms;
    /// Source access operation occurrence retained as compact provenance.
    std::uint32_t operation_occurrence{};
    /// SSA value occurrence carrying the logical field contents, when available; packed reads bind to the extracted
    /// lane value rather than the wider physical LOAD container when an exact range mapping is known.
    std::optional<std::uint32_t> content_occurrence;
    /// Local guard rendering retained for display until typed guard contracts are available.
    std::string guard;
    /// Strength of the field ownership and offset evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context fact qualifying the access, or UINT32_MAX when no guard is available.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// True when the memory operation writes the represented bytes.
    bool is_write{};
    /// Stable client hypothesis identity; empty means this row is grounded only in machine observations.
    std::string user_hypothesis_id;
    /// Immediate prior field row in the call-projection provenance chain. The first row points to an original local
    /// observation; a projected source may itself be projected, so consumers can reconstruct every call boundary.
    std::optional<std::uint32_t> projection_source_field;
    /// Call operation that supplies the receiver view for this projected field observation.
    std::optional<std::uint32_t> projection_call_occurrence;
    /// Exact actual argument occurrence paired with the projected callee formal at this callsite.
    std::optional<std::uint32_t> projection_actual_occurrence;
    /// Signed caller-side pointer displacement composed with the immediate source row's offset; zero is valid for an
    /// unadjusted receiver and still records an exact callsite projection. The full offset is accumulated by following
    /// the prior-row chain to the original machine observation.
    std::optional<std::int64_t> projection_byte_displacement;
};

/// Fixed-layout row for one field observation; payload coordinates refer to flat generation-owned arenas.
/// Keeping this row trivially copyable lets the service spill canonical field facts without persisting C++ pointers,
/// allocator state, or one nested allocation per observation.
struct SemanticFieldObservationRow final {
    /// Candidate object group that owns this relative access.
    std::uint32_t owner_group{};
    /// Signed byte displacement from the object or rebased subobject origin.
    std::int64_t byte_offset{};
    /// Physical byte width of the source memory operation.
    std::uint32_t access_width_bytes{};
    /// First bit of a contiguous logical memory range, or zero when absent.
    std::uint32_t logical_begin_bit{};
    /// Exclusive end bit of a contiguous logical memory range, or zero when absent.
    std::uint32_t logical_end_bit{};
    /// First mapping row in the flat value-to-memory bit-map arena.
    std::uint32_t bit_mapping_offset{};
    /// Number of mapping rows in the flat value-to-memory bit-map arena.
    std::uint32_t bit_mapping_count{};
    /// Signed byte stride for a proven affine array access, or zero when absent.
    std::int64_t array_stride_bytes{};
    /// First address-index term in the flat affine-term arena.
    std::uint32_t address_term_offset{};
    /// Number of address-index terms in the flat affine-term arena.
    std::uint32_t address_term_count{};
    /// Source access operation occurrence retained for provenance.
    std::uint32_t operation_occurrence{};
    /// Logical contents occurrence, or the invalid-index sentinel when absent.
    std::uint32_t content_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// First byte in the flat guard-text arena.
    std::uint32_t guard_text_offset{};
    /// Guard-text byte count.
    std::uint32_t guard_text_size{};
    /// Strength of field ownership and byte-offset evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context row qualifying this access, or the invalid-index sentinel when absent.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First byte in the flat client-hypothesis-text arena.
    std::uint32_t hypothesis_text_offset{};
    /// Client-hypothesis-text byte count.
    std::uint32_t hypothesis_text_size{};
    /// Immediate source field row for call-projected observations, or the invalid-index sentinel.
    std::uint32_t projection_source_field{std::numeric_limits<std::uint32_t>::max()};
    /// Call operation occurrence for a projected field, or the invalid-index sentinel.
    std::uint32_t projection_call_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// Actual pointer argument occurrence for a projected field, or the invalid-index sentinel.
    std::uint32_t projection_actual_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// Signed pointer displacement for a projected field, meaningful when its flag is set.
    std::int64_t projection_byte_displacement{};
    /// Presence flags for optional values and write direction.
    std::uint16_t flags{};
};
static_assert(std::is_trivially_copyable_v<SemanticFieldObservationRow>);

/// Owns only the selected numeric and text ranges when a field view is served from evictable fact pages.
/// @invariants The vectors are immutable after publication so spans and string views stay valid.
struct SemanticFieldObservationViewPayload final {
    /// Coordinate-paired packed-bit mappings selected for one field observation.
    std::vector<SemanticBitRangeMapping> bit_mappings;
    /// Affine address terms selected for one field observation.
    std::vector<SemanticAddressIndexTerm> address_terms;
    /// Guard bytes selected for one field observation.
    std::vector<char> guard_text;
    /// User-hypothesis identity bytes selected for one field observation.
    std::vector<char> hypothesis_text;
};

/// Read-only view over one packed field row and its flat payload ranges.
/// Contiguous views borrow table storage; page-backed views retain copies of only their selected payload ranges.
struct SemanticFieldObservationView final {
    /// Candidate owner group for this relative offset.
    std::uint32_t owner_group{};
    /// Signed byte displacement from the current owner or rebased subobject origin.
    std::int64_t byte_offset{};
    /// Physical memory access width, in bytes.
    std::uint32_t access_width_bytes{};
    /// One contiguous physical memory range, absent for whole or scattered accesses.
    std::optional<SemanticBitRange> logical_bits;
    /// Coordinate-paired mappings between logical value bits and physical memory bits.
    std::span<const SemanticBitRangeMapping> bit_mappings;
    /// Byte stride for an affine indexed access, when proven.
    std::optional<std::int64_t> array_stride_bytes;
    /// Independent dynamic address terms for this field path.
    std::span<const SemanticAddressIndexTerm> address_terms;
    /// Source access operation occurrence.
    std::uint32_t operation_occurrence{};
    /// SSA value occurrence carrying logical field contents, when available.
    std::optional<std::uint32_t> content_occurrence;
    /// Local guard rendering retained for display.
    std::string_view guard;
    /// Strength of field ownership and offset evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::must};
    /// Context fact qualifying this access, or UINT32_MAX when absent.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// True when the memory operation writes the represented bytes.
    bool is_write{};
    /// Stable client hypothesis identity; empty for machine-only facts.
    std::string_view user_hypothesis_id;
    /// Immediate prior field row in a call-projection provenance chain.
    std::optional<std::uint32_t> projection_source_field;
    /// Call operation occurrence that supplies the projected receiver.
    std::optional<std::uint32_t> projection_call_occurrence;
    /// Actual argument occurrence paired with the projected callee formal.
    std::optional<std::uint32_t> projection_actual_occurrence;
    /// Caller-side pointer displacement composed with the source field offset.
    std::optional<std::int64_t> projection_byte_displacement;
    /// Keeps selected numeric or text payload ranges alive when their source pages may be evicted.
    std::shared_ptr<const SemanticFieldObservationViewPayload> payload_owner;

    /// Reconstructs the owning public contract for APIs that require retained strings and vectors.
    /// @return Full independent field observation with copied payloads.
    [[nodiscard]] SemanticFieldObservation to_value() const {
        SemanticFieldObservation value;
        value.owner_group = owner_group;
        value.byte_offset = byte_offset;
        value.access_width_bytes = access_width_bytes;
        value.logical_bits = logical_bits;
        value.bit_mappings.assign(bit_mappings.begin(), bit_mappings.end());
        value.array_stride_bytes = array_stride_bytes;
        value.address_terms.assign(address_terms.begin(), address_terms.end());
        value.operation_occurrence = operation_occurrence;
        value.content_occurrence = content_occurrence;
        value.guard = std::string{guard};
        value.strength = strength;
        value.context_id = context_id;
        value.is_write = is_write;
        value.user_hypothesis_id = std::string{user_hypothesis_id};
        value.projection_source_field = projection_source_field;
        value.projection_call_occurrence = projection_call_occurrence;
        value.projection_actual_occurrence = projection_actual_occurrence;
        value.projection_byte_displacement = projection_byte_displacement;
        return value;
    }
};

/// Stores canonical field observations as fixed scalar rows plus flat typed payload arenas.
/// Construction is append-only except for guard and hypothesis text replacement; copies share immutable spill owners
/// through SemanticRowTable and detach before a later projection mutates row membership. Paged numeric side arenas
/// copy only the selected row ranges into view-owned storage so cache eviction cannot invalidate client spans.
class SemanticFieldObservationTable final {
private:
    /// Encodes presence without inflating each fixed row with several optional-value wrappers.
    enum Flag : std::uint16_t {
        has_logical_bits = 1U << 0U,
        has_array_stride = 1U << 1U,
        has_content_occurrence = 1U << 2U,
        is_write = 1U << 3U,
        has_projection_source = 1U << 4U,
        has_projection_call = 1U << 5U,
        has_projection_actual = 1U << 6U,
        has_projection_displacement = 1U << 7U,
    };

public:
    /// Row type exposed by materializing iteration for compatibility with owning client contracts.
    using value_type = SemanticFieldObservation;

    /// Input iterator that materializes one owning row when dereferenced.
    /// Hot service scans should use `views()` to avoid rebuilding nested payloads per row.
    class const_iterator final {
    public:
        /// Declares the owner value yielded by this iterator.
        using value_type = SemanticFieldObservation;
        /// Difference type used by standard input-range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Input iterator category reflects that dereference replaces this cursor's cached owning value.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category that avoids promising stable references across cursor advancement.
        using iterator_category = std::input_iterator_tag;
        /// Reference type is the cursor's read-only materialization cache.
        using reference = const value_type&;
        /// Pointer type addresses the iterator's most recent cached materialization.
        using pointer = const value_type*;

        /// Creates an unbound cursor required by standard iterator concepts.
        const_iterator() = default;

        /// Creates an end or row-position cursor owned by one field table.
        /// @param table Parent table whose rows this cursor reads.
        /// @param index Dense field row index, including the one-past-end position.
        const_iterator(const SemanticFieldObservationTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current owning row into this cursor's stable cache.
        /// @return A complete row whose variable-size payloads own their bytes; advancing and dereferencing this
        ///         cursor may replace the cached value.
        reference operator*() const {
            cached_row_ = table_->get(index_);
            return cached_row_;
        }

        /// Materializes a row for ordinary pointer-style iterator access.
        /// @return Pointer valid until this iterator is dereferenced or advanced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense field row.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept {
            ++index_;
            return *this;
        }

        /// Advances to the next dense field row while preserving the prior cursor value.
        /// @return The cursor value from before advancement.
        const_iterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }

        /// Compares table identity and dense row index.
        /// @param left Cursor on the left side of the comparison.
        /// @param right Cursor on the right side of the comparison.
        /// @return True when both cursors name the same position in the same table.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

        /// Computes a same-table dense row distance for indexed provenance calculations.
        /// @param left Cursor whose index is the minuend.
        /// @param right Cursor whose index is the subtrahend.
        /// @return Signed row count between the cursors.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) noexcept {
            return static_cast<difference_type>(left.index_) - static_cast<difference_type>(right.index_);
        }

    private:
        /// Parent row table; cursors do not outlive its model generation.
        const SemanticFieldObservationTable* table_{};
        /// Dense position into the parent table.
        std::size_t index_{};
        /// Per-cursor owner used only for `operator->` compatibility.
        mutable value_type cached_row_;
    };

    /// Creates an empty field table ready for canonical construction.
    SemanticFieldObservationTable() = default;

    /// Copies resident arenas or shares the immutable row mapping pinned by the source.
    /// @param other Existing field table whose row sequence is copied exactly.
    SemanticFieldObservationTable(const SemanticFieldObservationTable& other) = default;

    /// Copies resident arenas or shares the immutable row mapping pinned by the source.
    /// @param other Existing table whose row sequence replaces this value.
    /// @return This table after replacement.
    SemanticFieldObservationTable& operator=(const SemanticFieldObservationTable& other) = default;

    /// Transfers fixed rows and their payload arenas without copying nested field data.
    /// @param other Table whose storage is transferred.
    SemanticFieldObservationTable(SemanticFieldObservationTable&& other) noexcept = default;

    /// Transfers fixed rows and their payload arenas without copying nested field data.
    /// @param other Table whose storage replaces this value.
    /// @return This table after replacement.
    SemanticFieldObservationTable& operator=(SemanticFieldObservationTable&& other) noexcept = default;

    /// Returns the number of canonical field observations.
    /// @return Dense row count shared by all side arenas' range references.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the field fact table has no observations.
    /// @return True when its row count is zero.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether all nonempty fixed and payload segments use external immutable backing.
    /// @return True when the fixed rows and every populated arena are externally backed.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (bit_mappings_.empty() || bit_mappings_.is_backed()) &&
               (address_terms_.empty() || address_terms_.is_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Reports whether all nonempty fixed and payload segments use the bounded page provider.
    /// @return True when every populated field segment is served by evictable pages.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return rows_.is_paged_backed() &&
               (bit_mappings_.empty() || bit_mappings_.is_paged_backed()) &&
               (address_terms_.empty() || address_terms_.is_paged_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_paged_backed());
    }

    /// Reports fixed and flat payload bytes supplied by the external backing owner.
    /// @return Sum of row and arena bytes, excluding file headers and alignment padding.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + bit_mappings_.backed_bytes() + address_terms_.backed_bytes() +
               text_bytes_.backed_bytes();
    }

    /// Reports currently resident vector capacity for all four canonical table segments.
    /// @return Row and side-arena capacity bytes, excluding allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        const auto byte_count = [](std::size_t count, std::size_t width) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            if (count > std::numeric_limits<std::uint64_t>::max() / width)
                return maximum;
            return static_cast<std::uint64_t>(count) * static_cast<std::uint64_t>(width);
        };
        const auto add = [](std::uint64_t left, std::uint64_t right) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            return right > maximum - left ? maximum : left + right;
        };
        return add(add(byte_count(rows_.capacity(), sizeof(SemanticFieldObservationRow)),
                       byte_count(bit_mappings_.capacity(), sizeof(SemanticBitRangeMapping))),
                   add(byte_count(address_terms_.capacity(), sizeof(SemanticAddressIndexTerm)),
                       byte_count(text_bytes_.capacity(), sizeof(char))));
    }

    /// Returns lightweight views over every field fact for service scans.
    /// @return Repeatable input range; paged views own selected numeric ranges, while text retains table lifetime.
    [[nodiscard]] auto views() const {
        return std::views::iota(std::size_t{0U}, size()) |
               std::views::transform([this](std::size_t index) { return view(index); });
    }

    /// Returns an owning field value reconstructed from one canonical row and its arenas.
    /// @param index Dense field row index.
    /// @return Full value-owned field fact for clients, builders, or snapshots.
    /// @errors Throws std::out_of_range when the row index is not present and std::runtime_error when page storage fails.
    [[nodiscard]] SemanticFieldObservation get(std::size_t index) const {
        return view(index).to_value();
    }

    /// Returns a field's packed-map row count without paging or copying its numeric payload.
    /// @param index Dense field row index.
    /// @return Number of logical-to-physical bit mappings in the field's canonical payload.
    /// @errors Throws std::out_of_range when the row index is not present.
    [[nodiscard]] std::uint32_t bit_mapping_count(std::size_t index) const {
        return read_row(index).bit_mapping_count;
    }

    /// Checks whether one field has affine indexing without paging its nested address-term payload.
    /// @param index Dense field row index.
    /// @return True when a byte stride or at least one dynamic index term qualifies the access.
    /// @errors Throws std::out_of_range when the row index is not present.
    [[nodiscard]] bool has_affine_address(std::size_t index) const {
        const auto row = read_row(index);
        return (row.flags & static_cast<std::uint16_t>(has_array_stride)) != 0U || row.address_term_count != 0U;
    }

    /// Returns a checked view over one canonical field observation.
    /// @param index Dense field row index.
    /// @return View whose contiguous ranges borrow this table and whose paged ranges own selected copies.
    /// @errors Throws std::out_of_range when the row index is not present and std::runtime_error when page storage fails.
    [[nodiscard]] SemanticFieldObservationView view(std::size_t index) const {
        const auto row = read_row(index);
        const auto row_has = [&](Flag flag) { return (row.flags & static_cast<std::uint16_t>(flag)) != 0U; };
        std::shared_ptr<SemanticFieldObservationViewPayload> payload_owner;
        std::span<const SemanticBitRangeMapping> bit_mappings;
        std::span<const SemanticAddressIndexTerm> address_terms;
        const auto ensure_payload_owner = [&]() -> SemanticFieldObservationViewPayload& {
            if (!payload_owner)
                payload_owner = std::make_shared<SemanticFieldObservationViewPayload>();
            return *payload_owner;
        };
        if (bit_mappings_.is_paged_backed()) {
            // Copy just the selected range: a view must never retain spans into frames that the shared cache may evict.
            auto selected_bit_mappings = bit_mappings_.read_range(row.bit_mapping_offset, row.bit_mapping_count);
            if (!selected_bit_mappings)
                throw std::runtime_error{"Cannot read packed field mappings: " +
                                         selected_bit_mappings.error().message};
            auto& owned = ensure_payload_owner();
            owned.bit_mappings = std::move(*selected_bit_mappings);
            bit_mappings = std::span<const SemanticBitRangeMapping>{
                owned.bit_mappings.data(), owned.bit_mappings.size()};
        } else {
            bit_mappings = arena_range(bit_mappings_, row.bit_mapping_offset, row.bit_mapping_count);
        }
        if (address_terms_.is_paged_backed()) {
            auto selected_address_terms = address_terms_.read_range(row.address_term_offset, row.address_term_count);
            if (!selected_address_terms)
                throw std::runtime_error{"Cannot read affine field terms: " + selected_address_terms.error().message};
            auto& owned = ensure_payload_owner();
            owned.address_terms = std::move(*selected_address_terms);
            address_terms = std::span<const SemanticAddressIndexTerm>{
                owned.address_terms.data(), owned.address_terms.size()};
        } else {
            address_terms = arena_range(address_terms_, row.address_term_offset, row.address_term_count);
        }
        std::string_view guard;
        std::string_view hypothesis;
        if (text_bytes_.is_paged_backed()) {
            // Copy the selected strings because a cache frame may be reused as soon as this read returns.
            auto selected_guard = text_bytes_.read_range(row.guard_text_offset, row.guard_text_size);
            if (!selected_guard)
                throw std::runtime_error{"Cannot read field guard text: " + selected_guard.error().message};
            auto selected_hypothesis = text_bytes_.read_range(row.hypothesis_text_offset,
                                                              row.hypothesis_text_size);
            if (!selected_hypothesis)
                throw std::runtime_error{"Cannot read field hypothesis text: " +
                                         selected_hypothesis.error().message};
            auto& owned = ensure_payload_owner();
            owned.guard_text = std::move(*selected_guard);
            owned.hypothesis_text = std::move(*selected_hypothesis);
            guard = owned.guard_text.empty()
                        ? std::string_view{}
                        : std::string_view{owned.guard_text.data(), owned.guard_text.size()};
            hypothesis = owned.hypothesis_text.empty()
                             ? std::string_view{}
                             : std::string_view{owned.hypothesis_text.data(), owned.hypothesis_text.size()};
        } else {
            guard = view_text(row.guard_text_offset, row.guard_text_size);
            hypothesis = view_text(row.hypothesis_text_offset, row.hypothesis_text_size);
        }
        return SemanticFieldObservationView{
            .owner_group = row.owner_group,
            .byte_offset = row.byte_offset,
            .access_width_bytes = row.access_width_bytes,
            .logical_bits = row_has(has_logical_bits)
                                ? std::optional<SemanticBitRange>{
                                      SemanticBitRange{row.logical_begin_bit, row.logical_end_bit}}
                                : std::nullopt,
            .bit_mappings = bit_mappings,
            .array_stride_bytes = row_has(has_array_stride)
                                      ? std::optional<std::int64_t>{row.array_stride_bytes}
                                      : std::nullopt,
            .address_terms = address_terms,
            .operation_occurrence = row.operation_occurrence,
            .content_occurrence = row_has(has_content_occurrence)
                                      ? std::optional<std::uint32_t>{row.content_occurrence}
                                      : std::nullopt,
            .guard = guard,
            .strength = row.strength,
            .context_id = row.context_id,
            .is_write = row_has(is_write),
            .user_hypothesis_id = hypothesis,
            .projection_source_field = row_has(has_projection_source)
                                           ? std::optional<std::uint32_t>{row.projection_source_field}
                                           : std::nullopt,
            .projection_call_occurrence = row_has(has_projection_call)
                                              ? std::optional<std::uint32_t>{row.projection_call_occurrence}
                                              : std::nullopt,
            .projection_actual_occurrence = row_has(has_projection_actual)
                                                ? std::optional<std::uint32_t>{row.projection_actual_occurrence}
                                                : std::nullopt,
            .projection_byte_displacement = row_has(has_projection_displacement)
                                                ? std::optional<std::int64_t>{row.projection_byte_displacement}
                                                : std::nullopt,
            .payload_owner = std::move(payload_owner),
        };
    }

    /// Reads one row through the owning value interface used by existing callers.
    /// @param index Dense field row index.
    /// @return Complete value-owned field observation.
    /// @errors Throws std::out_of_range when the row index is not present and std::runtime_error when page storage fails.
    [[nodiscard]] SemanticFieldObservation operator[](std::size_t index) const { return get(index); }

    /// Returns an iterator to the first owning field row.
    /// @return Cursor at row zero.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0U}; }

    /// Returns an iterator one past the final owning field row.
    /// @return Cursor at the table's current size.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size()}; }

    /// Returns the first owning field row.
    /// @return A complete row value.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticFieldObservation front() const { return get(0U); }

    /// Returns the final owning field row.
    /// @return A complete row value.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticFieldObservation back() const {
        if (empty())
            throw std::out_of_range{"The final semantic field row was requested from an empty table"};
        return get(size() - 1U);
    }

    /// Reserves fixed row capacity before a known append batch.
    /// @param count Minimum number of rows to reserve.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Encodes one owning field fact into its fixed row and flat payload arenas.
    /// @param value Complete source fact whose variable payload ownership is transferred where possible.
    /// @return No value; the new dense row index is the previous size.
    /// @errors Throws std::length_error when an arena range cannot fit its 32-bit compact handle.
    void push_back(SemanticFieldObservation value) {
        SemanticFieldObservationRow row;
        row.owner_group = value.owner_group;
        row.byte_offset = value.byte_offset;
        row.access_width_bytes = value.access_width_bytes;
        if (value.logical_bits) {
            row.flags |= has_logical_bits;
            row.logical_begin_bit = value.logical_bits->begin_bit;
            row.logical_end_bit = value.logical_bits->end_bit;
        }
        row.bit_mapping_offset = checked_offset(bit_mappings_.size());
        row.bit_mapping_count = checked_count(value.bit_mappings.size());
        bit_mappings_.append_range(std::make_move_iterator(value.bit_mappings.begin()),
                                   std::make_move_iterator(value.bit_mappings.end()));
        if (value.array_stride_bytes) {
            row.flags |= has_array_stride;
            row.array_stride_bytes = *value.array_stride_bytes;
        }
        row.address_term_offset = checked_offset(address_terms_.size());
        row.address_term_count = checked_count(value.address_terms.size());
        address_terms_.append_range(std::make_move_iterator(value.address_terms.begin()),
                                    std::make_move_iterator(value.address_terms.end()));
        row.operation_occurrence = value.operation_occurrence;
        if (value.content_occurrence) {
            row.flags |= has_content_occurrence;
            row.content_occurrence = *value.content_occurrence;
        }
        append_text(value.guard, row.guard_text_offset, row.guard_text_size);
        row.strength = value.strength;
        row.context_id = value.context_id;
        if (value.is_write)
            row.flags |= is_write;
        append_text(value.user_hypothesis_id, row.hypothesis_text_offset, row.hypothesis_text_size);
        if (value.projection_source_field) {
            row.flags |= has_projection_source;
            row.projection_source_field = *value.projection_source_field;
        }
        if (value.projection_call_occurrence) {
            row.flags |= has_projection_call;
            row.projection_call_occurrence = *value.projection_call_occurrence;
        }
        if (value.projection_actual_occurrence) {
            row.flags |= has_projection_actual;
            row.projection_actual_occurrence = *value.projection_actual_occurrence;
        }
        if (value.projection_byte_displacement) {
            row.flags |= has_projection_displacement;
            row.projection_byte_displacement = *value.projection_byte_displacement;
        }
        rows_.push_back(std::move(row));
    }

    /// Appends one snapshot batch while rebasing its arena handles into this table's dense coordinates.
    /// @param source Source batch table whose rows are appended in their original order.
    /// @return No value; source is cleared after a successful nonempty append.
    /// @pre Source and destination are distinct table objects.
    /// @errors Throws std::length_error if any combined arena exceeds the compact 32-bit handle range.
    /// @sideeffects The empty-destination fast path transfers all resident or mapped segments without decoding rows.
    void append_from(SemanticFieldObservationTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && bit_mappings_.empty() && address_terms_.empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }

        const auto row_base = rows_.size();
        const auto mapping_base = checked_offset(bit_mappings_.size());
        const auto address_term_base = checked_offset(address_terms_.size());
        const auto text_base = checked_offset(text_bytes_.size());
        const auto ensure_combined_count = [](std::uint32_t base, std::size_t additional) {
            if (additional > std::numeric_limits<std::uint32_t>::max() - base)
                throw std::length_error{"Combined semantic field payload exceeds compact arena handles"};
        };
        ensure_combined_count(checked_count(row_base), source.size());
        ensure_combined_count(mapping_base, source.bit_mappings_.size());
        ensure_combined_count(address_term_base, source.address_terms_.size());
        ensure_combined_count(text_base, source.text_bytes_.size());

        rows_.reserve_for_append(source.size());
        bit_mappings_.reserve_for_append(source.bit_mappings_.size());
        address_terms_.reserve_for_append(source.address_terms_.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.bit_mapping_offset += mapping_base;
            row.address_term_offset += address_term_base;
            row.guard_text_offset += text_base;
            row.hypothesis_text_offset += text_base;
            rows_.push_back(std::move(row));
        }
        bit_mappings_.append_range(source.bit_mappings_.begin(), source.bit_mappings_.end());
        address_terms_.append_range(source.address_terms_.begin(), source.address_terms_.end());
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        source.clear();
    }

    /// Replaces only the guard text range while preserving stable field identity and other payload references.
    /// @param index Dense field row to update.
    /// @param text New normalized guard rendering.
    /// @return No value; the previous arena bytes remain unreachable until final table spill/rebuild.
    /// @errors Throws std::out_of_range for an invalid row and std::length_error for an oversized arena.
    void replace_guard(std::size_t index, std::string_view text) {
        auto row = read_row(index);
        append_text(text, row.guard_text_offset, row.guard_text_size);
        rows_.replace(index, row);
    }

    /// Replaces only the client hypothesis identity for one field row.
    /// @param index Dense field row to update.
    /// @param text New stable hypothesis identity, or empty for a machine-only fact.
    /// @return No value; the previous arena bytes remain unreachable until final table spill/rebuild.
    /// @errors Throws std::out_of_range for an invalid row and std::length_error for an oversized arena.
    void replace_hypothesis(std::size_t index, std::string_view text) {
        auto row = read_row(index);
        append_text(text, row.hypothesis_text_offset, row.hypothesis_text_size);
        rows_.replace(index, row);
    }

    /// Replaces the optional callsite handle used to validate projected field provenance.
    /// @param index Dense field row whose callsite handle changes.
    /// @param occurrence New call operation occurrence, or no value to model missing provenance.
    /// @return No value; the row keeps its stable field identity and all non-callsite payload ranges.
    /// @errors Throws std::out_of_range when the row index is not present.
    void replace_projection_call_occurrence(std::size_t index, std::optional<std::uint32_t> occurrence) {
        auto row = read_row(index);
        if (occurrence) {
            row.flags |= has_projection_call;
            row.projection_call_occurrence = *occurrence;
        } else {
            row.flags &= static_cast<std::uint16_t>(~has_projection_call);
            row.projection_call_occurrence = std::numeric_limits<std::uint32_t>::max();
        }
        rows_.replace(index, row);
    }

    /// Replaces the path context, display guard, and certainty for one existing machine access.
    /// @param index Dense field row whose path evidence was refined.
    /// @param context_id Canonical context row selected by the memory-state resolver.
    /// @param guard Normalized guard text for that selected path.
    /// @param strength Resulting evidence certainty after path refinement.
    /// @return No value; access identity, bit coordinates, and provenance handles remain unchanged.
    /// @errors Throws std::out_of_range for an invalid row and std::length_error for an oversized text arena.
    void replace_context_and_guard(std::size_t index, std::uint32_t context_id, std::string_view guard,
                                   SemanticEvidenceStrength strength) {
        auto row = read_row(index);
        append_text(guard, row.guard_text_offset, row.guard_text_size);
        row.context_id = context_id;
        row.strength = strength;
        rows_.replace(index, row);
    }

    /// Removes rows matching a predicate by rebuilding all flat ranges in dense order.
    /// @tparam Predicate Callable accepting a const owning field observation.
    /// @param predicate Returns true for rows to discard.
    /// @return No value; every retained row receives fresh compact arena ranges.
    /// @sideeffects Allocates a replacement table before releasing this table's previous resident or mapped storage.
    template <typename Predicate>
    void erase_if(Predicate predicate) {
        SemanticFieldObservationTable replacement;
        replacement.reserve(size());
        for (const auto& row : *this)
            if (!predicate(row))
                replacement.push_back(row);
        *this = std::move(replacement);
    }

    /// Releases every resident or externally backed row and payload segment.
    /// @return No value; the table becomes empty and ready for construction.
    void clear() noexcept {
        rows_.clear();
        bit_mappings_.clear();
        address_terms_.clear();
        text_bytes_.clear();
    }

    /// Exposes the fixed row segment to the service-owned spill writer.
    /// @return Mutable row segment; callers may only bind it as part of an atomic multi-segment spill.
    [[nodiscard]] SemanticRowTable<SemanticFieldObservationRow>& row_segment() noexcept { return rows_; }
    /// Exposes the fixed row segment for checked read-only inspection.
    /// @return Const row segment that preserves resident, contiguous, or page-backed access semantics.
    [[nodiscard]] const SemanticRowTable<SemanticFieldObservationRow>& row_segment() const noexcept { return rows_; }

    /// Exposes the flat bit-map segment to the service-owned spill writer.
    /// @return Mutable bit-map segment paired with the same owner as the fixed rows.
    [[nodiscard]] SemanticRowTable<SemanticBitRangeMapping>& bit_mapping_segment() noexcept { return bit_mappings_; }
    /// Exposes the flat bit-map segment for read-only inspection.
    /// @return Const segment whose rows remain associated with their field table owner.
    [[nodiscard]] const SemanticRowTable<SemanticBitRangeMapping>& bit_mapping_segment() const noexcept {
        return bit_mappings_;
    }

    /// Exposes the flat affine-term segment to the service-owned spill writer.
    /// @return Mutable address-term segment paired with the same owner as the fixed rows.
    [[nodiscard]] SemanticRowTable<SemanticAddressIndexTerm>& address_term_segment() noexcept { return address_terms_; }
    /// Exposes the flat affine-term segment for read-only inspection.
    /// @return Const segment whose rows remain associated with their field table owner.
    [[nodiscard]] const SemanticRowTable<SemanticAddressIndexTerm>& address_term_segment() const noexcept {
        return address_terms_;
    }

    /// Exposes the flat UTF-8 text segment to the service-owned spill writer.
    /// @return Mutable text-byte segment paired with the same owner as the fixed rows.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }
    /// Exposes the flat UTF-8 text segment for read-only inspection.
    /// @return Const byte segment whose rows remain associated with their field table owner.
    [[nodiscard]] const SemanticRowTable<char>& text_segment() const noexcept { return text_bytes_; }

private:
    /// Copies one fixed field row through the same checked path used by an evictable page view.
    /// @param index Dense row ordinal within the field table.
    /// @return A stable row value suitable for resolving arena ranges or copy-on-write mutation.
    /// @errors Throws std::out_of_range for an absent row and std::runtime_error for a page-provider failure.
    [[nodiscard]] SemanticFieldObservationRow read_row(std::size_t index) const {
        if (index >= rows_.size())
            throw std::out_of_range{"Semantic field observation index is out of range"};
        const auto result = rows_.read(index);
        if (!result)
            throw std::runtime_error{"Cannot read semantic field observation row: " + result.error().message};
        return *result;
    }

    /// Converts a flat arena start into its fixed-width row handle.
    /// @param size Current arena row count.
    /// @return Checked 32-bit offset.
    /// @errors Throws std::length_error when the handle space is exhausted.
    [[nodiscard]] static std::uint32_t checked_offset(std::size_t size) {
        return checked_count(size);
    }

    /// Converts a payload length into its fixed-width row count.
    /// @param size Payload element count.
    /// @return Checked 32-bit count.
    /// @errors Throws std::length_error when the compact count cannot represent the payload.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t size) {
        if (size > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic field payload exceeds the compact 32-bit arena range"};
        return static_cast<std::uint32_t>(size);
    }

    /// Returns a typed payload subrange without forming a pointer from an empty arena.
    /// @tparam Row Fixed-layout arena row type.
    /// @param table Arena containing the requested payload.
    /// @param offset First payload row.
    /// @param count Number of payload rows.
    /// @return Empty or bounded read-only span into the arena.
    template <typename Row>
    [[nodiscard]] static std::span<const Row> arena_range(const SemanticRowTable<Row>& table,
                                                          std::uint32_t offset, std::uint32_t count) noexcept {
        if (count == 0U)
            return {};
        return std::span<const Row>{table.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Appends text bytes without per-observation heap allocations.
    /// @param text Text to preserve exactly as UTF-8 bytes.
    /// @param offset Receives the first byte offset in the flat text arena.
    /// @param count Receives the encoded byte length.
    /// @return No value; empty strings use a zero-length range.
    /// @errors Throws std::length_error when the flat text arena range exceeds 32-bit handles.
    void append_text(std::string_view text, std::uint32_t& offset, std::uint32_t& count) {
        offset = checked_offset(text_bytes_.size());
        count = checked_count(text.size());
        text_bytes_.append_range(text.begin(), text.end());
    }

    /// Returns a view over an arena string while avoiding null-pointer arithmetic for empty strings.
    /// @param offset First byte of the string.
    /// @param count Encoded byte length.
    /// @return Empty view or the exact stored byte sequence.
    [[nodiscard]] std::string_view view_text(std::uint32_t offset, std::uint32_t count) const noexcept {
        return count == 0U ? std::string_view{}
                           : std::string_view{text_bytes_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Reconstructs an owning string from its flat arena range.
    /// @param offset First byte of the string.
    /// @param count Encoded byte length.
    /// @return Copy of the exact text payload.
    [[nodiscard]] std::string copy_text(std::uint32_t offset, std::uint32_t count) const {
        const auto view = view_text(offset, count);
        return std::string{view};
    }

    /// Fixed-size semantic field coordinates and provenance handles.
    SemanticRowTable<SemanticFieldObservationRow> rows_;
    /// Flat value-to-memory range mappings shared by all field rows.
    SemanticRowTable<SemanticBitRangeMapping> bit_mappings_;
    /// Flat affine address-index terms shared by all field rows.
    SemanticRowTable<SemanticAddressIndexTerm> address_terms_;
    /// Flat guard and client-hypothesis UTF-8 bytes addressed by row ranges.
    SemanticRowTable<char> text_bytes_;
};

/// Classifies the address overlap between two machine-observed memory ranges.
enum class SemanticMemoryAliasKind : std::uint8_t {
    /// Complete address evidence proves that the two byte ranges are disjoint.
    no_alias,
    /// Both accesses name the same exact byte range under a closed address interpretation.
    must_alias,
    /// Exact coordinates prove overlap, while access widths or starting positions differ.
    must_overlap,
    /// Available points-to or symbolic-index alternatives allow overlap but do not prove it.
    may_alias,
    /// The available model cannot decide whether the ranges overlap.
    unknown,
};

/// Maps one proven shared memory fragment into each access's byte/bit coordinate system.
struct SemanticMemoryBitMapping final {
    /// Inclusive first bit in the left access value's address-ordered physical byte container.
    std::uint64_t left_begin_bit{};
    /// Exclusive end bit in the left access value's address-ordered physical byte container.
    std::uint64_t left_end_bit{};
    /// Inclusive first bit in the right access value's address-ordered physical byte container.
    std::uint64_t right_begin_bit{};
    /// Exclusive end bit in the right access value's address-ordered physical byte container.
    std::uint64_t right_end_bit{};

    /// Compares both side mappings for one common memory fragment.
    friend bool operator==(const SemanticMemoryBitMapping&, const SemanticMemoryBitMapping&) = default;
};

/// Returns the evidence-backed overlap classification for two field-access rows.
struct SemanticMemoryAliasResult final {
    /// Field observation index on the left side of the query.
    std::uint32_t left_field_index{};
    /// Field observation index on the right side of the query.
    std::uint32_t right_field_index{};
    /// Conservative relation between the represented physical memory ranges.
    SemanticMemoryAliasKind kind{SemanticMemoryAliasKind::unknown};
    /// Exact shared fragment mapping when both physical coordinates are known.
    std::optional<SemanticMemoryBitMapping> overlap_bits;
    /// True when no unresolved target, address expression, or owner route can change the classification.
    bool complete{};
    /// Stable reason code explaining exact, possible, or unresolved alias reasoning.
    std::string reason;

    /// Compares the queried field pair, overlap mapping, completeness, and explanation category.
    friend bool operator==(const SemanticMemoryAliasResult&, const SemanticMemoryAliasResult&) = default;
};

/// Links one caller-side guard operand to the exact caller object base used by a callee memory-state route.
struct SemanticMemoryGuardFieldBinding final {
    /// Index of the disjunctive guard route containing the selected predicate.
    std::uint32_t guard_alternative_index{};
    /// Index of the typed predicate within that guard route.
    std::uint32_t predicate_index{};
    /// True when the memory field supplies the predicate's left operand; false selects its right operand.
    bool is_left_operand{};
    /// Caller-local field observation whose loaded value is compared by the selected predicate operand.
    std::uint32_t field_observation_index{};
    /// Caller-local object root whose exact storage equals this route's caller memory base.
    std::uint32_t object_base_root_occurrence{};
    /// Exact call_argument relation corroborating the base projection when Global DFG materialized one.
    std::optional<std::uint32_t> object_argument_relation_index;

    /// Compares the guard predicate, caller object root, field observation, and optional ABI proof as one projection.
    friend bool operator==(const SemanticMemoryGuardFieldBinding&,
                           const SemanticMemoryGuardFieldBinding&) = default;
};

/// Describes one caller-to-callee hop used to reach a STORE that contributes to later current memory.
/// The row keeps memory-address substitution, typed caller guard context, and argument relations separate so clients
/// can inspect each scope without treating textual guards as proof or equating caller and callee values.
struct SemanticMemoryInvocationRoute final {
    /// Exact caller CALL occurrence for this hop, absent only when a stale resolver site cannot be rebound.
    std::optional<std::uint32_t> call_occurrence;
    /// Caller-side path predicate attached to this invocation by Global DFG.
    std::string guard{"unknown"};
    /// Typed local caller-CFG path context for this exact call operation, when rebound.
    /// The Global DFG invocation guard may also include value history and remains separate from this local path row.
    std::optional<std::uint32_t> caller_context_id;
    /// Exact source object-base storage when a full-width identity-preserving memory argument was resolved.
    std::optional<recode::core::StorageLocation> caller_memory_base;
    /// Caller-relative byte displacement of the queried memory range, when exact address arithmetic was resolved.
    std::optional<std::int64_t> caller_memory_offset;
    /// Exact destination argument/access-base storage paired with caller_memory_base.
    std::optional<recode::core::StorageLocation> callee_memory_base;
    /// Callee-relative byte displacement translated to the same queried memory address.
    std::optional<std::int64_t> callee_memory_offset;
    /// Exact full-width call-argument rows that bind the memory base across this hop; unrelated scalar/vector
    /// parameters are excluded even when they share the same call operation.
    std::vector<std::uint32_t> argument_relation_indexes;
    /// Caller-local field operands in this call's typed guard that are proven to belong to the passed memory object.
    /// These links preserve caller and callee scopes separately rather than rewriting caller SSA identities.
    std::vector<SemanticMemoryGuardFieldBinding> caller_guard_field_bindings;
    /// True when an exact full-width base-and-offset substitution exists, or when the route selects a proven
    /// write-free direct/indirect leaf target whose memory effect does not depend on an object-base binding.
    bool binding_complete{};

    /// Compares the call identity, typed caller guard context, binding rows, and their completeness as one route hop.
    friend bool operator==(const SemanticMemoryInvocationRoute&, const SemanticMemoryInvocationRoute&) = default;
};

/// Retains one STORE source fragment that contributes bytes to a resolved memory alternative.
/// A memory result assembled from several STOREs contains one source row per STORE mapping; these rows collectively
/// describe the same path alternative and must never be interpreted as mutually exclusive values.
struct SemanticMemoryStateSourceFragment final {
    /// STORE operation that introduced this fragment in the represented memory version.
    std::uint32_t source_operation_occurrence{};
    /// SSA value consumed by the source STORE, preserved even when constant propagation supplies its bits.
    std::uint32_t value_occurrence{};
    /// Typed source-side CFG contexts compatible with this fragment; an empty list means they were unavailable.
    std::vector<std::uint32_t> context_ids;
    /// Exact source-value bit intervals mapped to portions of the later access's byte-addressed memory container.
    /// The union across every source fragment must cover the complete container for a complete fact.
    std::vector<SemanticMemoryValueBitMapping> source_bit_mappings;

    /// Compares source identity, compatible contexts, and every mapped source/destination bit interval.
    friend bool operator==(const SemanticMemoryStateSourceFragment&,
                           const SemanticMemoryStateSourceFragment&) = default;
};

/// Retains one concrete reaching memory-path alternative for a later access point.
struct SemanticMemoryStateAlternative final {
    /// Known zero-extended bits for the complete queried memory container; absent for nonconstant data.
    std::optional<std::uint64_t> constant_value;
    /// Guard returned by the bounded memory resolver for this complete memory path.
    std::string guard{"unknown"};
    /// Certainty of this path after alias, call, and control-flow effects were considered.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// STORE origins that collectively supply this path's memory bytes; each row keeps its own source and bit ranges.
    std::vector<SemanticMemoryStateSourceFragment> sources;
    /// Caller-to-callee rebase path for this memory result, outermost call first.
    std::vector<SemanticMemoryInvocationRoute> invocation_routes;
    /// False when a guard, base substitution, or no-write callee proof could not be durably rebound.
    bool invocation_routes_complete{};

    /// Compares the complete memory-path alternative, its source fragments, route, and certainty.
    friend bool operator==(const SemanticMemoryStateAlternative&, const SemanticMemoryStateAlternative&) = default;
};

/// Describes the current bytes or selected packed bits immediately before an object-field access.
struct SemanticMemoryStateFact final {
    /// Candidate object view whose relative memory is described by this state observation.
    std::uint32_t owner_group{};
    /// Signed object-relative byte displacement of the state bytes.
    std::int64_t byte_offset{};
    /// Exact byte width requested from Global DFG for the state value.
    std::uint32_t access_width_bytes{};
    /// Selected field bits within the byte-addressed access container, absent for a whole-container state query.
    std::optional<SemanticBitRange> logical_bits;
    /// Exact extracted-value to memory-container mappings for a packed/scattered field read at this access.
    std::vector<SemanticBitRangeMapping> bit_mappings;
    /// Field access operation occurrence whose pre-operation memory state is being described.
    std::uint32_t access_operation_occurrence{};
    /// Context retaining the historical branch route and any caller binding for this access.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Known reaching STORE alternatives; each keeps its source guard context separate from this access context.
    std::vector<SemanticMemoryStateAlternative> alternatives;
    /// False when a memory path, alias, call, or resolver budget can still provide another value. True means either
    /// every path agrees on one known constant or every alternative has an exact source-to-memory bit mapping for
    /// the selected byte or packed-bit range; distinct exact branch values remain separate alternatives.
    bool complete{};
    /// Strength of the current value set as a whole, separate from each reaching STORE route.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};

    /// Compares every memory coordinate, context, and reaching alternative.
    friend bool operator==(const SemanticMemoryStateFact&, const SemanticMemoryStateFact&) = default;
};

/// Fixed row for one current-memory observation; its nested path data is encoded in a generation-owned byte arena.
/// The arena is process-local spill data, while the public JSON snapshot remains the versioned portable format.
export struct SemanticMemoryStateFactRow final {
    /// Candidate object view whose relative memory is described by this observation.
    std::uint32_t owner_group{};
    /// Signed object-relative byte displacement of the observed container.
    std::int64_t byte_offset{};
    /// Exact byte width requested from Global DFG.
    std::uint32_t access_width_bytes{};
    /// Field access operation occurrence whose pre-operation memory state is described.
    std::uint32_t access_operation_occurrence{};
    /// Context retaining the historical branch route and caller binding.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First byte in the flat nested-payload arena.
    std::uint32_t payload_offset{};
    /// Number of bytes in this row's nested payload.
    std::uint32_t payload_size{};
    /// Selected packed field bit interval when the query concerns a subrange of its container.
    SemanticBitRange logical_bits{};
    /// Aggregate certainty for the complete memory-state value set.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Presence flags for optional logical range and path completeness.
    std::uint16_t flags{};
};
static_assert(std::is_trivially_copyable_v<SemanticMemoryStateFactRow>);

/// Stores complete memory-state observations without one heap allocation per nested alternative, source, or route.
/// Each row owns one bounded byte range containing exact bit mappings, reaching STORE fragments, path guards, and
/// caller-to-callee route provenance. Owning public facts are materialized at query boundaries; shared spill mapping
/// can back both fixed rows and payload bytes without retaining graph objects.
export class SemanticMemoryStateFactTable final {
private:
    /// Marks the optional logical range and value-set completeness in the fixed row.
    enum Flag : std::uint16_t {
        has_logical_bits = 1U << 0U,
        is_complete = 1U << 1U,
    };

    /// Builds one process-local payload before publishing its row and flat byte range.
    class PayloadEncoder final {
    public:
        /// Appends one trivially copyable scalar in the current process representation.
        /// @tparam Value Scalar or fixed coordinate type.
        /// @param value Value to encode.
        /// @return No value; bytes are appended in order.
        template <typename Value>
        void scalar(const Value& value) {
            static_assert(std::is_trivially_copyable_v<Value>);
            const auto* begin = reinterpret_cast<const char*>(&value);
            bytes_.insert(bytes_.end(), begin, begin + sizeof(Value));
        }

        /// Appends a length-prefixed UTF-8 string.
        /// @param value Exact string contents.
        /// @return No value; the string length and bytes are appended.
        /// @errors Throws std::length_error when the string exceeds compact 32-bit lengths.
        void string(std::string_view value) {
            scalar(checked_count(value.size()));
            bytes_.insert(bytes_.end(), value.begin(), value.end());
        }

        /// Encodes an optional trivially copyable scalar without a process pointer.
        /// @tparam Value Optional scalar type.
        /// @param value Optional value to encode.
        /// @return No value; a one-byte presence marker precedes present values.
        template <typename Value>
        void optional(const std::optional<Value>& value) {
            scalar(static_cast<std::uint8_t>(value.has_value()));
            if (value)
                scalar(*value);
        }

        /// Encodes a bounded sequence of trivially copyable values.
        /// @tparam Value Sequence element type.
        /// @param values Values to encode in source order.
        /// @return No value; the count and every value are appended.
        /// @errors Throws std::length_error when the sequence exceeds compact 32-bit lengths.
        template <typename Value>
        void sequence(std::span<const Value> values) {
            scalar(checked_count(values.size()));
            for (const auto& value : values)
                scalar(value);
        }

        /// Returns the bytes accumulated for the complete nested observation.
        /// @return Encoded payload owned by this encoder.
        [[nodiscard]] const std::vector<char>& bytes() const noexcept { return bytes_; }

    private:
        /// Converts a host size into a compact payload coordinate.
        /// @param size Size to represent.
        /// @return Exact 32-bit size.
        /// @errors Throws std::length_error when the size exceeds the compact format.
        [[nodiscard]] static std::uint32_t checked_count(std::size_t size) {
            if (size > std::numeric_limits<std::uint32_t>::max())
                throw std::length_error{"Semantic memory-state payload exceeds compact 32-bit lengths"};
            return static_cast<std::uint32_t>(size);
        }

        /// Temporary contiguous payload assembled before a fixed row becomes visible.
        std::vector<char> bytes_;
    };

    /// Reads one row's checked process-local payload without trusting offsets or lengths.
    class PayloadDecoder final {
    public:
        /// Creates a decoder over one row's exact arena range.
        /// @param bytes Bounded payload range owned by the parent fact table.
        explicit PayloadDecoder(std::span<const char> bytes) noexcept : bytes_{bytes} {}

        /// Reads one trivially copyable scalar from the bounded range.
        /// @tparam Value Scalar or fixed coordinate type.
        /// @return Decoded scalar.
        /// @errors Throws std::logic_error if the internally generated payload is truncated.
        template <typename Value>
        [[nodiscard]] Value scalar() {
            static_assert(std::is_trivially_copyable_v<Value>);
            require(sizeof(Value));
            Value value{};
            std::memcpy(&value, bytes_.data() + position_, sizeof(Value));
            position_ += sizeof(Value);
            return value;
        }

        /// Reads a length-prefixed UTF-8 string.
        /// @return Exact owned copy of the encoded string.
        /// @errors Throws std::logic_error if the string range exceeds this row's payload.
        [[nodiscard]] std::string string() {
            const auto count = scalar<std::uint32_t>();
            require(count);
            if (count == 0U)
                return {};
            std::string value{bytes_.data() + position_, static_cast<std::size_t>(count)};
            position_ += count;
            return value;
        }

        /// Reads a sequence of trivially copyable values.
        /// @tparam Value Sequence element type.
        /// @return Exact sequence in encoded order.
        /// @errors Throws std::logic_error for truncated or impossible counts.
        template <typename Value>
        [[nodiscard]] std::vector<Value> sequence() {
            const auto count = scalar<std::uint32_t>();
            if (count > remaining() / sizeof(Value))
                throw std::logic_error{"Semantic memory-state sequence exceeds its payload range"};
            std::vector<Value> values;
            values.reserve(count);
            for (std::uint32_t index = 0U; index < count; ++index)
                values.push_back(scalar<Value>());
            return values;
        }

        /// Reads a bounded sequence count whose entries are decoded structurally by the caller.
        /// @param minimum_bytes Smallest legal encoded entry size.
        /// @return Number of entries that can fit in the remaining range.
        /// @errors Throws std::logic_error for an impossible count.
        [[nodiscard]] std::uint32_t sequence_count(std::size_t minimum_bytes) {
            const auto count = scalar<std::uint32_t>();
            if (minimum_bytes == 0U || count > remaining() / minimum_bytes)
                throw std::logic_error{"Semantic memory-state record count exceeds its payload range"};
            return count;
        }

        /// Reads a presence marker for an optional scalar.
        /// @return True if a following value is encoded.
        /// @errors Throws std::logic_error for an invalid marker.
        [[nodiscard]] bool has_optional() {
            const auto present = scalar<std::uint8_t>();
            if (present > 1U)
                throw std::logic_error{"Semantic memory-state optional marker is invalid"};
            return present != 0U;
        }

        /// Reports whether the current field sequence consumed the entire payload.
        /// @return True when no encoded bytes remain.
        [[nodiscard]] bool exhausted() const noexcept { return position_ == bytes_.size(); }

    private:
        /// Ensures a requested field remains in this row's local payload.
        /// @param count Bytes needed for the next encoded value.
        /// @return No value.
        /// @errors Throws std::logic_error when the payload is truncated.
        void require(std::size_t count) const {
            if (count > remaining())
                throw std::logic_error{"Semantic memory-state payload is truncated"};
        }

        /// Returns bytes not yet consumed by this decoder.
        /// @return Remaining bounded byte count.
        [[nodiscard]] std::size_t remaining() const noexcept { return bytes_.size() - position_; }

        /// Exact byte range for a single fixed memory-state row.
        std::span<const char> bytes_;
        /// Next unread byte within the row-local range.
        std::size_t position_{};
    };

public:
    /// Owning value contract yielded by compatibility iteration.
    using value_type = SemanticMemoryStateFact;

    /// Creates an empty memory-state table ready for construction.
    SemanticMemoryStateFactTable() = default;

    /// Input iterator materializing one nested fact into cursor-local storage.
    class const_iterator final {
    public:
        /// Declares the owning value yielded by dereference.
        using value_type = SemanticMemoryStateFact;
        /// Difference type for standard range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Dereference replaces this cursor's cached nested value.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category avoids promising stable references across dereferences.
        using iterator_category = std::input_iterator_tag;
        /// Reference to the latest value materialized by this cursor.
        using reference = const value_type&;
        /// Pointer to the latest value materialized by this cursor.
        using pointer = const value_type*;

        /// Creates a default cursor required by iterator concepts.
        const_iterator() = default;

        /// Creates a cursor at one dense row position.
        /// @param table Parent table retaining fixed rows and payload bytes.
        /// @param index Dense row position, including the one-past-end position.
        const_iterator(const SemanticMemoryStateFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current nested fact once per cursor position.
        /// @return Full owning fact, stable across repeated dereferences until this cursor advances and is dereferenced again.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer-style access to the latest materialized fact.
        /// @return Pointer stable across repeated field access until this cursor advances and is dereferenced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the following dense row.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept { ++index_; cached_valid_ = false; return *this; }

        /// Advances while preserving the prior position.
        /// @return Cursor position from before advancement.
        const_iterator operator++(int) noexcept { auto previous = *this; ++*this; return previous; }

        /// Compares parent table identity and dense row position.
        /// @param left Cursor on the left side.
        /// @param right Cursor on the right side.
        /// @return True when both denote the same table row.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

        /// Computes the dense row distance between two same-table cursors.
        /// @param left Cursor whose position is the minuend.
        /// @param right Cursor whose position is the subtrahend.
        /// @return Signed difference between row positions.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) noexcept {
            return static_cast<difference_type>(left.index_) - static_cast<difference_type>(right.index_);
        }

    private:
        /// Parent table that owns all payload ranges referenced by the row.
        const SemanticMemoryStateFactTable* table_{};
        /// Dense row position within the parent table.
        std::size_t index_{};
        /// Per-cursor owner replaced once at each newly dereferenced row position.
        mutable value_type cached_row_;
        /// Keeps nested vectors stable while clients inspect multiple fields at this cursor position.
        mutable bool cached_valid_{};
    };

    /// Copies resident segments or shares their immutable spill-mapping owner.
    /// @param other Source table whose canonical rows and payload ranges are copied or shared.
    SemanticMemoryStateFactTable(const SemanticMemoryStateFactTable& other) = default;

    /// Transfers resident or backed segments without per-fact allocations.
    /// @param other Source table whose segments are transferred.
    SemanticMemoryStateFactTable(SemanticMemoryStateFactTable&& other) noexcept = default;

    /// Replaces this table with a copy or shared immutable view of another generation.
    /// @param other Source table replacing this table.
    /// @return This table after replacement.
    SemanticMemoryStateFactTable& operator=(const SemanticMemoryStateFactTable& other) = default;

    /// Replaces this table by transferring another generation's fixed and payload segments.
    /// @param other Source table replacing this table.
    /// @return This table after transfer.
    SemanticMemoryStateFactTable& operator=(SemanticMemoryStateFactTable&& other) noexcept = default;

    /// Returns the number of dense memory-state facts.
    /// @return Row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the table has any memory-state facts.
    /// @return True when no rows exist.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether fixed memory-state rows use shared backing.
    /// @return True when the row segment is mapped.
    [[nodiscard]] bool is_backed() const noexcept { return rows_.is_backed(); }

    /// Returns the total mapped row and payload bytes.
    /// @return Exact bytes backed by the shared spill mapping.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return static_cast<std::uint64_t>(rows_.backed_bytes()) + payload_bytes_.backed_bytes();
    }

    /// Returns resident capacity consumed by fixed rows and the nested payload arena.
    /// @return Capacity bytes excluding allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        const auto row_capacity = rows_.capacity();
        if (row_capacity > maximum / sizeof(SemanticMemoryStateFactRow))
            return maximum;
        const auto row_bytes = static_cast<std::uint64_t>(row_capacity) * sizeof(SemanticMemoryStateFactRow);
        return payload_bytes_.capacity() > maximum - row_bytes
                   ? maximum
                   : row_bytes + static_cast<std::uint64_t>(payload_bytes_.capacity());
    }

    /// Reads one canonical fact by dense row position.
    /// @param index Dense row index.
    /// @return Independent owning fact reconstructed from the row payload.
    /// @errors Throws std::out_of_range for a missing row, std::runtime_error when a paged source cannot serve the
    ///         row or payload, and std::logic_error for malformed internal bytes.
    [[nodiscard]] SemanticMemoryStateFact get(std::size_t index) const {
        if (index >= rows_.size())
            throw std::out_of_range{"Semantic memory-state fact index is out of range"};
        auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"Semantic memory-state row could not be read: " + row_result.error().message};
        const auto row = std::move(*row_result);
        const auto has = [&](Flag flag) { return (row.flags & static_cast<std::uint16_t>(flag)) != 0U; };
        SemanticMemoryStateFact fact;
        fact.owner_group = row.owner_group;
        fact.byte_offset = row.byte_offset;
        fact.access_width_bytes = row.access_width_bytes;
        if (has(has_logical_bits))
            fact.logical_bits = row.logical_bits;
        fact.access_operation_occurrence = row.access_operation_occurrence;
        fact.context_id = row.context_id;
        fact.complete = has(is_complete);
        fact.strength = row.strength;
        std::vector<char> paged_payload;
        std::span<const char> payload;
        if (payload_bytes_.is_paged_backed()) {
            auto payload_result = payload_bytes_.read_range(row.payload_offset, row.payload_size);
            if (!payload_result)
                throw std::runtime_error{"Semantic memory-state payload could not be read: " +
                                         payload_result.error().message};
            paged_payload = std::move(*payload_result);
            payload = paged_payload;
        } else {
            payload = payload_range(row.payload_offset, row.payload_size);
        }
        PayloadDecoder decoder{payload};
        if (decoder.scalar<std::uint8_t>() != 1U)
            throw std::logic_error{"Semantic memory-state payload version is unsupported"};
        fact.bit_mappings = read_field_mappings(decoder);
        const auto alternative_count = decoder.sequence_count(15U);
        fact.alternatives.reserve(alternative_count);
        for (std::uint32_t alternative_index = 0U; alternative_index < alternative_count;
             ++alternative_index)
            fact.alternatives.push_back(read_alternative(decoder));
        if (!decoder.exhausted())
            throw std::logic_error{"Semantic memory-state payload has trailing bytes"};
        return fact;
    }

    /// Reads one fact by dense index as an owning public value.
    /// @param index Dense row index.
    /// @return Full memory-state fact.
    [[nodiscard]] SemanticMemoryStateFact operator[](std::size_t index) const { return get(index); }

    /// Returns a cursor at the first memory-state row.
    /// @return Begin cursor.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0U}; }

    /// Returns a cursor one row past the final memory-state row.
    /// @return End cursor.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size()}; }

    /// Reserves fixed-row capacity before known construction batches.
    /// @param count Minimum row capacity.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Appends one owning fact by encoding every nested route into the shared byte arena.
    /// @param fact Source fact whose nested vectors and strings are encoded without retaining them.
    /// @return No value; the input row order is preserved.
    /// @errors Throws std::length_error if a compact payload offset exceeds its supported range.
    void push_back(const SemanticMemoryStateFact& fact) { append(fact); }

    /// Appends one movable owning fact using the same canonical encoding.
    /// @param fact Source fact whose nested data is encoded.
    /// @return No value; the input row order is preserved.
    /// @errors Throws std::length_error if a compact payload offset exceeds its supported range.
    void push_back(SemanticMemoryStateFact&& fact) { append(fact); }

    /// Appends a decoded batch and rebases its payload ranges into this generation.
    /// @param source Temporary table whose row ranges are local to its payload segment.
    /// @return No value; source is cleared after transfer.
    /// @errors Throws std::length_error when the combined compact payload exceeds 32-bit offsets.
    void append_from(SemanticMemoryStateFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && payload_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto row_base = checked_count(size());
        ensure_combined_count(row_base, source.size());
        const auto payload_base = checked_count(payload_bytes_.size());
        ensure_combined_count(payload_base, source.payload_bytes_.size());
        rows_.reserve_for_append(source.size());
        payload_bytes_.reserve_for_append(source.payload_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.payload_offset += payload_base;
            rows_.push_back(row);
        }
        payload_bytes_.append_range(source.payload_bytes_.begin(), source.payload_bytes_.end());
        source.clear();
    }

    /// Replaces one fact while preserving its dense public row identity.
    /// @param index Dense row position to replace.
    /// @param fact New canonical fact.
    /// @return No value; prior payload bytes remain unreachable until the generation is rebuilt.
    /// @errors Throws std::out_of_range or std::length_error on invalid rows or arena overflow.
    void replace(std::size_t index, const SemanticMemoryStateFact& fact) {
        if (index >= size())
            throw std::out_of_range{"Semantic memory-state fact index is out of range"};
        auto row = encode_row(fact);
        row.payload_offset = checked_count(payload_bytes_.size());
        const auto encoded = encode_payload(fact);
        row.payload_size = checked_count(encoded.size());
        ensure_combined_count(row.payload_offset, encoded.size());
        payload_bytes_.reserve_for_append(encoded.size());
        append_payload(encoded);
        rows_.replace(index, row);
    }

    /// Removes all rows and payload bytes.
    /// @return No value; mapped backing ownership is released.
    void clear() noexcept { rows_.clear(); payload_bytes_.clear(); }

    /// Releases unused resident capacity only when the table is empty.
    /// @return No value; nonempty ranges keep their stable ownership.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        payload_bytes_.release_empty_resident_capacity();
    }

    /// Exposes fixed rows to the shared atomic spill writer.
    /// @return Mutable segment that the writer binds only with the payload segment.
    [[nodiscard]] auto& row_segment() noexcept { return rows_; }

    /// Exposes nested payload bytes to the shared atomic spill writer.
    /// @return Flat byte segment containing exact encoded path alternatives and provenance.
    [[nodiscard]] auto& payload_segment() noexcept { return payload_bytes_; }

    /// Compares canonical owning facts rather than allocator state or payload encoding offsets.
    /// @param left First fact table.
    /// @param right Second fact table.
    /// @return True when both contain the same ordered public facts.
    friend bool operator==(const SemanticMemoryStateFactTable& left,
                           const SemanticMemoryStateFactTable& right) {
        if (left.size() != right.size())
            return false;
        for (std::size_t index = 0U; index < left.size(); ++index)
            if (left.get(index) != right.get(index))
                return false;
        return true;
    }

private:
    /// Encodes one fact into its compact row header and one contiguous nested payload.
    /// @param fact Owning fact to encode.
    /// @return Fixed row whose payload offsets are filled when appended.
    [[nodiscard]] static SemanticMemoryStateFactRow encode_row(const SemanticMemoryStateFact& fact) {
        SemanticMemoryStateFactRow row;
        row.owner_group = fact.owner_group;
        row.byte_offset = fact.byte_offset;
        row.access_width_bytes = fact.access_width_bytes;
        row.access_operation_occurrence = fact.access_operation_occurrence;
        row.context_id = fact.context_id;
        row.strength = fact.strength;
        if (fact.logical_bits) {
            row.flags |= has_logical_bits;
            row.logical_bits = *fact.logical_bits;
        }
        if (fact.complete)
            row.flags |= is_complete;
        return row;
    }

    /// Encodes a complete fact payload before mutating resident table segments.
    /// @param fact Fact whose mappings, reaching alternatives, and invocation routes are preserved.
    /// @return Contiguous pointer-free payload bytes.
    [[nodiscard]] static std::vector<char> encode_payload(const SemanticMemoryStateFact& fact) {
        PayloadEncoder encoder;
        encoder.scalar(std::uint8_t{1U});
        write_field_mappings(encoder, fact.bit_mappings);
        encoder.scalar(checked_count(fact.alternatives.size()));
        for (const auto& alternative : fact.alternatives)
            write_alternative(encoder, alternative);
        return encoder.bytes();
    }

    /// Appends one encoded owning fact after reserving both rows and payload bytes.
    /// @param fact Fact whose nested data is appended.
    /// @return No value; the row becomes visible after its payload range has been stored.
    void append(const SemanticMemoryStateFact& fact) {
        auto row = encode_row(fact);
        row.payload_offset = checked_count(payload_bytes_.size());
        auto encoded = encode_payload(fact);
        row.payload_size = checked_count(encoded.size());
        ensure_combined_count(row.payload_offset, encoded.size());
        rows_.reserve_for_append(1U);
        payload_bytes_.reserve_for_append(encoded.size());
        append_payload(encoded);
        rows_.push_back(row);
    }

    /// Appends a prepared payload to the flat byte segment.
    /// @param bytes Complete payload range for one fact.
    /// @return No value; byte order remains canonical.
    void append_payload(std::span<const char> bytes) {
        payload_bytes_.append_range(bytes.begin(), bytes.end());
    }

    /// Converts a host size into an exact 32-bit arena coordinate.
    /// @param size Size to represent.
    /// @return Exact compact coordinate.
    /// @errors Throws std::length_error when the size exceeds 32-bit handles.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t size) {
        if (size > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic memory-state payload exceeds compact 32-bit handles"};
        return static_cast<std::uint32_t>(size);
    }

    /// Verifies that existing and appended payload lengths fit one compact range.
    /// @param base Existing arena length.
    /// @param additional Appended byte count.
    /// @return No value when the combined range is representable.
    /// @errors Throws std::length_error on compact-offset overflow.
    static void ensure_combined_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Combined semantic memory-state payload exceeds compact handles"};
    }

    /// Returns an exact row-local payload span without forming a pointer for an empty range.
    /// @param offset First byte of the row payload.
    /// @param count Payload byte count.
    /// @return Bounded read-only byte range.
    [[nodiscard]] std::span<const char> payload_range(std::uint32_t offset, std::uint32_t count) const {
        if (static_cast<std::uint64_t>(offset) + count > payload_bytes_.size())
            throw std::logic_error{"Semantic memory-state payload handle exceeds its backing arena"};
        if (count == 0U)
            return {};
        return {payload_bytes_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Writes each packed field mapping as its four exact half-open coordinates.
    /// @param encoder Payload builder.
    /// @param mappings Value-to-memory mappings to retain in source order.
    /// @return No value.
    static void write_field_mappings(PayloadEncoder& encoder,
                                     std::span<const SemanticBitRangeMapping> mappings) {
        encoder.scalar(checked_count(mappings.size()));
        for (const auto& mapping : mappings) {
            encoder.scalar(mapping.value_bits.begin_bit);
            encoder.scalar(mapping.value_bits.end_bit);
            encoder.scalar(mapping.memory_bits.begin_bit);
            encoder.scalar(mapping.memory_bits.end_bit);
        }
    }

    /// Reads packed field mappings while preserving exact value and container coordinates.
    /// @param decoder Bounded row-payload decoder.
    /// @return Mapping rows in their original order.
    [[nodiscard]] static std::vector<SemanticBitRangeMapping> read_field_mappings(PayloadDecoder& decoder) {
        const auto count = decoder.sequence_count(sizeof(std::uint32_t) * 4U);
        std::vector<SemanticBitRangeMapping> mappings;
        mappings.reserve(count);
        for (std::uint32_t index = 0U; index < count; ++index)
            mappings.push_back({{decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()},
                                {decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()}});
        return mappings;
    }

    /// Writes a memory value mapping as source-value and destination-container bit coordinates.
    /// @param encoder Payload builder.
    /// @param mapping Exact mapping to preserve.
    /// @return No value.
    static void write_memory_mapping(PayloadEncoder& encoder, const SemanticMemoryValueBitMapping& mapping) {
        encoder.scalar(mapping.source_value_bits.begin_bit);
        encoder.scalar(mapping.source_value_bits.end_bit);
        encoder.scalar(mapping.memory_bits.begin_bit);
        encoder.scalar(mapping.memory_bits.end_bit);
    }

    /// Reads one exact STORE-source bit mapping.
    /// @param decoder Bounded row-payload decoder.
    /// @return Exact source-to-memory mapping.
    [[nodiscard]] static SemanticMemoryValueBitMapping read_memory_mapping(PayloadDecoder& decoder) {
        return {{decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()},
                {decoder.scalar<std::uint32_t>(), decoder.scalar<std::uint32_t>()}};
    }

    /// Writes one reaching STORE fragment and its source-side CFG contexts.
    /// @param encoder Payload builder.
    /// @param source STORE fragment retaining the value and exact bit mappings.
    /// @return No value.
    static void write_source(PayloadEncoder& encoder, const SemanticMemoryStateSourceFragment& source) {
        encoder.scalar(source.source_operation_occurrence);
        encoder.scalar(source.value_occurrence);
        encoder.sequence<std::uint32_t>(source.context_ids);
        encoder.scalar(checked_count(source.source_bit_mappings.size()));
        for (const auto& mapping : source.source_bit_mappings)
            write_memory_mapping(encoder, mapping);
    }

    /// Reads one reaching STORE fragment without merging its context with the LOAD path.
    /// @param decoder Bounded row-payload decoder.
    /// @return Reconstructed source fragment.
    [[nodiscard]] static SemanticMemoryStateSourceFragment read_source(PayloadDecoder& decoder) {
        SemanticMemoryStateSourceFragment source;
        source.source_operation_occurrence = decoder.scalar<std::uint32_t>();
        source.value_occurrence = decoder.scalar<std::uint32_t>();
        source.context_ids = decoder.sequence<std::uint32_t>();
        const auto mapping_count = decoder.sequence_count(sizeof(std::uint32_t) * 4U);
        source.source_bit_mappings.reserve(mapping_count);
        for (std::uint32_t index = 0U; index < mapping_count; ++index)
            source.source_bit_mappings.push_back(read_memory_mapping(decoder));
        return source;
    }

    /// Writes a storage location using its stable address-space name, offset, and byte width.
    /// @param encoder Payload builder.
    /// @param location Storage location to preserve.
    /// @return No value.
    static void write_storage(PayloadEncoder& encoder, const recode::core::StorageLocation& location) {
        encoder.string(location.space.name());
        encoder.scalar(location.offset);
        encoder.scalar(location.size);
    }

    /// Reads an optional address-space storage location.
    /// @param decoder Bounded row-payload decoder.
    /// @return Exact storage location when present.
    [[nodiscard]] static std::optional<recode::core::StorageLocation> read_storage(PayloadDecoder& decoder) {
        if (!decoder.has_optional())
            return std::nullopt;
        auto space = decoder.string();
        const auto offset = decoder.scalar<std::uint64_t>();
        const auto size = decoder.scalar<std::uint32_t>();
        return recode::core::StorageLocation{std::move(space), offset, size};
    }

    /// Writes one caller-side memory invocation hop and its exact field-guard bindings.
    /// @param encoder Payload builder.
    /// @param route Caller-to-callee address and predicate provenance.
    /// @return No value.
    static void write_route(PayloadEncoder& encoder, const SemanticMemoryInvocationRoute& route) {
        encoder.optional(route.call_occurrence);
        encoder.string(route.guard);
        encoder.optional(route.caller_context_id);
        encoder.scalar(static_cast<std::uint8_t>(route.caller_memory_base.has_value()));
        if (route.caller_memory_base)
            write_storage(encoder, *route.caller_memory_base);
        encoder.optional(route.caller_memory_offset);
        encoder.scalar(static_cast<std::uint8_t>(route.callee_memory_base.has_value()));
        if (route.callee_memory_base)
            write_storage(encoder, *route.callee_memory_base);
        encoder.optional(route.callee_memory_offset);
        encoder.sequence<std::uint32_t>(route.argument_relation_indexes);
        encoder.scalar(checked_count(route.caller_guard_field_bindings.size()));
        for (const auto& binding : route.caller_guard_field_bindings) {
            encoder.scalar(binding.guard_alternative_index);
            encoder.scalar(binding.predicate_index);
            encoder.scalar(static_cast<std::uint8_t>(binding.is_left_operand));
            encoder.scalar(binding.field_observation_index);
            encoder.scalar(binding.object_base_root_occurrence);
            encoder.optional(binding.object_argument_relation_index);
        }
        encoder.scalar(static_cast<std::uint8_t>(route.binding_complete));
    }

    /// Reads one caller-to-callee route, keeping caller guard and address bindings independent.
    /// @param decoder Bounded row-payload decoder.
    /// @return Reconstructed route hop.
    [[nodiscard]] static SemanticMemoryInvocationRoute read_route(PayloadDecoder& decoder) {
        SemanticMemoryInvocationRoute route;
        if (decoder.has_optional())
            route.call_occurrence = decoder.scalar<std::uint32_t>();
        route.guard = decoder.string();
        if (decoder.has_optional())
            route.caller_context_id = decoder.scalar<std::uint32_t>();
        route.caller_memory_base = read_storage(decoder);
        if (decoder.has_optional())
            route.caller_memory_offset = decoder.scalar<std::int64_t>();
        route.callee_memory_base = read_storage(decoder);
        if (decoder.has_optional())
            route.callee_memory_offset = decoder.scalar<std::int64_t>();
        route.argument_relation_indexes = decoder.sequence<std::uint32_t>();
        const auto binding_count = decoder.sequence_count(sizeof(std::uint32_t) * 5U + 2U);
        route.caller_guard_field_bindings.reserve(binding_count);
        for (std::uint32_t index = 0U; index < binding_count; ++index) {
            SemanticMemoryGuardFieldBinding binding;
            binding.guard_alternative_index = decoder.scalar<std::uint32_t>();
            binding.predicate_index = decoder.scalar<std::uint32_t>();
            const auto is_left = decoder.scalar<std::uint8_t>();
            if (is_left > 1U)
                throw std::logic_error{"Semantic memory-state guard binding marker is invalid"};
            binding.is_left_operand = is_left != 0U;
            binding.field_observation_index = decoder.scalar<std::uint32_t>();
            binding.object_base_root_occurrence = decoder.scalar<std::uint32_t>();
            if (decoder.has_optional())
                binding.object_argument_relation_index = decoder.scalar<std::uint32_t>();
            route.caller_guard_field_bindings.push_back(binding);
        }
        const auto complete = decoder.scalar<std::uint8_t>();
        if (complete > 1U)
            throw std::logic_error{"Semantic memory-state route completeness marker is invalid"};
        route.binding_complete = complete != 0U;
        return route;
    }

    /// Writes one complete reaching-path alternative without collapsing disjunctive routes.
    /// @param encoder Payload builder.
    /// @param alternative One independent memory path.
    /// @return No value.
    static void write_alternative(PayloadEncoder& encoder, const SemanticMemoryStateAlternative& alternative) {
        encoder.optional(alternative.constant_value);
        encoder.string(alternative.guard);
        encoder.scalar(std::to_underlying(alternative.strength));
        encoder.scalar(checked_count(alternative.sources.size()));
        for (const auto& source : alternative.sources)
            write_source(encoder, source);
        encoder.scalar(checked_count(alternative.invocation_routes.size()));
        for (const auto& route : alternative.invocation_routes)
            write_route(encoder, route);
        encoder.scalar(static_cast<std::uint8_t>(alternative.invocation_routes_complete));
    }

    /// Reads one complete reaching-path alternative, including all source fragments and call hops.
    /// @param decoder Bounded row-payload decoder.
    /// @return Reconstructed path alternative.
    [[nodiscard]] static SemanticMemoryStateAlternative read_alternative(PayloadDecoder& decoder) {
        SemanticMemoryStateAlternative alternative;
        if (decoder.has_optional())
            alternative.constant_value = decoder.scalar<std::uint64_t>();
        alternative.guard = decoder.string();
        const auto strength = decoder.scalar<std::underlying_type_t<SemanticEvidenceStrength>>();
        if (strength > std::to_underlying(SemanticEvidenceStrength::unknown))
            throw std::logic_error{"Semantic memory-state strength code is invalid"};
        alternative.strength = static_cast<SemanticEvidenceStrength>(strength);
        const auto source_count = decoder.sequence_count(sizeof(std::uint32_t) * 2U + sizeof(std::uint32_t));
        alternative.sources.reserve(source_count);
        for (std::uint32_t index = 0U; index < source_count; ++index)
            alternative.sources.push_back(read_source(decoder));
        const auto route_count = decoder.sequence_count(sizeof(std::uint8_t));
        alternative.invocation_routes.reserve(route_count);
        for (std::uint32_t index = 0U; index < route_count; ++index)
            alternative.invocation_routes.push_back(read_route(decoder));
        const auto complete = decoder.scalar<std::uint8_t>();
        if (complete > 1U)
            throw std::logic_error{"Semantic memory-state route-set completeness marker is invalid"};
        alternative.invocation_routes_complete = complete != 0U;
        return alternative;
    }

    /// Fixed-layout memory-state identity and payload-range handles.
    SemanticRowTable<SemanticMemoryStateFactRow> rows_;
    /// Flat process-local payload bytes for bit maps, alternatives, STOREs, guards, and call routes.
    SemanticRowTable<char> payload_bytes_;
};

/// Stores one branch-edge predicate atom after its operands have been mapped to durable model occurrences.
struct SemanticGuardPredicate final {
    /// Left operand occurrence, or the directly tested value for zero/nonzero predicates.
    std::uint32_t left_occurrence{};
    /// Right comparison operand, including a constant occurrence when the raw P-code supplied one.
    std::optional<std::uint32_t> right_occurrence;
    /// Boolean SSA occurrence consumed by the branch instruction.
    std::uint32_t branch_condition_occurrence{};
    /// Comparison operation occurrence, absent only for a direct truth test.
    std::optional<std::uint32_t> comparison_operation_occurrence;
    /// Function-local controller block that groups mutually exclusive outgoing edge atoms.
    GlobalDfgId alternative_group{};
    /// Exact function-local CFG edge that supplies this predicate atom.
    GlobalDfgId controlling_edge{};
    /// Effective comparison selected by this edge, including fallthrough and BOOL_NEGATE polarity.
    GlobalDfgPredicateOperator predicate{GlobalDfgPredicateOperator::nonzero};
    /// Evidence certainty for the exact machine edge and its bounded control-dependence mapping.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Width of left_occurrence's compared value in bits, independent of its inferred source type.
    std::uint32_t left_width_bits{};
    /// Width of right_occurrence's compared value in bits, zero for a direct truth test.
    std::uint32_t right_width_bits{};
    /// Constant AND mask applied to the original left operand before comparison, when proven from Low P-code.
    std::optional<std::uint64_t> left_operand_mask;
    /// Constant AND mask applied to the original right operand before comparison, when proven from Low P-code.
    std::optional<std::uint64_t> right_operand_mask;
};

/// Preserves one route-specific conjunction of typed branch predicates from the local CFG.
struct SemanticGuardAlternative final {
    /// Typed predicates that must hold together on this one route to a guarded operation.
    std::vector<SemanticGuardPredicate> predicates;
    /// False when CFG widening, unresolved edges, or a route budget may have omitted a path.
    bool complete{true};
};

/// Stores one typed branch or caller fact without merging mutually exclusive execution alternatives.
struct SemanticContextFact final {
    /// Dense context identity shared by observations with this exact fact set.
    std::uint32_t id{};
    /// Subject occurrence whose value or object field is compared.
    std::optional<std::uint32_t> subject_occurrence;
    /// Machine guard as currently provided by the local Global DFG contract.
    std::string predicate;
    /// Evidence strength; unsupported or unrelated predicates remain unknown.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Contexts from different callers are alternatives, not a conjunction.
    std::vector<std::uint32_t> alternative_contexts;
    /// Function index that scopes local SSA identities and CFG-edge identities in this context.
    std::uint32_t function_index{std::numeric_limits<std::uint32_t>::max()};
    /// Typed branch atoms retained per exact edge; equal alternative_group values are OR alternatives.
    std::vector<SemanticGuardPredicate> typed_predicates;
    /// Full local path formula: predicates within each row are conjunctive; rows are disjunctive alternatives.
    /// This is authoritative when present. `typed_predicates` remains a flattened index for legacy clients.
    std::vector<SemanticGuardAlternative> guard_alternatives;
    /// Context facts that must all hold together, while retaining each child's function-local SSA/CFG namespace.
    /// This is distinct from `alternative_contexts`, whose entries describe disjunctive caller alternatives.
    std::vector<std::uint32_t> conjunctive_contexts;
};

/// Fixed descriptor for an interned context and its ranges in flat predicate and caller-context arenas.
export struct SemanticContextFactRow final {
    /// Dense context identity shared by every observation with this exact fact set.
    std::uint32_t id{};
    /// Subject occurrence, or UINT32_MAX when no value or object field is refined.
    std::uint32_t subject_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// UTF-8 presentation predicate byte range.
    std::uint32_t predicate_text_offset{};
    std::uint32_t predicate_text_size{};
    /// Disjunctive caller-context ID range.
    std::uint32_t alternative_context_offset{};
    std::uint32_t alternative_context_count{};
    /// Function-local namespace for SSA and CFG identities in the guard atoms.
    std::uint32_t function_index{std::numeric_limits<std::uint32_t>::max()};
    /// Flattened typed-predicate compatibility range.
    std::uint32_t typed_predicate_offset{};
    std::uint32_t typed_predicate_count{};
    /// Disjunctive guard-route descriptor range.
    std::uint32_t guard_alternative_offset{};
    std::uint32_t guard_alternative_count{};
    /// Conjunctive context-ID range; children are earlier rows and therefore form an acyclic context DAG.
    std::uint32_t conjunctive_context_offset{};
    std::uint32_t conjunctive_context_count{};
    /// Certainty of the entire contextual interpretation.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
};
static_assert(std::is_trivially_copyable_v<SemanticContextFactRow>);

/// Fixed descriptor for one disjunctive route and its conjunctive predicate atoms.
export struct SemanticGuardAlternativeRow final {
    /// First route-specific predicate row.
    std::uint32_t predicate_offset{};
    /// Number of predicate atoms required together on this route.
    std::uint32_t predicate_count{};
    /// Zero when the route may omit paths; one when the route is complete.
    std::uint8_t complete{1U};
};
static_assert(std::is_trivially_copyable_v<SemanticGuardAlternativeRow>);

/// Owns only the selected flat payload ranges when a context view reads from evictable fact pages.
/// @invariants Contents remain immutable after publication so every span in a context or route view stays valid.
export struct SemanticContextFactViewPayload final {
    /// UTF-8 predicate rendering for one context row.
    std::string predicate;
    /// Caller-context alternatives selected for one context row.
    std::vector<std::uint32_t> alternative_contexts;
    /// Conjunctive context references selected for one context row.
    std::vector<std::uint32_t> conjunctive_contexts;
    /// Typed compatibility predicates selected for one context row.
    std::vector<SemanticGuardPredicate> typed_predicates;
    /// DNF route descriptors rebased into the selected route-predicate payload.
    std::vector<SemanticGuardAlternativeRow> guard_routes;
    /// Route-conjunctive predicates selected for the row's DNF routes.
    std::vector<SemanticGuardPredicate> guard_predicates;
};

/// Route view within one DNF context; atoms are conjunctive and routes are disjunctive.
export struct SemanticGuardAlternativeView final {
    /// Typed predicate atoms that must all hold on this route.
    std::span<const SemanticGuardPredicate> predicates;
    /// Whether the route covers every modeled path represented by its context.
    bool complete{};
    /// Retains selected page-backed predicate rows after the parent context view is released.
    std::shared_ptr<const SemanticContextFactViewPayload> payload_owner;
};

/// Context read view for allocation-free contiguous scans or owned copy-out of evictable page ranges.
export class SemanticContextFactView final {
public:
    /// Dense stable context identity.
    std::uint32_t id{};
    /// Subject occurrence, or empty when the context is not scoped to one value.
    std::optional<std::uint32_t> subject_occurrence;
    /// Human-readable predicate retained for compatibility and reports.
    std::string_view predicate;
    /// Certainty of the entire contextual interpretation.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Disjunctive caller-context identities, separate from local guard routes.
    std::span<const std::uint32_t> alternative_contexts;
    /// Contexts that must all hold together; each child retains its own function-local typed guard namespace.
    std::span<const std::uint32_t> conjunctive_contexts;
    /// Function-local namespace for every SSA and CFG identity in the guard atoms.
    std::uint32_t function_index{std::numeric_limits<std::uint32_t>::max()};
    /// Flattened compatibility projection of all typed predicate atoms.
    std::span<const SemanticGuardPredicate> typed_predicates;
    /// Disjunctive route descriptors for the local guard formula.
    std::span<const SemanticGuardAlternativeRow> guard_routes;
    /// Selected flat range addressed by the context's rebased route descriptors.
    std::span<const SemanticGuardPredicate> guard_predicate_arena;
    /// Retains selected payload ranges when their source fact pages may be evicted.
    std::shared_ptr<const SemanticContextFactViewPayload> payload_owner;

    /// Returns one route and its conjunction without materializing nested vectors.
    /// @param index Dense route index within this context.
    /// @return A non-owning predicate span and the route completeness bit.
    /// @errors Throws std::out_of_range for a missing route or std::logic_error for invalid arena coordinates.
    [[nodiscard]] SemanticGuardAlternativeView guard_alternative(std::size_t index) const {
        if (index >= guard_routes.size())
            throw std::out_of_range{"Semantic guard alternative index is out of range"};
        const auto& route = guard_routes[index];
        if (route.predicate_offset > guard_predicate_arena.size() ||
            route.predicate_count > guard_predicate_arena.size() - route.predicate_offset || route.complete > 1U)
            throw std::logic_error{"Semantic guard alternative points outside its flat arena"};
        return SemanticGuardAlternativeView{
            guard_predicate_arena.subspan(route.predicate_offset, route.predicate_count), route.complete != 0U,
            payload_owner};
    }
};

/// Stores interned contexts in fixed rows with flat caller, conjunction, predicate, route, and string arenas.
/// The public owning context remains a compatibility value; immutable model storage avoids one heap allocation per
/// nested caller list or guard route and can share the service's bounded spill mapping.
export class SemanticContextFactTable final {
public:
    /// Public owning value yielded by indexed reads and compatibility iteration.
    using value_type = SemanticContextFact;

    /// Creates an empty context table ready for deterministic interning.
    SemanticContextFactTable() = default;

    /// Input iterator retaining one materialized owner until the cursor advances.
    class const_iterator final {
    public:
        /// Owning value returned by iterator dereference.
        using value_type = SemanticContextFact;
        /// Difference type used by standard range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Cursor materializes one nested value for the current position.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category avoids promising stable nested references across increments.
        using iterator_category = std::input_iterator_tag;
        /// Reference to this cursor's current owner.
        using reference = const value_type&;
        /// Pointer to this cursor's current owner.
        using pointer = const value_type*;

        /// Creates an empty iterator required by standard range concepts.
        const_iterator() = default;

        /// Creates a cursor at one dense context row.
        /// @param table Parent table owning the fixed rows and flat arenas.
        /// @param index Dense row index, including the one-past-end position.
        const_iterator(const SemanticContextFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current context once for this cursor position.
        /// @return Owner whose nested ranges remain stable until this cursor advances and is dereferenced again.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer-style access to the current materialized context.
        /// @return Pointer valid until this cursor advances and is dereferenced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense context row.
        /// @return This iterator after advancement.
        const_iterator& operator++() noexcept { ++index_; cached_valid_ = false; return *this; }

        /// Advances while returning the previous position.
        /// @return Cursor position before advancement.
        const_iterator operator++(int) noexcept { auto previous = *this; ++*this; return previous; }

        /// Compares parent-table identity and row position.
        /// @param left First iterator.
        /// @param right Second iterator.
        /// @return True when both iterators denote the same row.
        friend bool operator==(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Parent table retaining every arena addressed by the current row.
        const SemanticContextFactTable* table_{};
        /// Dense row position in the parent table.
        std::size_t index_{};
        /// Cursor-owned nested value protecting references across repeated dereferences.
        mutable value_type cached_row_;
        /// Indicates that cached_row_ represents index_.
        mutable bool cached_valid_{};
    };

    /// Returns the dense context row count.
    /// @return Number of interned context facts.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether this table has no context facts.
    /// @return True when no context rows are present.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether the row segment is backed by the shared immutable spill mapping.
    /// @return True when fixed rows are externally backed.
    [[nodiscard]] bool is_backed() const noexcept { return rows_.is_backed(); }

    /// Returns mapped bytes across all nonempty context and guard segments.
    /// @return Exact externally backed row and arena bytes.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return static_cast<std::uint64_t>(rows_.backed_bytes()) + predicate_text_.backed_bytes() +
               alternative_contexts_.backed_bytes() + conjunctive_contexts_.backed_bytes() +
               typed_predicates_.backed_bytes() +
               guard_alternatives_.backed_bytes() + guard_predicates_.backed_bytes();
    }

    /// Returns resident vector capacity across the fixed row and flat arena segments.
    /// @return Capacity bytes, excluding allocator metadata and vector object size.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        std::uint64_t total{};
        add_capacity(total, rows_);
        add_capacity(total, predicate_text_);
        add_capacity(total, alternative_contexts_);
        add_capacity(total, conjunctive_contexts_);
        add_capacity(total, typed_predicates_);
        add_capacity(total, guard_alternatives_);
        add_capacity(total, guard_predicates_);
        return total;
    }

    /// Reads one context as an owning compatibility value.
    /// @param index Dense context row index.
    /// @return Full context with ordered alternatives and guard predicates reconstructed.
    /// @errors Throws std::out_of_range for a missing row or std::logic_error for an invalid arena range.
    [[nodiscard]] SemanticContextFact get(std::size_t index) const {
        const auto fact_view = view(index);
        SemanticContextFact context;
        context.id = fact_view.id;
        context.subject_occurrence = fact_view.subject_occurrence;
        context.predicate.assign(fact_view.predicate);
        context.strength = fact_view.strength;
        context.alternative_contexts.assign(fact_view.alternative_contexts.begin(),
                                            fact_view.alternative_contexts.end());
        context.conjunctive_contexts.assign(fact_view.conjunctive_contexts.begin(),
                                             fact_view.conjunctive_contexts.end());
        context.function_index = fact_view.function_index;
        context.typed_predicates.assign(fact_view.typed_predicates.begin(), fact_view.typed_predicates.end());
        context.guard_alternatives.reserve(fact_view.guard_routes.size());
        for (std::size_t route_index = 0U; route_index < fact_view.guard_routes.size(); ++route_index) {
            const auto route_view = fact_view.guard_alternative(route_index);
            SemanticGuardAlternative route;
            route.complete = route_view.complete;
            route.predicates.assign(route_view.predicates.begin(), route_view.predicates.end());
            context.guard_alternatives.push_back(std::move(route));
        }
        return context;
    }

    /// Reads one context as spans over contiguous arenas or a selected owned copy when fact pages can be evicted.
    /// @param index Dense context row index.
    /// @return View valid while its generation remains alive; copied page-backed ranges remain owned by the view.
    /// @errors Throws std::out_of_range for a missing row, std::runtime_error when a page provider cannot read its
    ///         descriptor or selected payload, or std::logic_error for an invalid arena range.
    [[nodiscard]] SemanticContextFactView view(std::size_t index) const {
        if (index >= rows_.size())
            throw std::out_of_range{"Semantic context index is out of range"};
        auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"Semantic context row could not be read: " + row_result.error().message};
        const auto row = std::move(*row_result);
        SemanticContextFactView context;
        context.id = row.id;
        if (row.subject_occurrence != no_context)
            context.subject_occurrence = row.subject_occurrence;
        context.strength = row.strength;
        context.function_index = row.function_index;
        const bool payload_is_paged = predicate_text_.is_paged_backed() || alternative_contexts_.is_paged_backed() ||
            conjunctive_contexts_.is_paged_backed() || typed_predicates_.is_paged_backed() ||
            guard_alternatives_.is_paged_backed() ||
            guard_predicates_.is_paged_backed();
        if (!payload_is_paged) {
            const auto predicate = range(predicate_text_, row.predicate_text_offset, row.predicate_text_size);
            context.predicate = predicate.empty() ? std::string_view{}
                                                  : std::string_view{predicate.data(), predicate.size()};
            context.alternative_contexts = range(alternative_contexts_, row.alternative_context_offset,
                                                 row.alternative_context_count);
            context.conjunctive_contexts = range(conjunctive_contexts_, row.conjunctive_context_offset,
                                                  row.conjunctive_context_count);
            context.typed_predicates = range(typed_predicates_, row.typed_predicate_offset,
                                             row.typed_predicate_count);
            context.guard_routes = range(guard_alternatives_, row.guard_alternative_offset,
                                         row.guard_alternative_count);
            context.guard_predicate_arena = std::span<const SemanticGuardPredicate>{
                guard_predicates_.data(), guard_predicates_.size()};
            return context;
        }

        // A page cache can evict any source frame immediately after read_range returns, so publish only owner-backed
        // copies of this row's payload. The large shared route arena is reduced to the exact bounding interval.
        auto payload = std::make_shared<SemanticContextFactViewPayload>();
        const auto read_range = []<typename Value>(const SemanticRowTable<Value>& segment, std::uint32_t offset,
                                                   std::uint32_t count, std::string_view label) {
            auto selected = segment.read_range(offset, count);
            if (!selected)
                throw std::runtime_error{"Cannot read semantic context " + std::string{label} + ": " +
                                         selected.error().message};
            return std::move(*selected);
        };
        const auto predicate = read_range(predicate_text_, row.predicate_text_offset, row.predicate_text_size,
                                          "predicate text");
        if (!predicate.empty())
            payload->predicate.assign(predicate.data(), predicate.size());
        payload->alternative_contexts = read_range(alternative_contexts_, row.alternative_context_offset,
                                                    row.alternative_context_count, "caller alternatives");
        payload->conjunctive_contexts = read_range(conjunctive_contexts_, row.conjunctive_context_offset,
                                                    row.conjunctive_context_count, "conjunctive contexts");
        payload->typed_predicates = read_range(typed_predicates_, row.typed_predicate_offset,
                                                row.typed_predicate_count, "typed predicates");
        payload->guard_routes = read_range(guard_alternatives_, row.guard_alternative_offset,
                                            row.guard_alternative_count, "guard routes");

        std::size_t predicate_begin{};
        std::size_t predicate_end{};
        bool has_predicate_range{};
        for (const auto& route : payload->guard_routes) {
            const auto begin = static_cast<std::size_t>(route.predicate_offset);
            const auto count = static_cast<std::size_t>(route.predicate_count);
            if (begin > guard_predicates_.size() || count > guard_predicates_.size() - begin || route.complete > 1U)
                throw std::logic_error{"Semantic context route points outside its guard predicate arena"};
            if (count != 0U && !has_predicate_range) {
                predicate_begin = begin;
                predicate_end = begin + count;
                has_predicate_range = true;
            } else if (count != 0U) {
                predicate_begin = std::min(predicate_begin, begin);
                predicate_end = std::max(predicate_end, begin + count);
            }
        }
        if (predicate_begin > std::numeric_limits<std::uint32_t>::max())
            throw std::logic_error{"Semantic context predicate base exceeds compact coordinates"};
        if (has_predicate_range)
            payload->guard_predicates = read_range(guard_predicates_, static_cast<std::uint32_t>(predicate_begin),
                                                    checked_count(predicate_end - predicate_begin),
                                                    "route predicates");
        for (auto& route : payload->guard_routes) {
            route.predicate_offset = route.predicate_count == 0U
                ? 0U : route.predicate_offset - static_cast<std::uint32_t>(predicate_begin);
        }

        context.payload_owner = payload;
        context.predicate = payload->predicate;
        context.alternative_contexts = payload->alternative_contexts;
        context.conjunctive_contexts = payload->conjunctive_contexts;
        context.typed_predicates = payload->typed_predicates;
        context.guard_routes = payload->guard_routes;
        context.guard_predicate_arena = payload->guard_predicates;
        return context;
    }

    /// Returns a full owning context by dense row index.
    /// @param index Dense context row index.
    /// @return Independent owning context value.
    [[nodiscard]] SemanticContextFact operator[](std::size_t index) const { return get(index); }

    /// Returns a cursor at the first context row.
    /// @return Begin iterator.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }

    /// Returns a cursor one row beyond the final context.
    /// @return End iterator.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Reserves fixed descriptor capacity before deterministic context construction.
    /// @param count Minimum row capacity.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Appends one copied owner while flattening all nested arrays into table-owned arenas.
    /// @param context Owning context value to append in its original order.
    /// @return No value.
    /// @errors Throws std::length_error when a row or arena exceeds compact 32-bit coordinates.
    void push_back(const SemanticContextFact& context) { append(context); }

    /// Appends one moved owner while flattening all nested arrays into table-owned arenas.
    /// @param context Owning context value whose ranges are copied to flat storage.
    /// @return No value.
    /// @errors Throws std::length_error when a row or arena exceeds compact 32-bit coordinates.
    void push_back(SemanticContextFact&& context) { append(context); }

    /// Appends a decoded context batch and rebases every range into this generation.
    /// @param source Temporary table whose rows and arenas are transferred when resident or copied when mapped.
    /// @return No value; destination order remains before source order, and source is cleared after transfer.
    /// @errors Throws std::length_error when combined row or arena coordinates overflow.
    void append_from(SemanticContextFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && all_arenas_empty()) {
            *this = std::move(source);
            return;
        }
        detach_all();
        ensure_range(checked_count(rows_.size()), source.rows_.size());
        const auto text_base = checked_count(predicate_text_.size());
        const auto caller_base = checked_count(alternative_contexts_.size());
        const auto conjunction_base = checked_count(conjunctive_contexts_.size());
        const auto typed_base = checked_count(typed_predicates_.size());
        const auto route_base = checked_count(guard_alternatives_.size());
        const auto route_predicate_base = checked_count(guard_predicates_.size());
        ensure_range(text_base, source.predicate_text_.size());
        ensure_range(caller_base, source.alternative_contexts_.size());
        ensure_range(conjunction_base, source.conjunctive_contexts_.size());
        ensure_range(typed_base, source.typed_predicates_.size());
        ensure_range(route_base, source.guard_alternatives_.size());
        ensure_range(route_predicate_base, source.guard_predicates_.size());
        rows_.reserve_for_append(source.rows_.size());
        predicate_text_.reserve_for_append(source.predicate_text_.size());
        alternative_contexts_.reserve_for_append(source.alternative_contexts_.size());
        conjunctive_contexts_.reserve_for_append(source.conjunctive_contexts_.size());
        typed_predicates_.reserve_for_append(source.typed_predicates_.size());
        guard_alternatives_.reserve_for_append(source.guard_alternatives_.size());
        guard_predicates_.reserve_for_append(source.guard_predicates_.size());
        for (auto row : source.rows_) {
            row.predicate_text_offset += text_base;
            row.alternative_context_offset += caller_base;
            row.conjunctive_context_offset += conjunction_base;
            row.typed_predicate_offset += typed_base;
            row.guard_alternative_offset += route_base;
            rows_.push_back(row);
        }
        for (auto route : source.guard_alternatives_) {
            route.predicate_offset += route_predicate_base;
            guard_alternatives_.push_back(route);
        }
        predicate_text_.append_range(source.predicate_text_.begin(), source.predicate_text_.end());
        alternative_contexts_.append_range(source.alternative_contexts_.begin(),
                                           source.alternative_contexts_.end());
        conjunctive_contexts_.append_range(source.conjunctive_contexts_.begin(),
                                           source.conjunctive_contexts_.end());
        typed_predicates_.append_range(source.typed_predicates_.begin(), source.typed_predicates_.end());
        guard_alternatives_.append_range(source.guard_alternatives_.begin(), source.guard_alternatives_.end());
        guard_predicates_.append_range(source.guard_predicates_.begin(), source.guard_predicates_.end());
        source.clear();
    }

    /// Replaces a context by appending its new flat ranges and publishing its descriptor last.
    /// @param index Existing dense context row position.
    /// @param context Replacement owning value.
    /// @return No value; row identity and ordering remain unchanged.
    /// @errors Throws std::out_of_range or std::length_error for an invalid row or compact-range overflow.
    void replace(std::size_t index, const SemanticContextFact& context) {
        if (index >= size())
            throw std::out_of_range{"Semantic context index is out of range"};
        detach_all();
        const auto row = encode_and_append(context);
        rows_.replace(index, row);
    }

    /// Replaces only one rendered predicate, preserving all typed guard ranges.
    /// @param index Existing dense context row position.
    /// @param predicate New UTF-8 display text.
    /// @return No value; typed atoms and caller alternatives remain unchanged.
    /// @errors Throws std::out_of_range or std::length_error for an invalid row or text range.
    void replace_predicate(std::size_t index, std::string_view predicate) {
        if (index >= size())
            throw std::out_of_range{"Semantic context index is out of range"};
        detach_all();
        auto row = rows_[index];
        row.predicate_text_offset = checked_count(predicate_text_.size());
        row.predicate_text_size = checked_count(predicate.size());
        ensure_range(row.predicate_text_offset, predicate.size());
        predicate_text_.append_range(predicate.begin(), predicate.end());
        rows_.replace(index, row);
    }

    /// Replaces caller alternatives without materializing any other context fields.
    /// @param index Existing dense context row position.
    /// @param alternatives Disjunctive caller/context identities in source order.
    /// @return No value; caller alternatives remain separate from path guard formulas.
    /// @errors Throws std::out_of_range or std::length_error for an invalid row or compact-range overflow.
    void replace_alternative_contexts(std::size_t index, std::span<const std::uint32_t> alternatives) {
        if (index >= size())
            throw std::out_of_range{"Semantic context index is out of range"};
        detach_all();
        auto row = rows_[index];
        row.alternative_context_offset = checked_count(alternative_contexts_.size());
        row.alternative_context_count = checked_count(alternatives.size());
        ensure_range(row.alternative_context_offset, alternatives.size());
        alternative_contexts_.append_range(alternatives.begin(), alternatives.end());
        rows_.replace(index, row);
    }

    /// Removes all fixed rows and flat ranges.
    /// @return No value; shared spill owners are released by the cleared segments.
    void clear() noexcept {
        rows_.clear();
        predicate_text_.clear();
        alternative_contexts_.clear();
        conjunctive_contexts_.clear();
        typed_predicates_.clear();
        guard_alternatives_.clear();
        guard_predicates_.clear();
    }

    /// Releases unused resident capacity from empty table segments.
    /// @return No value; nonempty ranges retain stable addresses.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        predicate_text_.release_empty_resident_capacity();
        alternative_contexts_.release_empty_resident_capacity();
        conjunctive_contexts_.release_empty_resident_capacity();
        typed_predicates_.release_empty_resident_capacity();
        guard_alternatives_.release_empty_resident_capacity();
        guard_predicates_.release_empty_resident_capacity();
    }

    /// Exposes fixed context rows to the bounded spill writer.
    /// @return Row segment bound together with nonempty arena segments.
    [[nodiscard]] auto& row_segment() noexcept { return rows_; }

    /// Exposes UTF-8 guard renderings to the bounded spill writer.
    /// @return Flat predicate-text segment.
    [[nodiscard]] auto& predicate_text_segment() noexcept { return predicate_text_; }

    /// Exposes caller-context IDs to the bounded spill writer.
    /// @return Flat disjunctive context-ID segment.
    [[nodiscard]] auto& alternative_context_segment() noexcept { return alternative_contexts_; }

    /// Exposes conjunctive child context IDs to the bounded spill writer.
    /// @return Flat conjunction context-ID segment.
    [[nodiscard]] auto& conjunctive_context_segment() noexcept { return conjunctive_contexts_; }

    /// Exposes flattened typed guard atoms to the bounded spill writer.
    /// @return Fixed typed-predicate segment.
    [[nodiscard]] auto& typed_predicate_segment() noexcept { return typed_predicates_; }

    /// Exposes route descriptors to the bounded spill writer.
    /// @return Fixed guard-alternative segment.
    [[nodiscard]] auto& guard_alternative_segment() noexcept { return guard_alternatives_; }

    /// Exposes route-specific conjunctive guard atoms to the bounded spill writer.
    /// @return Fixed route-predicate segment.
    [[nodiscard]] auto& guard_predicate_segment() noexcept { return guard_predicates_; }

private:
    /// Sentinel representing an absent subject occurrence.
    static constexpr std::uint32_t no_context = std::numeric_limits<std::uint32_t>::max();

    /// Converts host counts to compact 32-bit arena coordinates.
    /// @param count Host byte or row count.
    /// @return Exact compact count.
    /// @errors Throws std::length_error when count exceeds UINT32_MAX.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic context table exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Checks an append against the compact address-space limit.
    /// @param offset First byte or row coordinate.
    /// @param count Appended byte or row count.
    /// @return No value.
    /// @errors Throws std::length_error when the combined range exceeds UINT32_MAX.
    static void ensure_range(std::uint32_t offset, std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max() - offset)
            throw std::length_error{"Semantic context range exceeds compact 32-bit coordinates"};
    }

    /// Encodes a complete owning context into its flat arenas and returns its fixed descriptor.
    /// @param context Context whose exact order and branch disjunctions must be preserved.
    /// @return Descriptor for the appended presentation and nested ranges.
    [[nodiscard]] SemanticContextFactRow encode_and_append(const SemanticContextFact& context) {
        SemanticContextFactRow row;
        row.id = context.id;
        row.subject_occurrence = context.subject_occurrence.value_or(no_context);
        row.predicate_text_offset = checked_count(predicate_text_.size());
        row.predicate_text_size = checked_count(context.predicate.size());
        row.alternative_context_offset = checked_count(alternative_contexts_.size());
        row.alternative_context_count = checked_count(context.alternative_contexts.size());
        row.conjunctive_context_offset = checked_count(conjunctive_contexts_.size());
        row.conjunctive_context_count = checked_count(context.conjunctive_contexts.size());
        row.function_index = context.function_index;
        row.typed_predicate_offset = checked_count(typed_predicates_.size());
        row.typed_predicate_count = checked_count(context.typed_predicates.size());
        row.guard_alternative_offset = checked_count(guard_alternatives_.size());
        row.guard_alternative_count = checked_count(context.guard_alternatives.size());
        row.strength = context.strength;
        ensure_range(row.predicate_text_offset, context.predicate.size());
        ensure_range(row.alternative_context_offset, context.alternative_contexts.size());
        ensure_range(row.conjunctive_context_offset, context.conjunctive_contexts.size());
        ensure_range(row.typed_predicate_offset, context.typed_predicates.size());
        ensure_range(row.guard_alternative_offset, context.guard_alternatives.size());
        std::size_t route_predicate_count{};
        for (const auto& route : context.guard_alternatives) {
            if (route.predicates.size() > std::numeric_limits<std::size_t>::max() - route_predicate_count)
                throw std::length_error{"Semantic context predicate count overflows host size"};
            route_predicate_count += route.predicates.size();
        }
        auto route_predicate_offset = checked_count(guard_predicates_.size());
        ensure_range(route_predicate_offset, route_predicate_count);
        predicate_text_.reserve_for_append(context.predicate.size());
        alternative_contexts_.reserve_for_append(context.alternative_contexts.size());
        conjunctive_contexts_.reserve_for_append(context.conjunctive_contexts.size());
        typed_predicates_.reserve_for_append(context.typed_predicates.size());
        guard_alternatives_.reserve_for_append(context.guard_alternatives.size());
        guard_predicates_.reserve_for_append(route_predicate_count);
        predicate_text_.append_range(context.predicate.begin(), context.predicate.end());
        alternative_contexts_.append_range(context.alternative_contexts.begin(), context.alternative_contexts.end());
        conjunctive_contexts_.append_range(context.conjunctive_contexts.begin(),
                                           context.conjunctive_contexts.end());
        typed_predicates_.append_range(context.typed_predicates.begin(), context.typed_predicates.end());
        for (const auto& route : context.guard_alternatives) {
            const auto predicate_count = checked_count(route.predicates.size());
            guard_alternatives_.push_back(SemanticGuardAlternativeRow{
                route_predicate_offset, predicate_count, static_cast<std::uint8_t>(route.complete)});
            guard_predicates_.append_range(route.predicates.begin(), route.predicates.end());
            route_predicate_offset += predicate_count;
        }
        return row;
    }

    /// Appends a context and publishes its descriptor after all referenced ranges exist.
    /// @param context Owning value to flatten.
    /// @return No value.
    void append(const SemanticContextFact& context) {
        detach_all();
        ensure_range(checked_count(rows_.size()), 1U);
        rows_.reserve_for_append(1U);
        const auto row = encode_and_append(context);
        rows_.push_back(row);
    }

    /// Materializes every backed arena before a mutation changes any one segment.
    /// @return No value; all nonempty segment storage becomes resident and independently owned.
    void detach_all() {
        rows_.reserve(rows_.size());
        predicate_text_.reserve(predicate_text_.size());
        alternative_contexts_.reserve(alternative_contexts_.size());
        conjunctive_contexts_.reserve(conjunctive_contexts_.size());
        typed_predicates_.reserve(typed_predicates_.size());
        guard_alternatives_.reserve(guard_alternatives_.size());
        guard_predicates_.reserve(guard_predicates_.size());
    }

    /// Adds one segment's capacity bytes to a saturated aggregate.
    /// @tparam Table Semantic row-table segment type.
    /// @param total Accumulated capacity.
    /// @param table Segment whose resident row capacity is counted.
    /// @return No value; arithmetic overflow saturates at UINT64_MAX.
    template <typename Table>
    static void add_capacity(std::uint64_t& total, const Table& table) noexcept {
        using Row = typename Table::value_type;
        const auto capacity = static_cast<std::uint64_t>(table.capacity());
        if (capacity > std::numeric_limits<std::uint64_t>::max() / sizeof(Row)) {
            total = std::numeric_limits<std::uint64_t>::max();
            return;
        }
        const auto bytes = capacity * sizeof(Row);
        total = bytes > std::numeric_limits<std::uint64_t>::max() - total
            ? std::numeric_limits<std::uint64_t>::max() : total + bytes;
    }

    /// Returns a bounds-checked immutable view into a flat row segment.
    /// @tparam Value Segment row type.
    /// @param segment Flat table containing the requested rows.
    /// @param offset First row coordinate.
    /// @param count Number of requested rows.
    /// @return Exact subspan, or an empty span for count zero.
    /// @errors Throws std::logic_error when the range is outside the segment.
    template <typename Value>
    [[nodiscard]] static std::span<const Value> range(const SemanticRowTable<Value>& segment,
                                                       std::uint32_t offset, std::uint32_t count) {
        if (offset > segment.size() || count > segment.size() - offset)
            throw std::logic_error{"Semantic context range is outside its flat arena"};
        return count == 0U ? std::span<const Value>{}
                           : std::span<const Value>{segment.data() + offset, count};
    }

    /// Copies one checked UTF-8 range for the compatibility owner.
    /// @param offset First text byte.
    /// @param count Number of text bytes.
    /// @return Owned predicate text; empty when count is zero.
    /// @errors Throws std::logic_error when the text range is outside the arena.
    [[nodiscard]] std::string text_range(std::uint32_t offset, std::uint32_t count) const {
        const auto text = range(predicate_text_, offset, count);
        return count == 0U ? std::string{} : std::string{text.data(), text.size()};
    }

    /// Reports whether all nested arenas are empty for a direct generation transfer.
    /// @return True when no text, caller IDs, predicates, or route descriptors exist.
    [[nodiscard]] bool all_arenas_empty() const noexcept {
        return predicate_text_.empty() && alternative_contexts_.empty() && conjunctive_contexts_.empty() &&
               typed_predicates_.empty() &&
               guard_alternatives_.empty() && guard_predicates_.empty();
    }

    /// Dense fixed context descriptors.
    SemanticRowTable<SemanticContextFactRow> rows_;
    /// Flat UTF-8 presentation predicates.
    SemanticRowTable<char> predicate_text_;
    /// Flat disjunctive caller-context identities.
    SemanticRowTable<std::uint32_t> alternative_contexts_;
    /// Flat conjunctive references preserving independent function scopes across projected facts.
    SemanticRowTable<std::uint32_t> conjunctive_contexts_;
    /// Flat legacy-compatible typed guard atoms.
    SemanticRowTable<SemanticGuardPredicate> typed_predicates_;
    /// Flat disjunctive route descriptors.
    SemanticRowTable<SemanticGuardAlternativeRow> guard_alternatives_;
    /// Flat conjunctive route-specific guard atoms.
    SemanticRowTable<SemanticGuardPredicate> guard_predicates_;
};

/// Identifies the stable producer rule that emitted one semantic-relation derivation.
/// Numeric values are part of the snapshot contract and must not be reused after publication.
enum class SemanticRelationRuleId : std::uint16_t {
    /// Producer was created by a legacy snapshot or has not yet been classified.
    unclassified = 0U,
    /// A scoped machine-effect contract rebases a preserved call result into its caller view.
    preserved_call_effect = 1U,
    /// A local or interprocedural address expression applies a witnessed displacement.
    address_adjustment = 2U,
    /// Two runtime roots resolve to the same concrete address within one lifetime epoch.
    resolved_same_object = 3U,
    /// A memory-backed pointer adjustment establishes one relative subobject view.
    resolved_subobject = 4U,
    /// Two roots denote the same process-wide static storage address.
    static_storage_identity = 5U,
    /// A Global DFG transparent value-flow transition supplies this relation.
    global_dfg_value_flow = 6U,
    /// A reaching STORE and later LOAD transfer selected memory bits.
    memory_reaching_definition = 7U,
    /// A width-compatible local COPY or bit-preserving CAST transfers exact bits.
    local_exact_transfer = 8U,
    /// A Low P-code operation creates a computed source-to-result dependency.
    local_computed_dependency = 9U,
    /// A typed quantity policy carries one semantic quantity through an approved operation.
    semantic_quantity_transfer = 10U,
    /// One incoming CFG edge supplies a PHI alternative.
    phi_incoming_edge = 11U,
    /// A static call boundary binds one caller argument to a callee entry value.
    call_argument_binding = 12U,
    /// A static call boundary binds a callee return value to a caller continuation value.
    call_return_binding = 13U,
    /// An explicit environment contract binds a registration capture or dispatch event to a callback.
    external_callback_binding = 14U,
    /// A client-supplied hypothesis directly establishes the represented relation.
    user_hypothesis = 15U,
    /// Two exact accesses constrain one compatible field slot across separate function bodies.
    field_slot_type_compatibility = 16U,
    /// A STORE-side type alternative flows to a LOAD-side value, with consumer requirements flowing back.
    field_slot_type_assignability = 17U,
};

/// States how explicitly listed logical premises within one derivation combine.
/// Producer support occurrences remain provenance anchors; they are never implicitly treated as premises.
/// Independent derivation bundles for one relation are OR alternatives.
enum class SemanticPremiseComposition : std::uint8_t {
    /// Legacy or unaudited support handles are retained without claiming their logical combination.
    unknown = 0U,
    /// Every listed grounded source occurrence is required for this one derivation.
    all_of = 1U,
};

/// Stores one rule-identified relation derivation, its provenance anchors, and explicitly typed logical premises.
struct SemanticRelationSupportBundle final {
    /// Source occurrences retained as provenance for this producer route.
    std::vector<std::uint32_t> occurrences;
    /// Stable rule that emitted this derivation, or unclassified for a legacy/unaudited producer.
    SemanticRelationRuleId rule_id{SemanticRelationRuleId::unclassified};
    /// Version of this rule's premise and conclusion contract; zero means unclassified.
    std::uint16_t rule_version{};
    /// Logical composition of premise_occurrences in this one derivation.
    SemanticPremiseComposition premise_composition{SemanticPremiseComposition::unknown};
    /// Occurrences explicitly interpreted as logical rule premises; empty when composition is unknown.
    std::vector<std::uint32_t> premise_occurrences;

    /// Compares the exact grouped source occurrence sequence.
    friend bool operator==(const SemanticRelationSupportBundle&, const SemanticRelationSupportBundle&) = default;
};

/// Preserves one typed relation instance without conflating callsite alternatives or source support.
struct SemanticRelationFact final {
    /// Semantic relation category kept separate from exact machine-bit identity.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Source value/operation occurrence in relation direction; type-assignability rules use constraint, not value-flow, direction.
    std::uint32_t source_occurrence{};
    /// Destination value/operation occurrence reached by the relation's dependency or constraint direction.
    std::uint32_t destination_occurrence{};
    /// Exact source bit interval when this relation maps a selected range.
    std::optional<SemanticBitRange> source_bits;
    /// Exact destination bit interval when this relation maps a selected range.
    std::optional<SemanticBitRange> destination_bits;
    /// Static callsite occurrence, exact PHI edge context, or supporting memory operation when applicable.
    std::optional<std::uint32_t> boundary_occurrence;
    /// Context row describing this invocation/guard alternative, or UINT32_MAX when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Legacy-compatible union of provenance anchors; logical premises live separately on derivation bundles.
    std::vector<std::uint32_t> support_occurrences;
    /// Must/may/hypothesis/unknown strength of this specific relation instance.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Guard rendering retained from Global DFG until typed predicate expressions are exposed there.
    std::string guard{"true"};
    /// Transformation semantics retained separately from path certainty and range precision.
    SemanticTransformationKind transformation{SemanticTransformationKind::unspecified};
    /// Stable client hypothesis identity; empty means the relation was derived from machine facts.
    std::string user_hypothesis_id;
    /// Signed byte displacement for an address expression, or a byte-relative destination view for a subobject
    /// relation. A subobject relation describes an adjusted pointer view, not allocation identity or type equality.
    std::optional<std::int64_t> byte_displacement;
    /// Stable provider contract authorizing this opaque asynchronous callback edge; empty for other relations.
    std::string environment_contract_id;
    /// Producer derivations retain source provenance separately from their explicit rule-premise references.
    std::vector<SemanticRelationSupportBundle> support_bundles;
    /// False when a legacy snapshot retained only the union and the original producer grouping is unknowable.
    bool support_bundles_complete{true};
};

/// Fixed-layout semantic relation row; variable support and text payloads live in generation arenas.
/// The row contains no C++ ownership objects, so it can live in the primary mapping or the bounded fact-page cache.
struct SemanticRelationFactRow final {
    /// Semantic relation category kept separate from exact machine-bit identity.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Source value/operation occurrence in relation direction; directed type constraints do not claim runtime flow.
    std::uint32_t source_occurrence{};
    /// Destination value/operation occurrence reached by the relation's dependency or constraint direction.
    std::uint32_t destination_occurrence{};
    /// Source half-open bit interval, when present.
    std::uint32_t source_begin_bit{};
    /// Exclusive end of the source bit interval.
    std::uint32_t source_end_bit{};
    /// Destination half-open bit interval, when present.
    std::uint32_t destination_begin_bit{};
    /// Exclusive end of the destination bit interval.
    std::uint32_t destination_end_bit{};
    /// Static boundary occurrence, or the invalid-index sentinel when absent.
    std::uint32_t boundary_occurrence{std::numeric_limits<std::uint32_t>::max()};
    /// Context row, or the invalid-index sentinel when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First support occurrence in the flat support arena.
    std::uint32_t support_offset{};
    /// Number of contiguous support occurrences beginning at support_offset.
    std::uint32_t support_count{};
    /// First descriptor in the flat support-bundle directory.
    std::uint32_t support_bundle_offset{};
    /// Number of original producer bundles retained for this canonical relation.
    std::uint32_t support_bundle_count{};
    /// First UTF-8 byte of the display guard in the shared relation text arena.
    std::uint32_t guard_offset{};
    /// Number of UTF-8 guard bytes.
    std::uint32_t guard_size{};
    /// Must/may/hypothesis/unknown strength of this relation instance.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Transformation semantics retained separately from certainty and range precision.
    SemanticTransformationKind transformation{SemanticTransformationKind::unspecified};
    /// First UTF-8 byte of the client hypothesis identity.
    std::uint32_t hypothesis_offset{};
    /// Number of hypothesis identity bytes.
    std::uint32_t hypothesis_size{};
    /// First UTF-8 byte of the external environment contract identity.
    std::uint32_t environment_contract_offset{};
    /// Number of environment contract identity bytes.
    std::uint32_t environment_contract_size{};
    /// Signed address displacement when the relation describes an adjusted pointer view.
    std::int64_t byte_displacement{};
    /// Presence bits for optional ranges, boundary, and byte displacement.
    std::uint16_t flags{};
    /// Whether bundle grouping fully represents the producer rows that were canonicalized.
    std::uint8_t support_bundles_complete{1U};
};
static_assert(std::is_trivially_copyable_v<SemanticRelationFactRow>);

/// Fixed directory row for one rule-aware relation derivation.
struct SemanticRelationSupportBundleRow final {
    /// First occurrence handle in the flat bundle-occurrence arena.
    std::uint32_t occurrence_offset{};
    /// Number of occurrence handles belonging to this producer bundle.
    std::uint32_t occurrence_count{};
    /// First occurrence handle in the shared premise/provenance arena for this bundle's logical premises.
    std::uint32_t premise_offset{};
    /// Number of explicitly classified rule-premise occurrences.
    std::uint32_t premise_count{};
    /// Stable rule identifier that emitted this relation derivation.
    SemanticRelationRuleId rule_id{SemanticRelationRuleId::unclassified};
    /// Version of the rule contract, or zero when the rule is unclassified.
    std::uint16_t rule_version{};
    /// Logical combination of occurrence premises in this derivation.
    SemanticPremiseComposition premise_composition{SemanticPremiseComposition::unknown};
};
static_assert(std::is_trivially_copyable_v<SemanticRelationSupportBundleRow>);

/// Owns the selected numeric and text ranges when relation provenance is read from evictable fact pages.
/// @invariants Published vectors remain immutable for the lifetime of the associated relation view.
struct SemanticRelationFactViewPayload final {
    /// Machine or solver support rows selected for this relation.
    std::vector<std::uint32_t> support_occurrences;
    /// Rule-aware derivation descriptors selected for this relation.
    std::vector<SemanticRelationSupportBundleRow> support_bundle_rows;
    /// Compact occurrence and premise payloads selected for those derivations.
    std::vector<std::uint32_t> support_bundle_occurrences;
    /// Guard bytes selected for this relation.
    std::vector<char> guard_text;
    /// User-hypothesis identity bytes selected for this relation.
    std::vector<char> hypothesis_text;
    /// Environment-contract identity bytes selected for this relation.
    std::vector<char> environment_contract_text;
};

/// Read view over one relation row and its support/text arena ranges.
/// Page-backed spans and string views own only the selected relation payload ranges.
struct SemanticRelationFactView final {
    /// Semantic relation category kept separate from exact machine-bit identity.
    SemanticRelationKind kind{SemanticRelationKind::computed_dependency};
    /// Source value/operation occurrence in relation direction; directed type constraints do not claim runtime flow.
    std::uint32_t source_occurrence{};
    /// Destination value/operation occurrence reached by the relation's dependency or constraint direction.
    std::uint32_t destination_occurrence{};
    /// Exact source bit interval when this relation maps selected bits.
    std::optional<SemanticBitRange> source_bits;
    /// Exact destination bit interval when this relation maps selected bits.
    std::optional<SemanticBitRange> destination_bits;
    /// Static callsite occurrence, PHI edge context, or supporting memory operation when applicable.
    std::optional<std::uint32_t> boundary_occurrence;
    /// Context row describing this invocation/guard alternative, or UINT32_MAX when unconditional.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Machine or solver support rows; separate rows remain OR alternatives.
    std::span<const std::uint32_t> support_occurrences;
    /// Rule-aware alternative-derivation directory, including separate provenance and premise ranges.
    std::span<const SemanticRelationSupportBundleRow> support_bundle_rows;
    /// Full flat occurrence arena addressed by support_bundle_rows.
    std::span<const std::uint32_t> support_bundle_occurrence_arena;
    /// Absolute arena ordinal represented by the first element of support_bundle_occurrence_arena.
    std::uint32_t support_bundle_occurrence_base{};
    /// False when a legacy snapshot retained only the support union, not its original grouping.
    bool support_bundles_complete{true};
    /// Must/may/hypothesis/unknown strength of this relation instance.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// Guard rendering retained from Global DFG until typed predicate expressions are exposed there.
    std::string_view guard{"true"};
    /// Transformation semantics retained separately from path certainty and range precision.
    SemanticTransformationKind transformation{SemanticTransformationKind::unspecified};
    /// Stable client hypothesis identity; empty means machine-derived relation.
    std::string_view user_hypothesis_id;
    /// Signed byte displacement for an address expression or rebased subobject view.
    std::optional<std::int64_t> byte_displacement;
    /// Stable provider contract authorizing an opaque asynchronous callback edge.
    std::string_view environment_contract_id;
    /// Keeps copied numeric or text ranges alive when the source page frames can be evicted.
    std::shared_ptr<const SemanticRelationFactViewPayload> payload_owner;

    /// Reads one original producer bundle as a non-owning occurrence span.
    /// @param index Dense producer-bundle index within this relation.
    /// @return Source occurrence handles that were emitted together by the original relation producer.
    /// @errors Throws std::out_of_range when index is absent or std::logic_error for invalid arena coordinates.
    [[nodiscard]] std::span<const std::uint32_t> support_bundle(std::size_t index) const {
        if (index >= support_bundle_rows.size())
            throw std::out_of_range{"Semantic relation support-bundle index is out of range"};
        const auto& bundle = support_bundle_rows[index];
        if (bundle.occurrence_offset < support_bundle_occurrence_base)
            throw std::logic_error{"Semantic relation support bundle begins before its selected arena range"};
        const auto relative_offset = static_cast<std::size_t>(bundle.occurrence_offset -
                                                              support_bundle_occurrence_base);
        if (relative_offset > support_bundle_occurrence_arena.size() ||
            bundle.occurrence_count > support_bundle_occurrence_arena.size() - relative_offset)
            throw std::logic_error{"Semantic relation support bundle points outside its flat arena"};
        return support_bundle_occurrence_arena.subspan(relative_offset, bundle.occurrence_count);
    }

    /// Reads the logical premises of one derivation without conflating them with provenance anchors.
    /// @param index Dense derivation-bundle index within this relation.
    /// @return Explicit occurrence premises, empty when the rule contract is unknown.
    /// @errors Throws std::out_of_range when index is absent or std::logic_error for invalid arena coordinates.
    [[nodiscard]] std::span<const std::uint32_t> support_bundle_premises(std::size_t index) const {
        if (index >= support_bundle_rows.size())
            throw std::out_of_range{"Semantic relation support-bundle index is out of range"};
        const auto& bundle = support_bundle_rows[index];
        if (bundle.premise_offset < support_bundle_occurrence_base)
            throw std::logic_error{"Semantic relation premises begin before their selected arena range"};
        const auto relative_offset = static_cast<std::size_t>(bundle.premise_offset -
                                                              support_bundle_occurrence_base);
        if (relative_offset > support_bundle_occurrence_arena.size() ||
            bundle.premise_count > support_bundle_occurrence_arena.size() - relative_offset)
            throw std::logic_error{"Semantic relation derivation premises point outside their flat arena"};
        return support_bundle_occurrence_arena.subspan(relative_offset, bundle.premise_count);
    }

    /// Returns the stable rule identity attached to one support derivation.
    /// @param index Dense producer-bundle index within this relation.
    /// @return Rule code for that derivation.
    /// @errors Throws std::out_of_range when index is absent.
    [[nodiscard]] SemanticRelationRuleId support_bundle_rule_id(std::size_t index) const {
        if (index >= support_bundle_rows.size())
            throw std::out_of_range{"Semantic relation support-bundle index is out of range"};
        return support_bundle_rows[index].rule_id;
    }

    /// Returns the contract version of one support derivation's rule.
    /// @param index Dense producer-bundle index within this relation.
    /// @return Rule version, or zero for an unclassified legacy derivation.
    /// @errors Throws std::out_of_range when index is absent.
    [[nodiscard]] std::uint16_t support_bundle_rule_version(std::size_t index) const {
        if (index >= support_bundle_rows.size())
            throw std::out_of_range{"Semantic relation support-bundle index is out of range"};
        return support_bundle_rows[index].rule_version;
    }

    /// Returns the explicit premise-composition contract for one support derivation.
    /// @param index Dense producer-bundle index within this relation.
    /// @return Whether the explicitly listed premise occurrences are conjunctive or remain logically unknown.
    /// @errors Throws std::out_of_range when index is absent.
    [[nodiscard]] SemanticPremiseComposition support_bundle_premise_composition(std::size_t index) const {
        if (index >= support_bundle_rows.size())
            throw std::out_of_range{"Semantic relation support-bundle index is out of range"};
        return support_bundle_rows[index].premise_composition;
    }

    /// Reconstructs the owning public relation contract for pages and long-lived client values.
    /// @return Independent relation value with copied support rows and strings.
    [[nodiscard]] SemanticRelationFact to_value() const {
        SemanticRelationFact value;
        value.kind = kind;
        value.source_occurrence = source_occurrence;
        value.destination_occurrence = destination_occurrence;
        value.source_bits = source_bits;
        value.destination_bits = destination_bits;
        value.boundary_occurrence = boundary_occurrence;
        value.context_id = context_id;
        value.support_occurrences.assign(support_occurrences.begin(), support_occurrences.end());
        value.strength = strength;
        value.guard = std::string{guard};
        value.transformation = transformation;
        value.user_hypothesis_id = std::string{user_hypothesis_id};
        value.byte_displacement = byte_displacement;
        value.environment_contract_id = std::string{environment_contract_id};
        value.support_bundles_complete = support_bundles_complete;
        value.support_bundles.reserve(support_bundle_rows.size());
        for (std::size_t index = 0U; index < support_bundle_rows.size(); ++index) {
            const auto occurrences = support_bundle(index);
            value.support_bundles.push_back(SemanticRelationSupportBundle{
                std::vector<std::uint32_t>{occurrences.begin(), occurrences.end()},
                support_bundle_rule_id(index), support_bundle_rule_version(index),
                support_bundle_premise_composition(index),
                std::vector<std::uint32_t>{support_bundle_premises(index).begin(),
                                           support_bundle_premises(index).end()}});
        }
        return value;
    }
};

/// Stores semantic relation facts as fixed rows plus flat support, derivation, premise, and UTF-8 arenas.
/// Owning values remain available at query boundaries; paged proof views copy only their selected numeric ranges.
class SemanticRelationFactTable final {
private:
    /// Encodes optional scalar coordinates without embedding std::optional in mapped rows.
    enum Flag : std::uint16_t {
        has_source_bits = 1U << 0U,
        has_destination_bits = 1U << 1U,
        has_boundary = 1U << 2U,
        has_byte_displacement = 1U << 3U,
    };

public:
    /// Owning public contract materialized by compatibility iteration.
    using value_type = SemanticRelationFact;

    /// Input iterator that materializes one relation into a cursor-local owner cache.
    class const_iterator final {
    public:
        /// Declares the owning relation yielded by dereference.
        using value_type = SemanticRelationFact;
        /// Difference type for standard range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Input category reflects that dereference replaces this cursor's cached row.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category avoids promising stable references across dereferences.
        using iterator_category = std::input_iterator_tag;
        /// Reference to this cursor's most recently materialized relation.
        using reference = const value_type&;
        /// Pointer to this cursor's most recently materialized relation.
        using pointer = const value_type*;

        /// Creates a default cursor required by C++ iterator concepts.
        const_iterator() = default;

        /// Creates a cursor at one dense relation row.
        /// @param table Parent table owning the row and its payload arenas.
        /// @param index Dense row position, including the one-past-end position.
        const_iterator(const SemanticRelationFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current row into the cursor-local owner cache.
        /// @return Full relation value; the reference remains valid until this cursor is dereferenced again.
        /// @errors Throws std::out_of_range for an invalid cursor and std::runtime_error when page storage fails.
        reference operator*() const {
            cached_row_ = table_->get(index_);
            return cached_row_;
        }

        /// Provides pointer-style access to the most recently materialized row.
        /// @return Pointer valid until this cursor is dereferenced again.
        pointer operator->() const { return &operator*(); }

        /// Advances to the following dense relation row.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept {
            ++index_;
            return *this;
        }

        /// Advances while preserving the prior cursor position as a value.
        /// @return Cursor position from before advancement.
        const_iterator operator++(int) noexcept {
            auto previous = *this;
            ++*this;
            return previous;
        }

        /// Compares table identity and dense position.
        /// @param left Cursor on the left side.
        /// @param right Cursor on the right side.
        /// @return True when both cursors denote the same row position.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

        /// Computes the same-table dense relation row distance.
        /// @param left Cursor whose index is the minuend.
        /// @param right Cursor whose index is the subtrahend.
        /// @return Signed row count between positions.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) noexcept {
            return static_cast<difference_type>(left.index_) - static_cast<difference_type>(right.index_);
        }

    private:
        /// Parent table; cursors never extend model-generation lifetime.
        const SemanticRelationFactTable* table_{};
        /// Dense row position into the parent table.
        std::size_t index_{};
        /// Per-cursor compatibility owner replaced on dereference.
        mutable value_type cached_row_;
    };

    /// Creates an empty relation table ready for construction.
    SemanticRelationFactTable() = default;

    /// Copies resident arenas or shares the source generation's immutable mapping owner.
    /// @param other Source table whose rows and payload ranges are copied or shared.
    SemanticRelationFactTable(const SemanticRelationFactTable& other) = default;

    /// Replaces this table with a copy or shared immutable view of another generation.
    /// @param other Source table replacing this value.
    /// @return This table after replacement.
    SemanticRelationFactTable& operator=(const SemanticRelationFactTable& other) = default;

    /// Transfers fixed rows and flat payload arenas without nested per-relation allocations.
    /// @param other Source table whose storage is transferred.
    SemanticRelationFactTable(SemanticRelationFactTable&& other) noexcept = default;

    /// Replaces this table by transferring another table's rows and arenas.
    /// @param other Source table replacing this value.
    /// @return This table after replacement.
    SemanticRelationFactTable& operator=(SemanticRelationFactTable&& other) noexcept = default;

    /// Returns the dense relation row count.
    /// @return Number of canonical relation facts.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the relation table contains no rows.
    /// @return True when there are no relation facts.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether all nonempty fixed and payload segments use external immutable backing.
    /// @return True when fixed rows and every populated support/text arena are externally backed.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (support_occurrences_.empty() || support_occurrences_.is_backed()) &&
               (support_bundle_rows_.empty() || support_bundle_rows_.is_backed()) &&
               (support_bundle_occurrences_.empty() || support_bundle_occurrences_.is_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Reports whether all nonempty fixed and payload segments use the bounded page provider.
    /// @return True when every populated relation segment is served by evictable pages.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return rows_.is_paged_backed() &&
               (support_occurrences_.empty() || support_occurrences_.is_paged_backed()) &&
               (support_bundle_rows_.empty() || support_bundle_rows_.is_paged_backed()) &&
               (support_bundle_occurrences_.empty() || support_bundle_occurrences_.is_paged_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_paged_backed());
    }

    /// Reports row and payload bytes supplied by the shared spill mapping.
    /// @return Sum of canonical segment bytes, excluding alignment and file headers.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + support_occurrences_.backed_bytes() + support_bundle_rows_.backed_bytes() +
               support_bundle_occurrences_.backed_bytes() + text_bytes_.backed_bytes();
    }

    /// Reports resident vector capacity for the fixed rows and all flat payload arenas.
    /// @return Capacity bytes excluding allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        const auto multiply = [](std::size_t count, std::size_t width) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            return count > maximum / width ? maximum : static_cast<std::uint64_t>(count) * width;
        };
        const auto add = [](std::uint64_t left, std::uint64_t right) {
            constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
            return right > maximum - left ? maximum : left + right;
        };
        auto total = add(multiply(rows_.capacity(), sizeof(SemanticRelationFactRow)),
                         multiply(support_occurrences_.capacity(), sizeof(std::uint32_t)));
        total = add(total, multiply(support_bundle_rows_.capacity(), sizeof(SemanticRelationSupportBundleRow)));
        total = add(total, multiply(support_bundle_occurrences_.capacity(), sizeof(std::uint32_t)));
        return add(total, multiply(text_bytes_.capacity(), sizeof(char)));
    }

    /// Returns lightweight views over every relation fact.
    /// @return Transform view; paged numeric ranges are copied per selected fact and remain owned by each view.
    [[nodiscard]] auto views() const {
        return std::views::iota(std::size_t{0U}, size()) |
               std::views::transform([this](std::size_t index) { return view(index); });
    }

    /// Reads one relation through borrowed or selected-copy support ranges and generation-owned text views.
    /// @param index Dense relation row index.
    /// @return View of its fixed row and selected support/proof/text ranges.
    /// @errors Throws std::out_of_range when index is absent and std::runtime_error when page-backed row access fails.
    [[nodiscard]] SemanticRelationFactView view(std::size_t index) const {
        const auto row = read_row(index);
        const auto has = [&](Flag flag) { return (row.flags & static_cast<std::uint16_t>(flag)) != 0U; };
        std::shared_ptr<SemanticRelationFactViewPayload> payload_owner;
        std::span<const std::uint32_t> support_occurrences;
        std::span<const SemanticRelationSupportBundleRow> support_bundle_rows;
        std::span<const std::uint32_t> support_bundle_occurrence_arena;
        std::uint32_t support_bundle_occurrence_base{};
        if (support_occurrences_.is_paged_backed() || support_bundle_rows_.is_paged_backed() ||
            support_bundle_occurrences_.is_paged_backed()) {
            // Copy only this relation's proof ranges so evicting a page cannot invalidate a returned view.
            auto selected_support = support_occurrences_.read_range(row.support_offset, row.support_count);
            if (!selected_support)
                throw std::runtime_error{"Cannot read relation support occurrences: " +
                                         selected_support.error().message};
            auto selected_bundles = support_bundle_rows_.read_range(row.support_bundle_offset,
                                                                    row.support_bundle_count);
            if (!selected_bundles)
                throw std::runtime_error{"Cannot read relation proof bundles: " +
                                         selected_bundles.error().message};

            std::size_t arena_begin = support_bundle_occurrences_.size();
            std::size_t arena_end{};
            for (const auto& bundle : *selected_bundles) {
                const auto include_range = [&](std::uint32_t offset, std::uint32_t count) {
                    const auto begin = static_cast<std::size_t>(offset);
                    const auto length = static_cast<std::size_t>(count);
                    if (begin > support_bundle_occurrences_.size() ||
                        length > support_bundle_occurrences_.size() - begin)
                        throw std::logic_error{"Semantic relation proof bundle exceeds its source arena"};
                    arena_begin = std::min(arena_begin, begin);
                    arena_end = std::max(arena_end, begin + length);
                };
                include_range(bundle.occurrence_offset, bundle.occurrence_count);
                include_range(bundle.premise_offset, bundle.premise_count);
            }
            if (selected_bundles->empty())
                arena_begin = 0U;
            if (arena_end < arena_begin)
                throw std::logic_error{"Semantic relation proof bundle ranges are not representable"};
            auto selected_bundle_occurrences = support_bundle_occurrences_.read_range(
                arena_begin, arena_end - arena_begin);
            if (!selected_bundle_occurrences)
                throw std::runtime_error{"Cannot read relation proof occurrence payloads: " +
                                         selected_bundle_occurrences.error().message};
            if (arena_begin > std::numeric_limits<std::uint32_t>::max())
                throw std::logic_error{"Semantic relation proof arena base exceeds compact coordinates"};

            payload_owner = std::make_shared<SemanticRelationFactViewPayload>();
            payload_owner->support_occurrences = std::move(*selected_support);
            payload_owner->support_bundle_rows = std::move(*selected_bundles);
            payload_owner->support_bundle_occurrences = std::move(*selected_bundle_occurrences);
            support_occurrences = std::span<const std::uint32_t>{payload_owner->support_occurrences.data(),
                                                                  payload_owner->support_occurrences.size()};
            support_bundle_rows = std::span<const SemanticRelationSupportBundleRow>{
                payload_owner->support_bundle_rows.data(), payload_owner->support_bundle_rows.size()};
            support_bundle_occurrence_arena = std::span<const std::uint32_t>{
                payload_owner->support_bundle_occurrences.data(), payload_owner->support_bundle_occurrences.size()};
            support_bundle_occurrence_base = static_cast<std::uint32_t>(arena_begin);
        } else {
            support_occurrences = support_range(row.support_offset, row.support_count);
            support_bundle_rows = support_bundle_range(row.support_bundle_offset, row.support_bundle_count);
            support_bundle_occurrence_arena = std::span<const std::uint32_t>{
                support_bundle_occurrences_.data(), support_bundle_occurrences_.size()};
        }
        std::string_view guard;
        std::string_view hypothesis;
        std::string_view environment_contract;
        if (text_bytes_.is_paged_backed()) {
            // Own the selected strings before releasing each short page lease to the shared cache.
            auto selected_guard = text_bytes_.read_range(row.guard_offset, row.guard_size);
            if (!selected_guard)
                throw std::runtime_error{"Cannot read relation guard text: " + selected_guard.error().message};
            auto selected_hypothesis = text_bytes_.read_range(row.hypothesis_offset, row.hypothesis_size);
            if (!selected_hypothesis)
                throw std::runtime_error{"Cannot read relation hypothesis text: " +
                                         selected_hypothesis.error().message};
            auto selected_environment_contract = text_bytes_.read_range(
                row.environment_contract_offset, row.environment_contract_size);
            if (!selected_environment_contract)
                throw std::runtime_error{"Cannot read relation environment-contract text: " +
                                         selected_environment_contract.error().message};
            if (!payload_owner)
                payload_owner = std::make_shared<SemanticRelationFactViewPayload>();
            auto& owned = *payload_owner;
            owned.guard_text = std::move(*selected_guard);
            owned.hypothesis_text = std::move(*selected_hypothesis);
            owned.environment_contract_text = std::move(*selected_environment_contract);
            guard = owned.guard_text.empty()
                        ? std::string_view{}
                        : std::string_view{owned.guard_text.data(), owned.guard_text.size()};
            hypothesis = owned.hypothesis_text.empty()
                             ? std::string_view{}
                             : std::string_view{owned.hypothesis_text.data(), owned.hypothesis_text.size()};
            environment_contract = owned.environment_contract_text.empty()
                                       ? std::string_view{}
                                       : std::string_view{owned.environment_contract_text.data(),
                                                          owned.environment_contract_text.size()};
        } else {
            guard = view_text(row.guard_offset, row.guard_size);
            hypothesis = view_text(row.hypothesis_offset, row.hypothesis_size);
            environment_contract = view_text(row.environment_contract_offset,
                                              row.environment_contract_size);
        }
        return SemanticRelationFactView{
            .kind = row.kind,
            .source_occurrence = row.source_occurrence,
            .destination_occurrence = row.destination_occurrence,
            .source_bits = has(has_source_bits)
                               ? std::optional<SemanticBitRange>{{row.source_begin_bit, row.source_end_bit}}
                               : std::nullopt,
            .destination_bits = has(has_destination_bits)
                                   ? std::optional<SemanticBitRange>{{row.destination_begin_bit,
                                                                      row.destination_end_bit}}
                                   : std::nullopt,
            .boundary_occurrence = has(has_boundary) ? std::optional<std::uint32_t>{row.boundary_occurrence}
                                                     : std::nullopt,
            .context_id = row.context_id,
            .support_occurrences = support_occurrences,
            .support_bundle_rows = support_bundle_rows,
            .support_bundle_occurrence_arena = support_bundle_occurrence_arena,
            .support_bundle_occurrence_base = support_bundle_occurrence_base,
            .support_bundles_complete = row.support_bundles_complete != 0U,
            .strength = row.strength,
            .guard = guard,
            .transformation = row.transformation,
            .user_hypothesis_id = hypothesis,
            .byte_displacement = has(has_byte_displacement)
                                     ? std::optional<std::int64_t>{row.byte_displacement}
                                     : std::nullopt,
            .environment_contract_id = environment_contract,
            .payload_owner = std::move(payload_owner),
        };
    }

    /// Reads one relation through the owning public value contract.
    /// @param index Dense relation row index.
    /// @return Complete independent relation value.
    /// @errors Throws std::out_of_range when index is absent and std::runtime_error when page-backed row access fails.
    [[nodiscard]] SemanticRelationFact get(std::size_t index) const { return view(index).to_value(); }

    /// Reads one relation by dense index as an owning value.
    /// @param index Dense relation row index.
    /// @return Complete independent relation value.
    /// @errors Throws std::out_of_range when index is absent and std::runtime_error when page-backed row access fails.
    [[nodiscard]] SemanticRelationFact operator[](std::size_t index) const { return get(index); }

    /// Returns a cursor positioned at the first relation row.
    /// @return Cursor at row zero.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{this, 0U}; }

    /// Returns a cursor positioned one row past the final relation.
    /// @return End cursor for this generation.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{this, size()}; }

    /// Reserves fixed-row capacity before a known relation batch.
    /// @param count Minimum row capacity to reserve.
    /// @return No value.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Encodes one copied owning relation into fixed and flat storage.
    /// @param value Source relation whose payloads are copied into compact arenas.
    /// @return No value; the prior row count is its new dense index.
    /// @errors Throws std::length_error when a compact 32-bit arena range is exceeded.
    void push_back(const SemanticRelationFact& value) { append(value); }

    /// Encodes one moved owning relation into fixed and flat storage.
    /// @param value Source relation whose nested payloads may be consumed.
    /// @return No value; the prior row count is its new dense index.
    /// @errors Throws std::length_error when a compact 32-bit arena range is exceeded.
    void push_back(SemanticRelationFact&& value) { append(value); }

    /// Appends an input range of owning relations in source order.
    /// @tparam Iterator Input iterator yielding relation-compatible values.
    /// @tparam Sentinel End marker compatible with Iterator.
    /// @param first First relation to append.
    /// @param last One-past-end sentinel.
    /// @return No value; every appended row retains source order.
    template <std::input_iterator Iterator, std::sentinel_for<Iterator> Sentinel>
    void append_range(Iterator first, Sentinel last) {
        for (; first != last; ++first)
            push_back(*first);
    }

    /// Appends a decoded relation batch and rebases its local payload handles.
    /// @param source Decoded batch whose handles are rebased into this destination.
    /// @return No value; source is cleared after successful transfer or append.
    /// @errors Throws std::length_error if combined row or arena lengths exceed 32-bit handles.
    void append_from(SemanticRelationFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && support_occurrences_.empty() && support_bundle_rows_.empty() &&
            support_bundle_occurrences_.empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto support_base = checked_offset(support_occurrences_.size());
        const auto bundle_base = checked_offset(support_bundle_rows_.size());
        const auto bundle_occurrence_base = checked_offset(support_bundle_occurrences_.size());
        const auto text_base = checked_offset(text_bytes_.size());
        ensure_combined_count(checked_count(size()), source.size());
        ensure_combined_count(support_base, source.support_occurrences_.size());
        ensure_combined_count(bundle_base, source.support_bundle_rows_.size());
        ensure_combined_count(bundle_occurrence_base, source.support_bundle_occurrences_.size());
        ensure_combined_count(text_base, source.text_bytes_.size());
        rows_.reserve_for_append(source.size());
        support_occurrences_.reserve_for_append(source.support_occurrences_.size());
        support_bundle_rows_.reserve_for_append(source.support_bundle_rows_.size());
        support_bundle_occurrences_.reserve_for_append(source.support_bundle_occurrences_.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.support_offset += support_base;
            row.support_bundle_offset += bundle_base;
            row.guard_offset += text_base;
            row.hypothesis_offset += text_base;
            row.environment_contract_offset += text_base;
            rows_.push_back(std::move(row));
        }
        for (auto bundle : source.support_bundle_rows_) {
            bundle.occurrence_offset += bundle_occurrence_base;
            bundle.premise_offset += bundle_occurrence_base;
            support_bundle_rows_.push_back(bundle);
        }
        support_occurrences_.append_range(source.support_occurrences_.begin(), source.support_occurrences_.end());
        support_bundle_occurrences_.append_range(source.support_bundle_occurrences_.begin(),
                                                 source.support_bundle_occurrences_.end());
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        source.clear();
    }

    /// Replaces a guard rendering after register-name normalization.
    /// @param index Dense relation row to update.
    /// @param guard New stable display text for the relation guard.
    /// @return No value; other relation coordinates and payload ranges remain unchanged.
    /// @errors Throws std::out_of_range for an invalid row, std::runtime_error for a page-provider failure, and
    /// std::length_error for an oversized text arena.
    void replace_guard(std::size_t index, std::string_view guard) {
        auto row = read_row(index);
        append_text(guard, row.guard_offset, row.guard_size);
        rows_.replace(index, row);
    }

    /// Removes rows satisfying a predicate and compacts all flat payload ranges.
    /// @tparam Predicate Callable accepting one const owning relation.
    /// @param predicate Returns true for rows to discard.
    /// @return No value; retained relations preserve their prior dense order.
    /// @sideeffects Builds a replacement table before releasing the old row and arena storage.
    template <typename Predicate>
    void erase_if(Predicate predicate) {
        SemanticRelationFactTable replacement;
        replacement.reserve(size());
        for (const auto& relation : *this)
            if (!predicate(relation))
                replacement.push_back(relation);
        *this = std::move(replacement);
    }

    /// Releases all resident or externally backed relation rows and payload arenas.
    /// @return No value; the table becomes empty.
    void clear() noexcept {
        rows_.clear();
        support_occurrences_.clear();
        support_bundle_rows_.clear();
        support_bundle_occurrences_.clear();
        text_bytes_.clear();
    }

    /// Releases unused capacity when the relation table is empty.
    /// @return No value; nonempty rows and backing remain unchanged.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        support_occurrences_.release_empty_resident_capacity();
        support_bundle_rows_.release_empty_resident_capacity();
        support_bundle_occurrences_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Exposes fixed relation rows to an atomic shared spill writer.
    /// @return Mutable fixed-row segment, bindable only with the associated payload segments.
    [[nodiscard]] auto& row_segment() noexcept { return rows_; }

    /// Exposes fixed relation rows through a const storage-policy view.
    /// @return Const row segment, including whether it is resident, contiguous-backed, or page-backed.
    [[nodiscard]] const auto& row_segment() const noexcept { return rows_; }

    /// Exposes support handles to an atomic shared spill writer.
    /// @return Mutable flat support segment.
    [[nodiscard]] auto& support_segment() noexcept { return support_occurrences_; }

    /// Exposes producer bundle descriptors to the shared spill writer.
    /// @return Fixed support-bundle directory segment.
    [[nodiscard]] auto& support_bundle_segment() noexcept { return support_bundle_rows_; }

    /// Exposes grouped source occurrences to the shared spill writer.
    /// @return Flat support-bundle occurrence segment.
    [[nodiscard]] auto& support_bundle_occurrence_segment() noexcept { return support_bundle_occurrences_; }

    /// Exposes shared guard/hypothesis/environment text to an atomic shared spill writer.
    /// @return Mutable flat UTF-8 byte segment.
    [[nodiscard]] auto& text_segment() noexcept { return text_bytes_; }

private:
    /// Copies a fixed row while its page is leased so row metadata never escapes an evictable frame.
    /// @param index Dense relation row index.
    /// @return Stable row value for resolving payload ranges or detaching a mutation.
    /// @errors Throws std::out_of_range for a missing row and std::runtime_error for a page-provider failure.
    [[nodiscard]] SemanticRelationFactRow read_row(std::size_t index) const {
        if (index >= rows_.size())
            throw std::out_of_range{"Semantic relation fact index is out of range"};
        const auto result = rows_.read(index);
        if (!result)
            throw std::runtime_error{"Cannot read semantic relation fact row: " + result.error().message};
        return *result;
    }

    /// Encodes one relation value after checking compact offsets and appending its payloads.
    /// @param value Source relation whose values are represented by this new row.
    /// @return No value; the row is published after all arena ranges are recorded.
    /// @errors Throws std::length_error when any 32-bit arena coordinate is exceeded.
    void append(const SemanticRelationFact& value) {
        SemanticRelationFactRow row;
        row.kind = value.kind;
        row.source_occurrence = value.source_occurrence;
        row.destination_occurrence = value.destination_occurrence;
        if (value.source_bits) {
            row.flags |= has_source_bits;
            row.source_begin_bit = value.source_bits->begin_bit;
            row.source_end_bit = value.source_bits->end_bit;
        }
        if (value.destination_bits) {
            row.flags |= has_destination_bits;
            row.destination_begin_bit = value.destination_bits->begin_bit;
            row.destination_end_bit = value.destination_bits->end_bit;
        }
        if (value.boundary_occurrence) {
            row.flags |= has_boundary;
            row.boundary_occurrence = *value.boundary_occurrence;
        }
        row.context_id = value.context_id;
        row.support_offset = checked_offset(support_occurrences_.size());
        row.support_count = checked_count(value.support_occurrences.size());
        row.support_bundle_offset = checked_offset(support_bundle_rows_.size());
        const bool synthesize_bundle = value.support_bundles_complete && value.support_bundles.empty() &&
                                       !value.support_occurrences.empty();
        const auto bundle_count = value.support_bundles.size() + static_cast<std::size_t>(synthesize_bundle);
        row.support_bundle_count = checked_count(bundle_count);
        row.support_bundles_complete = static_cast<std::uint8_t>(value.support_bundles_complete);
        ensure_combined_count(row.support_bundle_offset, bundle_count);
        std::size_t bundle_occurrence_count{};
        for (const auto& bundle : value.support_bundles) {
            const auto bundle_size = bundle.occurrences.size();
            if (bundle.premise_occurrences.size() > std::numeric_limits<std::size_t>::max() - bundle_size ||
                bundle_size + bundle.premise_occurrences.size() >
                    std::numeric_limits<std::size_t>::max() - bundle_occurrence_count)
                throw std::length_error{"Semantic relation support-bundle size overflows host size"};
            bundle_occurrence_count += bundle_size + bundle.premise_occurrences.size();
        }
        if (synthesize_bundle) {
            if (value.support_occurrences.size() >
                std::numeric_limits<std::size_t>::max() - bundle_occurrence_count)
                throw std::length_error{"Semantic relation support-bundle size overflows host size"};
            bundle_occurrence_count += value.support_occurrences.size();
        }
        const auto bundle_occurrence_offset = checked_offset(support_bundle_occurrences_.size());
        ensure_combined_count(bundle_occurrence_offset, bundle_occurrence_count);
        support_bundle_rows_.reserve_for_append(bundle_count);
        support_bundle_occurrences_.reserve_for_append(bundle_occurrence_count);
        support_occurrences_.append_range(value.support_occurrences.begin(), value.support_occurrences.end());
        const auto append_bundle = [&](std::span<const std::uint32_t> occurrences,
                                       SemanticRelationRuleId rule_id, std::uint16_t rule_version,
                                       SemanticPremiseComposition premise_composition,
                                       std::span<const std::uint32_t> premises) {
            const auto offset = checked_offset(support_bundle_occurrences_.size());
            const auto count = checked_count(occurrences.size());
            support_bundle_occurrences_.append_range(occurrences.begin(), occurrences.end());
            const auto premise_offset = checked_offset(support_bundle_occurrences_.size());
            const auto premise_count = checked_count(premises.size());
            support_bundle_occurrences_.append_range(premises.begin(), premises.end());
            support_bundle_rows_.push_back(SemanticRelationSupportBundleRow{
                offset, count, premise_offset, premise_count, rule_id, rule_version, premise_composition});
        };
        for (const auto& bundle : value.support_bundles)
            append_bundle(bundle.occurrences, bundle.rule_id, bundle.rule_version, bundle.premise_composition,
                          bundle.premise_occurrences);
        if (synthesize_bundle)
            append_bundle(value.support_occurrences, SemanticRelationRuleId::unclassified, 0U,
                          SemanticPremiseComposition::unknown, {});
        append_text(value.guard, row.guard_offset, row.guard_size);
        row.strength = value.strength;
        row.transformation = value.transformation;
        append_text(value.user_hypothesis_id, row.hypothesis_offset, row.hypothesis_size);
        if (value.byte_displacement) {
            row.flags |= has_byte_displacement;
            row.byte_displacement = *value.byte_displacement;
        }
        append_text(value.environment_contract_id, row.environment_contract_offset,
                    row.environment_contract_size);
        rows_.push_back(std::move(row));
    }

    /// Converts a payload count or start position into a checked 32-bit handle.
    /// @param count Size to represent.
    /// @return Exact 32-bit value when representable.
    /// @errors Throws std::length_error when count exceeds the row format.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic relation payload exceeds compact 32-bit handles"};
        return static_cast<std::uint32_t>(count);
    }

    /// Converts an arena size to a checked 32-bit start offset.
    /// @param size Current arena length.
    /// @return Exact offset when representable.
    /// @errors Throws std::length_error when size exceeds the row format.
    [[nodiscard]] static std::uint32_t checked_offset(std::size_t size) { return checked_count(size); }

    /// Verifies that a base offset plus a batch length fits the compact arena domain.
    /// @param base Existing arena length.
    /// @param additional Appended payload length.
    /// @return No value when the combined end offset is representable.
    /// @errors Throws std::length_error on overflow.
    static void ensure_combined_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Combined semantic relation payload exceeds compact arena handles"};
    }

    /// Appends one exact UTF-8 string range to the shared text arena.
    /// @param text Source text to preserve.
    /// @param offset Receives the first byte position.
    /// @param count Receives the encoded byte length.
    /// @return No value; empty text is represented by a zero-length range.
    /// @errors Throws std::length_error when the shared text arena exceeds 32-bit coordinates.
    void append_text(std::string_view text, std::uint32_t& offset, std::uint32_t& count) {
        offset = checked_offset(text_bytes_.size());
        count = checked_count(text.size());
        text_bytes_.append_range(text.begin(), text.end());
    }

    /// Returns a typed support subrange without forming a pointer for an empty range.
    /// @param offset First support occurrence.
    /// @param count Number of contiguous support occurrences.
    /// @return Empty or bounded read-only span into the support arena.
    [[nodiscard]] std::span<const std::uint32_t> support_range(std::uint32_t offset,
                                                               std::uint32_t count) const noexcept {
        if (count == 0U)
            return {};
        return {support_occurrences_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Returns a bounded view over this relation's producer-bundle directory.
    /// @param offset First bundle row.
    /// @param count Number of contiguous bundle rows.
    /// @return Empty or bounded span into the bundle directory.
    /// @errors Throws std::logic_error when the range exceeds the directory.
    [[nodiscard]] std::span<const SemanticRelationSupportBundleRow> support_bundle_range(
        std::uint32_t offset, std::uint32_t count) const {
        if (offset > support_bundle_rows_.size() || count > support_bundle_rows_.size() - offset)
            throw std::logic_error{"Semantic relation support-bundle range is outside its directory"};
        return count == 0U ? std::span<const SemanticRelationSupportBundleRow>{}
                           : std::span<const SemanticRelationSupportBundleRow>{
                                 support_bundle_rows_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Returns one text subrange while avoiding pointer arithmetic for empty strings.
    /// @param offset First UTF-8 byte.
    /// @param count Encoded byte length.
    /// @return Exact string view or an empty view.
    [[nodiscard]] std::string_view view_text(std::uint32_t offset, std::uint32_t count) const noexcept {
        return count == 0U ? std::string_view{}
                           : std::string_view{text_bytes_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Fixed-size relation coordinates and provenance handles.
    SemanticRowTable<SemanticRelationFactRow> rows_;
    /// Flat operation and solver support occurrence handles.
    SemanticRowTable<std::uint32_t> support_occurrences_;
    /// Fixed descriptors for producer-grouped support occurrences.
    SemanticRowTable<SemanticRelationSupportBundleRow> support_bundle_rows_;
    /// Flat source occurrence handles grouped by their original relation producer.
    SemanticRowTable<std::uint32_t> support_bundle_occurrences_;
    /// Flat guard, hypothesis, and environment-contract UTF-8 bytes.
    SemanticRowTable<char> text_bytes_;
};

/// Selects one reversible client assertion that adds an interpretation without editing machine-derived facts.
enum class SemanticUserHypothesisKind : std::uint8_t {
    /// The two selected value occurrences should be treated as one source type for this model generation.
    same_type,
    /// A machine-observed field access is hypothesized at a caller-supplied byte offset and optional bit range.
    field_layout,
};

/// Describes one stable, replaceable client hypothesis applied to a machine-derived semantic model.
struct SemanticUserHypothesis final {
    /// Caller-stable nonempty identity used to trace or revoke this assertion.
    std::string id;
    /// Interpretation relation proposed by the client.
    SemanticUserHypothesisKind kind{SemanticUserHypothesisKind::same_type};
    /// First value endpoint for SameType, or the observed LOAD/STORE operation for field_layout.
    StableGlobalDfgNodeRef subject;
    /// Second value endpoint required only for SameType.
    std::optional<StableGlobalDfgNodeRef> related_value;
    /// Signed owner-relative byte offset required only for field_layout.
    std::optional<std::int64_t> field_byte_offset;
    /// Optional logical lane in the existing physical access; absent preserves its whole-access interpretation.
    std::optional<SemanticBitRange> logical_bits;
};

/// Records one bounded analysis limitation and its strongest unambiguous source coordinates.
/// The occurrence and object group are generation-local handles; context and bit range are optional refinements.
/// A missing context uses UINT32_MAX, while competing context/range alternatives remain intentionally unset.
struct SemanticFrontier final {
    /// Stable reason code suitable for queries and telemetry aggregation.
    std::string reason;
    /// Related source occurrence, when a concrete graph node was available.
    std::optional<std::uint32_t> occurrence;
    /// Optional object group whose interpretation has this unresolved dependency.
    std::optional<std::uint32_t> object_group;
    /// Short explanation suitable for a diagnostic report without exposing a binary payload.
    std::string explanation;
    /// Context that uniquely qualifies this frontier, or UINT32_MAX when several alternatives remain possible.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Exact half-open bit interval involved in the unresolved relation, when one is uniquely supported.
    std::optional<SemanticBitRange> bit_range;

    /// Compares the complete bounded diagnostic evidence without depending on its storage encoding.
    friend bool operator==(const SemanticFrontier&, const SemanticFrontier&) = default;
};

/// Fixed row for one unresolved analysis boundary; diagnostic strings live in the adjacent shared text arena.
/// @invariants Optional handles and bit ranges use explicit presence markers, and every text coordinate lies within
///             the table-owned arena so a malformed range cannot expose bytes from an adjacent fact.
export struct SemanticFrontierRow final {
    /// Start of the stable reason code in the shared UTF-8 text arena.
    std::uint32_t reason_offset{};
    /// Byte count of the reason code.
    std::uint32_t reason_size{};
    /// Start of the bounded human-readable explanation in the shared UTF-8 text arena.
    std::uint32_t explanation_offset{};
    /// Byte count of the explanation.
    std::uint32_t explanation_size{};
    /// Related occurrence handle, meaningful only when has_occurrence is set.
    std::uint32_t occurrence{};
    /// Candidate object-group handle, meaningful only when has_object_group is set.
    std::uint32_t object_group{};
    /// Context handle or the canonical no-context sentinel.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// First bit in the exact half-open unresolved interval, meaningful only when has_bit_range is set.
    std::uint32_t bit_range_begin{};
    /// One-past-last bit in the exact half-open unresolved interval.
    std::uint32_t bit_range_end{};
    /// Explicit optional-occurrence marker; zero is a valid occurrence handle.
    std::uint8_t has_occurrence{};
    /// Explicit optional-object marker; zero is a valid object-group handle.
    std::uint8_t has_object_group{};
    /// Explicit optional-range marker; an absent range differs from the empty interval [0,0).
    std::uint8_t has_bit_range{};

    /// Compares canonical row coordinates for table/storage tests.
    friend bool operator==(const SemanticFrontierRow&, const SemanticFrontierRow&) = default;
};

static_assert(std::is_trivially_copyable_v<SemanticFrontierRow>);

/// Non-owning bounded diagnostic view over one canonical frontier row.
export struct SemanticFrontierView final {
    /// Stable machine-readable reason code backed by the owning table's text arena.
    std::string_view reason;
    /// Related source occurrence, when a concrete graph node was available.
    std::optional<std::uint32_t> occurrence;
    /// Candidate object group, when the unresolved interpretation is object-specific.
    std::optional<std::uint32_t> object_group;
    /// Bounded explanation backed by the owning table's text arena.
    std::string_view explanation;
    /// Context that uniquely qualifies this frontier, or the canonical no-context sentinel.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Exact half-open bit interval, when one is uniquely supported.
    std::optional<SemanticBitRange> bit_range;

    /// Materializes a compatibility value whose text is independent of the table lifetime.
    /// @return Owning frontier with the same reason, handles, explanation, context, and bit range.
    [[nodiscard]] SemanticFrontier to_value() const {
        return SemanticFrontier{std::string{reason}, occurrence, object_group, std::string{explanation}, context_id,
                               bit_range};
    }
};

/// Stores canonical unresolved-frontier facts as fixed rows plus one spillable shared text segment.
/// @invariants Handles and bit coordinates retain their model-generation meaning; non-owning views are available for
///             contiguous storage, page-backed reads copy bounded diagnostic ranges, and iterator references remain
///             valid only until that iterator advances.
export class SemanticFrontierTable final {
public:
    /// Owning compatibility value exposed to clients and snapshot boundaries.
    using value_type = SemanticFrontier;

    /// Input cursor materializing one frontier so text references never outlive a generation-owned mapping.
    class const_iterator final {
    public:
        /// Value produced by cursor dereference.
        using value_type = SemanticFrontier;
        /// Signed cursor displacement type.
        using difference_type = std::ptrdiff_t;
        /// The cursor yields its cached owning value one row at a time.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy iterator category matching the input-only lifetime contract.
        using iterator_category = std::input_iterator_tag;
        /// Reference to the current cursor-owned materialized frontier.
        using reference = const value_type&;
        /// Pointer to the current cursor-owned materialized frontier.
        using pointer = const value_type*;

        /// Creates an unbound end-compatible cursor.
        const_iterator() = default;

        /// Binds a cursor to one dense frontier coordinate.
        /// @param table Immutable table that owns fixed rows and shared text.
        /// @param index Dense frontier index, including the one-past-end position.
        const_iterator(const SemanticFrontierTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the addressed frontier once for this cursor position.
        /// @return Current frontier; its strings remain owned by this cursor until advancement.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer access to the current cursor-owned frontier.
        /// @return Pointer valid until the cursor advances.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense frontier and releases the previous materialized value.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept {
            ++index_;
            cached_valid_ = false;
            return *this;
        }

        /// Copies and advances to the next frontier.
        /// @return Cursor position before advancement.
        const_iterator operator++(int) noexcept {
            auto prior = *this;
            ++*this;
            return prior;
        }

        /// Compares table identity and dense row position.
        /// @param left First cursor.
        /// @param right Second cursor.
        /// @return True when both cursors refer to the same frontier or end position.
        friend bool operator==(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Parent table retaining the canonical row and text segments.
        const SemanticFrontierTable* table_{};
        /// Dense row position within the parent table.
        std::size_t index_{};
        /// Cursor-owned decoded value keeping both diagnostic strings alive during iteration.
        mutable value_type cached_row_;
        /// Indicates whether cached_row_ corresponds to index_.
        mutable bool cached_valid_{};
    };

    /// Creates an empty canonical frontier table.
    SemanticFrontierTable() = default;

    /// Returns the number of canonical unresolved-frontier rows.
    /// @return Dense row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether no unresolved-frontier rows are present.
    /// @return True when the row table is empty.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether row and nonempty text segments have been moved to the shared spill mapping.
    /// @return True when no table-owned payload remains in ordinary vectors.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Reports whether fixed rows and all nonempty diagnostic bytes use the bounded evictable page source.
    /// @return True when every nonempty segment is page-backed rather than only contiguously mapped.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return rows_.is_paged_backed() && (text_bytes_.empty() || text_bytes_.is_paged_backed());
    }

    /// Returns exact bytes retained by this table's spill-backed row and text segments.
    /// @return Backed payload bytes, excluding mapping headers and alignment.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        const auto row_bytes = static_cast<std::uint64_t>(rows_.backed_bytes());
        const auto text_bytes = static_cast<std::uint64_t>(text_bytes_.backed_bytes());
        return text_bytes > std::numeric_limits<std::uint64_t>::max() - row_bytes
                   ? std::numeric_limits<std::uint64_t>::max()
                   : row_bytes + text_bytes;
    }

    /// Returns ordinary vector capacity for both fixed rows and diagnostic text.
    /// @return Resident payload capacity, excluding vector and allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        constexpr auto max = std::numeric_limits<std::uint64_t>::max();
        if (rows_.capacity() > max / sizeof(SemanticFrontierRow))
            return max;
        const auto row_bytes = static_cast<std::uint64_t>(rows_.capacity()) * sizeof(SemanticFrontierRow);
        const auto text_bytes = static_cast<std::uint64_t>(text_bytes_.capacity());
        return text_bytes > max - row_bytes ? max : row_bytes + text_bytes;
    }

    /// Returns resident capacity for the shared semantic-table spill budget.
    /// @return Resident bytes retained by the row and text segments.
    [[nodiscard]] std::uint64_t capacity_bytes() const noexcept { return resident_capacity_bytes(); }

    /// Returns a checked view without allocating diagnostic strings for contiguous storage.
    /// @param index Dense frontier row index.
    /// @return Non-owning strings valid until the table is mutated or destroyed.
    /// @errors Throws std::out_of_range for a missing row, std::logic_error for malformed coordinates or page-backed
    ///          storage. Use get() for a page-backed row so no view escapes an evictable page lease.
    [[nodiscard]] SemanticFrontierView view(std::size_t index) const {
        if (rows_.is_paged_backed() || text_bytes_.is_paged_backed())
            throw std::logic_error{"A page-backed frontier requires owning access through get()"};
        const auto& row = rows_[index];
        validate_row(row);
        return SemanticFrontierView{text_range(row.reason_offset, row.reason_size),
                                    row.has_occurrence != 0U
                                        ? std::optional<std::uint32_t>{row.occurrence}
                                        : std::nullopt,
                                    row.has_object_group != 0U
                                        ? std::optional<std::uint32_t>{row.object_group}
                                        : std::nullopt,
                                    text_range(row.explanation_offset, row.explanation_size),
                                    row.context_id,
                                    row.has_bit_range != 0U
                                        ? std::optional<SemanticBitRange>{
                                              SemanticBitRange{row.bit_range_begin, row.bit_range_end}}
                                        : std::nullopt};
    }

    /// Updates only derived context/range coordinates without materializing or rewriting diagnostic strings.
    /// @param index Dense frontier row to refine.
    /// @param context_id Unique context proven for this frontier, or the canonical no-context sentinel.
    /// @param bit_range Unique exact bit interval, or empty when alternatives remain ambiguous.
    /// @return No value; fixed-row storage performs copy-on-write if another model shares this generation.
    /// @errors Throws std::out_of_range when index does not identify a row.
    void set_coordinates(std::size_t index, std::uint32_t context_id,
                         std::optional<SemanticBitRange> bit_range) {
        rows_.modify(index, [&](SemanticFrontierRow& row) {
            row.context_id = context_id;
            row.has_bit_range = static_cast<std::uint8_t>(bit_range.has_value());
            row.bit_range_begin = bit_range ? bit_range->begin_bit : 0U;
            row.bit_range_end = bit_range ? bit_range->end_bit : 0U;
        });
    }

    /// Reads one independently owned compatibility frontier, copying only its selected row and text when page-backed.
    /// @param index Dense frontier index.
    /// @return Frontier whose diagnostic strings own their bytes.
    [[nodiscard]] SemanticFrontier get(std::size_t index) const {
        if (!rows_.is_paged_backed() && !text_bytes_.is_paged_backed())
            return view(index).to_value();
        if (index >= size())
            throw std::out_of_range{"Semantic frontier index is out of range"};

        const auto row = rows_.read(index);
        if (!row)
            throw std::runtime_error{"A page-backed semantic frontier row could not be read: " +
                                     row.error().message};
        validate_row(*row);
        return SemanticFrontier{copy_text_range(row->reason_offset, row->reason_size),
                                row->has_occurrence != 0U
                                    ? std::optional<std::uint32_t>{row->occurrence}
                                    : std::nullopt,
                                row->has_object_group != 0U
                                    ? std::optional<std::uint32_t>{row->object_group}
                                    : std::nullopt,
                                copy_text_range(row->explanation_offset, row->explanation_size),
                                row->context_id,
                                row->has_bit_range != 0U
                                    ? std::optional<SemanticBitRange>{
                                          SemanticBitRange{row->bit_range_begin, row->bit_range_end}}
                                    : std::nullopt};
    }

    /// Reads the frequently indexed occurrence handle without materializing diagnostic text.
    /// @param index Dense frontier index.
    /// @return Optional occurrence associated with the frontier.
    [[nodiscard]] std::optional<std::uint32_t> occurrence_at(std::size_t index) const {
        if (index >= size())
            throw std::out_of_range{"Semantic frontier index is out of range"};
        const auto row = rows_.read(index);
        if (!row)
            throw std::runtime_error{"A semantic frontier occurrence row could not be read: " +
                                     row.error().message};
        if (row->has_occurrence > 1U)
            throw std::logic_error{"Semantic frontier row has an invalid occurrence marker"};
        return row->has_occurrence != 0U ? std::optional<std::uint32_t>{row->occurrence} : std::nullopt;
    }

    /// Reads one frontier by dense row index.
    /// @param index Dense frontier index.
    /// @return Independent compatibility value.
    [[nodiscard]] SemanticFrontier operator[](std::size_t index) const { return get(index); }

    /// Returns the first frontier as an owning value.
    /// @return First frontier.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticFrontier front() const { return get(0U); }

    /// Returns the final frontier as an owning value.
    /// @return Final frontier.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticFrontier back() const { return get(size() - 1U); }

    /// Returns a cursor for the first frontier.
    /// @return Begin cursor.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }

    /// Returns the one-past-last frontier cursor.
    /// @return End cursor.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Appends one frontier by copying its diagnostic text into the shared arena.
    /// @param frontier Source frontier whose generation-local handles remain unchanged.
    /// @return No value; the frontier receives the next dense row index.
    /// @errors Throws std::length_error when a row or text coordinate exceeds its 32-bit representation.
    void push_back(const SemanticFrontier& frontier) { append(frontier); }

    /// Appends a moved frontier while encoding its strings into the shared arena.
    /// @param frontier Source frontier whose generation-local handles remain unchanged.
    /// @return No value; the frontier receives the next dense row index.
    /// @errors Throws std::length_error when a row or text coordinate exceeds its 32-bit representation.
    void push_back(SemanticFrontier&& frontier) { append(frontier); }

    /// Appends another decoded or staged frontier table and rebases its text ranges.
    /// @param source Batch whose canonical facts are transferred or copied into this table.
    /// @return No value; destination rows precede source rows.
    /// @sideeffects Clears a resident source after copying; a backed source remains immutable.
    void append_from(SemanticFrontierTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto text_base = checked_count(text_bytes_.size());
        ensure_count(text_base, source.text_bytes_.size());
        rows_.reserve_for_append(source.rows_.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.reason_offset += text_base;
            row.explanation_offset += text_base;
            rows_.push_back(row);
        }
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        if (!source.is_backed())
            source.clear();
    }

    /// Removes rows selected by a predicate while rebuilding compact text offsets atomically.
    /// @param predicate Callable accepting each owning frontier and returning true to erase it.
    /// @return Number of removed rows.
    /// @sideeffects Replaces this table only after all retained rows have been re-encoded successfully.
    template <typename Predicate>
    std::size_t erase_if(Predicate&& predicate) {
        SemanticFrontierTable replacement;
        std::size_t removed{};
        for (const auto& frontier : *this) {
            if (std::invoke(predicate, frontier)) {
                ++removed;
            } else {
                replacement.push_back(frontier);
            }
        }
        if (removed != 0U)
            *this = std::move(replacement);
        return removed;
    }

    /// Releases all rows, text, and shared mapping ownership.
    /// @return No value; the table becomes empty.
    void clear() noexcept {
        rows_.clear();
        text_bytes_.clear();
    }

    /// Releases empty resident capacity after every frontier has been removed.
    /// @return No value; nonempty tables retain their generation storage.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Returns the fixed frontier-row segment for atomic spill mapping.
    /// @return Mutable canonical rows, which must be mapped with the matching text segment.
    [[nodiscard]] SemanticRowTable<SemanticFrontierRow>& row_segment() noexcept { return rows_; }

    /// Returns the shared reason/explanation arena for atomic spill mapping.
    /// @return Mutable text bytes associated with the fixed frontier rows.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

private:
    /// Converts a host coordinate to the compact table's checked unsigned 32-bit coordinate.
    /// @param value Host-size row, offset, or text length.
    /// @return Compact coordinate.
    /// @errors Throws std::length_error when the value exceeds the supported generation-table limit.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t value) {
        if (value > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic frontier table exceeds its 32-bit coordinate limit"};
        return static_cast<std::uint32_t>(value);
    }

    /// Verifies that appending a byte range stays inside compact 32-bit text coordinates.
    /// @param base Current end of the text arena.
    /// @param count Number of bytes to append.
    /// @return No value when the resulting end is representable.
    /// @errors Throws std::length_error when the range exceeds the table coordinate limit.
    static void ensure_count(std::uint32_t base, std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Semantic frontier text exceeds its 32-bit coordinate limit"};
    }

    /// Returns one checked UTF-8 subrange from the shared arena.
    /// @param offset Start byte of the range.
    /// @param size Number of bytes in the range.
    /// @return View into table-owned text.
    /// @errors Throws std::logic_error for a corrupt range.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_bytes_.size() || size > text_bytes_.size() - offset)
            throw std::logic_error{"Semantic frontier row has an invalid text range"};
        if (text_bytes_.is_paged_backed())
            throw std::logic_error{"A page-backed frontier text range requires owning access through get()"};
        if (size == 0U)
            return {};
        return {text_bytes_.data() + offset, size};
    }

    /// Copies one bounded UTF-8 range without retaining references into an evictable text page.
    /// @param offset Start byte of the text range.
    /// @param size Number of bytes in the range.
    /// @return Owning string containing exactly the selected bytes.
    /// @errors Throws std::runtime_error when a page read fails and std::logic_error for corrupt coordinates.
    [[nodiscard]] std::string copy_text_range(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_bytes_.size() || size > text_bytes_.size() - offset)
            throw std::logic_error{"Semantic frontier row has an invalid text range"};
        if (size == 0U)
            return {};
        auto bytes = text_bytes_.read_range(offset, size);
        if (!bytes)
            throw std::runtime_error{"A page-backed semantic frontier text range could not be read: " +
                                     bytes.error().message};
        return {bytes->begin(), bytes->end()};
    }

    /// Validates explicit markers, bit-range ordering, and text coordinates before exposing one row.
    /// @param row Fixed row selected by the caller.
    /// @return No value when the row is internally consistent.
    /// @errors Throws std::logic_error when any persisted coordinate is malformed.
    void validate_row(const SemanticFrontierRow& row) const {
        if (row.has_occurrence > 1U || row.has_object_group > 1U || row.has_bit_range > 1U ||
            (row.has_bit_range != 0U && row.bit_range_begin >= row.bit_range_end))
            throw std::logic_error{"Semantic frontier row has invalid optional markers or bit range"};
        if (row.reason_offset > text_bytes_.size() || row.reason_size > text_bytes_.size() - row.reason_offset ||
            row.explanation_offset > text_bytes_.size() ||
            row.explanation_size > text_bytes_.size() - row.explanation_offset)
            throw std::logic_error{"Semantic frontier row has an invalid text range"};
    }

    /// Encodes one owning frontier into fixed row coordinates and shared text.
    /// @param frontier Source evidence to encode without altering its generation-local handles.
    /// @return No value; text is appended before the corresponding row is published.
    /// @errors Throws std::length_error when the row or text arena exceeds compact coordinates.
    void append(const SemanticFrontier& frontier) {
        const auto reason = std::string_view{frontier.reason};
        const auto explanation = std::string_view{frontier.explanation};
        if (reason.size() > std::numeric_limits<std::size_t>::max() - explanation.size())
            throw std::length_error{"Semantic frontier text exceeds host size limits"};
        const auto total_text = reason.size() + explanation.size();
        const auto text_base = checked_count(text_bytes_.size());
        ensure_count(text_base, total_text);
        rows_.reserve_for_append(1U);
        text_bytes_.reserve_for_append(total_text);
        SemanticFrontierRow row;
        row.reason_offset = text_base;
        row.reason_size = checked_count(reason.size());
        row.explanation_offset = text_base + row.reason_size;
        row.explanation_size = checked_count(explanation.size());
        row.occurrence = frontier.occurrence.value_or(0U);
        row.object_group = frontier.object_group.value_or(0U);
        row.context_id = frontier.context_id;
        if (frontier.bit_range) {
            row.bit_range_begin = frontier.bit_range->begin_bit;
            row.bit_range_end = frontier.bit_range->end_bit;
        }
        row.has_occurrence = static_cast<std::uint8_t>(frontier.occurrence.has_value());
        row.has_object_group = static_cast<std::uint8_t>(frontier.object_group.has_value());
        row.has_bit_range = static_cast<std::uint8_t>(frontier.bit_range.has_value());
        text_bytes_.append_range(reason.begin(), reason.end());
        text_bytes_.append_range(explanation.begin(), explanation.end());
        rows_.push_back(row);
    }

    /// Canonical fixed-width frontier facts with generation-local occurrence/group handles.
    SemanticRowTable<SemanticFrontierRow> rows_;
    /// Flat UTF-8 payload shared by every reason and explanation in this table.
    SemanticRowTable<char> text_bytes_;
};

/// Records one bounded machine-image read used while evaluating an indirect target expression.
struct SemanticMachineDataReadFact final {
    /// LOAD operation occurrence whose raw P-code requested this address.
    std::uint32_t load_occurrence{};
    /// Address range requested from the revision-pinned Global DFG image.
    Address address;
    /// Requested width in bytes; static pointer evaluation is bounded to eight bytes.
    std::uint32_t width_bytes{};
    /// Exact mapped bytes returned by Global DFG, excluding unmapped gaps.
    std::uint32_t mapped_byte_count{};
    /// True only when every mapped byte came from an image region marked read-only.
    bool read_only{};
    /// True if any mapped byte came from an executable region.
    bool executable{};
    /// Relocation formula overlapping this access, when one was present.
    std::optional<GlobalDfgRelocationKind> relocation_kind;
    /// Interpretation selected for this individual read.
    SemanticMachineDataReadResolution resolution{SemanticMachineDataReadResolution::unresolved};
    /// Stable digest of the exact returned bytes, chunk map, permissions, byte order, and relocations; absent if the
    /// revision-pinned read failed before returning a result. The raw machine bytes are deliberately not retained.
    std::optional<std::string> image_content_id;

    /// Compares the exact digest-only image observation without retaining raw bytes.
    friend bool operator==(const SemanticMachineDataReadFact&, const SemanticMachineDataReadFact&) = default;
};

/// Fixed row for one static-image read; named-space and digest bytes are stored in one shared text arena.
/// @invariants Every text range is contained in the table-owned arena, and relocation presence is explicit so an
///             absent relocation can never be confused with enum value zero.
export struct SemanticMachineDataReadFactRow final {
    /// LOAD operation occurrence whose P-code requested the image address.
    std::uint32_t load_occurrence{};
    /// First byte of the address-space name in the shared text arena.
    std::uint32_t address_space_offset{};
    /// Number of bytes in the address-space name.
    std::uint32_t address_space_size{};
    /// Numeric address within the named space.
    std::uint64_t address_offset{};
    /// Requested width of the static-image read.
    std::uint32_t width_bytes{};
    /// Number of requested bytes returned from mapped regions.
    std::uint32_t mapped_byte_count{};
    /// First byte of the optional image content digest in the shared text arena.
    std::uint32_t image_content_offset{};
    /// Number of digest bytes, or zero when the read did not produce a digest.
    std::uint32_t image_content_size{};
    /// Relocation enum value; interpreted only when `has_relocation` is one.
    GlobalDfgRelocationKind relocation_kind{GlobalDfgRelocationKind::absolute};
    /// Resolution selected for the observed image read.
    SemanticMachineDataReadResolution resolution{SemanticMachineDataReadResolution::unresolved};
    /// One when every returned byte was read-only, otherwise zero.
    std::uint8_t read_only{};
    /// One when any returned byte was executable, otherwise zero.
    std::uint8_t executable{};
    /// One when `relocation_kind` is a present observation, otherwise zero.
    std::uint8_t has_relocation{};
    /// One when the content digest is present, otherwise zero.
    std::uint8_t has_image_content{};

    /// Compares every fixed coordinate and presence marker.
    friend bool operator==(const SemanticMachineDataReadFactRow&,
                           const SemanticMachineDataReadFactRow&) = default;
};
static_assert(std::is_trivially_copyable_v<SemanticMachineDataReadFactRow>);

/// Owns only the selected address-space and digest strings when machine-read text comes from evictable pages.
/// @invariants Text vectors remain immutable after publication so the associated string views stay valid.
struct SemanticMachineDataReadFactViewPayload final {
    /// Selected address-space label bytes for one machine-image read.
    std::vector<char> address_space_text;
    /// Selected digest bytes for one machine-image read.
    std::vector<char> image_content_text;
};

/// Non-owning access to one machine-image read row and its shared strings.
/// The view keeps durable fact scans allocation-free while callers can explicitly request an owning value.
export struct SemanticMachineDataReadFactView final {
    /// LOAD operation occurrence whose P-code requested the image address.
    std::uint32_t load_occurrence{};
    /// Address-space name stored in the owning fact table's shared text arena.
    std::string_view address_space;
    /// Numeric address within `address_space`.
    std::uint64_t address_offset{};
    /// Requested width of the static-image read.
    std::uint32_t width_bytes{};
    /// Number of requested bytes returned from mapped regions.
    std::uint32_t mapped_byte_count{};
    /// Whether every represented byte came from a read-only mapping.
    bool read_only{};
    /// Whether any represented byte came from an executable mapping.
    bool executable{};
    /// Relocation formula observed for this address, when present.
    std::optional<GlobalDfgRelocationKind> relocation_kind;
    /// Interpretation selected for the exact image read.
    SemanticMachineDataReadResolution resolution{SemanticMachineDataReadResolution::unresolved};
    /// Digest of exact returned bytes and metadata; empty when absent.
    std::string_view image_content_id;
    /// Distinguishes an absent digest from a present empty digest.
    bool has_image_content{};
    /// Keeps selected strings alive when the source text segment is page-backed and evictable.
    std::shared_ptr<const void> payload_owner;

    /// Materializes a public owning fact for a query or API boundary.
    /// @return Fact whose address-space and digest text are independent of the source table lifetime.
    [[nodiscard]] SemanticMachineDataReadFact to_value() const {
        SemanticMachineDataReadFact fact;
        fact.load_occurrence = load_occurrence;
        fact.address = recode::core::Address{recode::core::AddressSpaceId{std::string{address_space}},
                                             address_offset};
        fact.width_bytes = width_bytes;
        fact.mapped_byte_count = mapped_byte_count;
        fact.read_only = read_only;
        fact.executable = executable;
        fact.relocation_kind = relocation_kind;
        fact.resolution = resolution;
        if (has_image_content)
            fact.image_content_id = std::string{image_content_id};
        return fact;
    }
};

/// Owns one decoded machine-data read value while retaining the compact address and digest text ranges.
export class SemanticMachineDataReadFactTable final {
public:
    /// Owning fact type exposed at compatibility and query boundaries.
    using value_type = SemanticMachineDataReadFact;

    /// Input cursor materializing one fact so mapped strings never escape their table generation.
    class const_iterator final {
    public:
        /// Value produced by cursor dereference.
        using value_type = SemanticMachineDataReadFact;
        /// Signed cursor displacement type.
        using difference_type = std::ptrdiff_t;
        /// Cursor yields one owned cache row at a time.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy iterator category matching its input-only lifetime contract.
        using iterator_category = std::input_iterator_tag;
        /// Reference to the current cursor-owned materialized row.
        using reference = const value_type&;
        /// Pointer to the current cursor-owned materialized row.
        using pointer = const value_type*;

        /// Creates an unbound end-compatible cursor.
        const_iterator() = default;

        /// Binds a cursor to one dense fact coordinate.
        /// @param table Immutable table that owns row and text segments.
        /// @param index Dense fact index, including the one-past-end position.
        const_iterator(const SemanticMachineDataReadFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the addressed fact once for this cursor position.
        /// @return Current fact; its strings remain owned by this cursor until advancement.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer access to the current cursor-owned fact.
        /// @return Pointer valid until the cursor advances or is dereferenced after advancement.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense fact and releases the old materialized row.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept {
            ++index_;
            cached_valid_ = false;
            return *this;
        }

        /// Copies and advances to the next fact.
        /// @return Cursor position before advancement.
        const_iterator operator++(int) noexcept {
            auto prior = *this;
            ++*this;
            return prior;
        }

        /// Compares table identity and dense row position.
        /// @param left First cursor.
        /// @param right Second cursor.
        /// @return True when both cursors denote the same table row or end position.
        friend bool operator==(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Parent table retaining the fixed rows and text ranges.
        const SemanticMachineDataReadFactTable* table_{};
        /// Dense row position within the parent table.
        std::size_t index_{};
        /// Cursor-owned decoded value keeping both strings valid through the current iteration step.
        mutable value_type cached_row_;
        /// Indicates whether `cached_row_` corresponds to `index_`.
        mutable bool cached_valid_{};
    };

    /// Creates an empty table ready for machine-image read observations.
    SemanticMachineDataReadFactTable() = default;

    /// Returns the number of machine-data read facts.
    /// @return Dense row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether the table contains no facts.
    /// @return True when no fixed rows are present.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether fixed rows and all nonempty text are externally backed.
    /// @return True when no row or text payload remains in ordinary vectors.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Reports whether every nonempty descriptor and text segment uses bounded page backing.
    /// @return True when all present machine-read rows and strings are backed by the shared page store.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return (rows_.empty() || rows_.is_paged_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_paged_backed()) && is_backed();
    }

    /// Returns exact fixed-row and shared-text bytes held by the spill mapping.
    /// @return Backed payload bytes, excluding mapping headers and alignment.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        const auto row_bytes = static_cast<std::uint64_t>(rows_.backed_bytes());
        const auto text_bytes = static_cast<std::uint64_t>(text_bytes_.backed_bytes());
        return text_bytes > std::numeric_limits<std::uint64_t>::max() - row_bytes
                   ? std::numeric_limits<std::uint64_t>::max()
                   : row_bytes + text_bytes;
    }

    /// Returns ordinary vector capacity across fixed rows and text bytes.
    /// @return Resident payload capacity, excluding vector and allocator metadata.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        constexpr auto max = std::numeric_limits<std::uint64_t>::max();
        if (rows_.capacity() > max / sizeof(SemanticMachineDataReadFactRow))
            return max;
        const auto row_bytes = static_cast<std::uint64_t>(rows_.capacity()) * sizeof(SemanticMachineDataReadFactRow);
        const auto text_bytes = static_cast<std::uint64_t>(text_bytes_.capacity());
        return text_bytes > max - row_bytes ? max : row_bytes + text_bytes;
    }

    /// Returns a checked view without allocating mapped text; paged text copies only this row's two strings.
    /// @param index Dense fact row index.
    /// @return Contiguous strings borrowed from this generation or page-safe selected copies.
    /// @errors Throws `std::out_of_range` for a missing fact, `std::runtime_error` for a page-provider failure, and
    ///         `std::logic_error` for malformed row or text coordinates.
    [[nodiscard]] SemanticMachineDataReadFactView view(std::size_t index) const;

    /// Reads the frequently indexed LOAD occurrence without decoding address or digest strings.
    /// @param index Dense fact row index.
    /// @return Occurrence handle associated with the image-read fact.
    /// @errors Throws `std::out_of_range` when the row index is absent and `std::runtime_error` on page-provider failure.
    [[nodiscard]] std::uint32_t load_occurrence_at(std::size_t index) const { return read_row(index).load_occurrence; }

    /// Returns one independently owned fact reconstructed from fixed row and text ranges.
    /// @param index Dense fact row index.
    /// @return Owning fact with the original address space and optional image digest.
    /// @errors Throws `std::out_of_range` for a missing fact, `std::runtime_error` for a page-provider failure, and
    ///         `std::logic_error` for malformed row or text coordinates.
    [[nodiscard]] SemanticMachineDataReadFact get(std::size_t index) const {
        return view(index).to_value();
    }

    /// Reads one fact by dense index as an owning compatibility value.
    /// @param index Dense row index.
    /// @return Independent fact value with owned address-space and digest text.
    [[nodiscard]] SemanticMachineDataReadFact operator[](std::size_t index) const { return get(index); }

    /// Returns the first fact as an owning value.
    /// @return First fact.
    /// @errors Throws `std::out_of_range` when the table is empty and `std::runtime_error` for a page-provider failure.
    [[nodiscard]] SemanticMachineDataReadFact front() const { return get(0U); }

    /// Returns the final fact as an owning value.
    /// @return Final fact.
    /// @errors Throws `std::out_of_range` when the table is empty and `std::runtime_error` for a page-provider failure.
    [[nodiscard]] SemanticMachineDataReadFact back() const { return get(size() - 1U); }

    /// Returns a cursor for the first row.
    /// @return Begin cursor.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }

    /// Returns the end cursor.
    /// @return Cursor one row past the last fact.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Appends one fact by encoding repeated text into the shared table arena.
    /// @param fact Source image-read fact whose text is copied into this table.
    /// @return No value; the fact receives the next dense row index.
    /// @errors Throws `std::length_error` when row or text offsets exceed 32-bit coordinates.
    void push_back(const SemanticMachineDataReadFact& fact) { append(fact); }

    /// Appends one moved fact by encoding its text into the shared table arena.
    /// @param fact Source fact whose address and digest strings are consumed when possible.
    /// @return No value; the fact receives the next dense row index.
    /// @errors Throws `std::length_error` when row or text offsets exceed 32-bit coordinates.
    void push_back(SemanticMachineDataReadFact&& fact) { append(fact); }

    /// Appends a decoded batch and rebases its text ranges into this table.
    /// @param source Temporary batch whose facts are transferred or copied into this table.
    /// @return No value; destination rows stay before source rows.
    /// @sideeffects Clears a resident source batch after copying; a backed source remains immutable.
    void append_from(SemanticMachineDataReadFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && text_bytes_.empty()) {
            *this = std::move(source);
            return;
        }
        const auto row_base = checked_count(rows_.size());
        const auto text_base = checked_count(text_bytes_.size());
        ensure_count(row_base, source.rows_.size());
        ensure_count(text_base, source.text_bytes_.size());
        rows_.reserve_for_append(source.rows_.size());
        text_bytes_.reserve_for_append(source.text_bytes_.size());
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.address_space_offset += text_base;
            row.image_content_offset += text_base;
            rows_.push_back(row);
        }
        text_bytes_.append_range(source.text_bytes_.begin(), source.text_bytes_.end());
        if (!source.is_backed())
            source.clear();
    }

    /// Releases all rows, text payload, and any shared mapping owner.
    /// @return No value; the table becomes empty.
    void clear() noexcept {
        rows_.clear();
        text_bytes_.clear();
    }

    /// Releases empty resident row and text capacity after the last fact is removed.
    /// @return No value; nonempty tables retain their exact generation storage.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Returns resident capacity including the text payload for the spill budget calculation.
    /// @return Resident bytes retained by this table's two segments.
    [[nodiscard]] std::uint64_t capacity_bytes() const noexcept { return resident_capacity_bytes(); }

    /// Returns the fixed row segment for atomic table mapping.
    /// @return Mutable row segment, which must be mapped with the matching text segment.
    [[nodiscard]] SemanticRowTable<SemanticMachineDataReadFactRow>& row_segment() noexcept { return rows_; }

    /// Returns the shared address-space and digest byte segment for atomic table mapping.
    /// @return Mutable text segment, which must be mapped with the matching fixed rows.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

private:
    /// Reads one descriptor through the checked copy-out path required by an evictable page cache.
    /// @param index Dense machine-data read row index.
    /// @return Descriptor value that may safely be used after its page has been unpinned.
    /// @errors Throws `std::out_of_range` for a missing row and `std::runtime_error` for a page-provider failure.
    [[nodiscard]] SemanticMachineDataReadFactRow read_row(std::size_t index) const {
        if (index >= rows_.size())
            throw std::out_of_range{"Semantic machine-data read index is out of range"};
        auto result = rows_.read(index);
        if (!result)
            throw std::runtime_error{"Semantic machine-data read row could not be read: " + result.error().message};
        return *result;
    }

    /// Appends a fact after validating the compact text coordinates.
    /// @param fact Source fact to encode.
    /// @return No value; row publication occurs after its text ranges are appended.
    /// @errors Throws `std::length_error` when a compact 32-bit range cannot represent the fact.
    void append(const SemanticMachineDataReadFact& fact) {
        const auto space = std::string_view{fact.address.space.name()};
        const auto digest = fact.image_content_id ? std::string_view{*fact.image_content_id} : std::string_view{};
        if (space.size() > std::numeric_limits<std::size_t>::max() - digest.size())
            throw std::length_error{"Machine-data read text payload exceeds host size limits"};
        const auto total_text = space.size() + digest.size();
        const auto text_base = checked_count(text_bytes_.size());
        ensure_count(text_base, total_text);
        SemanticMachineDataReadFactRow row;
        row.load_occurrence = fact.load_occurrence;
        row.address_space_offset = text_base;
        row.address_space_size = checked_count(space.size());
        row.address_offset = fact.address.offset;
        row.width_bytes = fact.width_bytes;
        row.mapped_byte_count = fact.mapped_byte_count;
        row.image_content_offset = text_base + row.address_space_size;
        row.image_content_size = checked_count(digest.size());
        row.read_only = static_cast<std::uint8_t>(fact.read_only);
        row.executable = static_cast<std::uint8_t>(fact.executable);
        row.has_relocation = static_cast<std::uint8_t>(fact.relocation_kind.has_value());
        if (fact.relocation_kind)
            row.relocation_kind = *fact.relocation_kind;
        row.resolution = fact.resolution;
        row.has_image_content = static_cast<std::uint8_t>(fact.image_content_id.has_value());
        text_bytes_.reserve_for_append(total_text);
        text_bytes_.append_range(space.begin(), space.end());
        text_bytes_.append_range(digest.begin(), digest.end());
        rows_.push_back(row);
    }

    /// Checks that a fixed row uses valid enum and boolean encodings.
    /// @param row Row whose compact scalar values are read.
    /// @return No value when every scalar is valid.
    /// @errors Throws `std::logic_error` for malformed stored values.
    static void validate_row(const SemanticMachineDataReadFactRow& row) {
        if (row.read_only > 1U || row.executable > 1U || row.has_relocation > 1U || row.has_image_content > 1U ||
            (!row.has_image_content && row.image_content_size != 0U) ||
            (!row.has_relocation && row.relocation_kind != GlobalDfgRelocationKind::absolute) ||
            (row.has_relocation && std::to_underlying(row.relocation_kind) >
                                        std::to_underlying(GlobalDfgRelocationKind::unknown)) ||
            std::to_underlying(row.resolution) >
                std::to_underlying(SemanticMachineDataReadResolution::relative_to_place_relocation))
            throw std::logic_error{"Semantic machine-data read row has invalid presence markers"};
    }

    /// Reads a checked UTF-8 byte range from the shared table arena.
    /// @param offset First byte in the arena.
    /// @param count Number of bytes in the range.
    /// @return Non-owning text view valid while this table generation remains unchanged.
    /// @errors Throws `std::logic_error` when the stored range exceeds the arena.
    [[nodiscard]] std::string_view text_range(std::uint32_t offset, std::uint32_t count) const {
        if (offset > text_bytes_.size() || count > text_bytes_.size() - offset)
            throw std::logic_error{"Semantic machine-data read text range exceeds its arena"};
        return count == 0U ? std::string_view{}
                           : std::string_view{text_bytes_.data() + offset, static_cast<std::size_t>(count)};
    }

    /// Converts a host count into a checked compact 32-bit coordinate.
    /// @param count Host row or byte count.
    /// @return Exact compact coordinate.
    /// @errors Throws `std::length_error` when the value cannot be represented.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Semantic machine-data read table exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Validates that a base offset and appended payload fit in the compact coordinate domain.
    /// @param base Existing coordinate before append.
    /// @param additional Number of rows or bytes to append.
    /// @return No value when the combined coordinate is representable.
    /// @errors Throws `std::length_error` when the combined size exceeds 32-bit coordinates.
    static void ensure_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Combined machine-data read table exceeds compact 32-bit coordinates"};
    }

    /// Dense fixed-width read descriptors.
    SemanticRowTable<SemanticMachineDataReadFactRow> rows_;
    /// Deduplicatable payload arena for address-space names and image content digests.
    SemanticRowTable<char> text_bytes_;
};

/// Reads one descriptor and its text without pinning any evictable page past this call.
/// @param index Dense fact row index.
/// @return Contiguous strings borrowed from this generation or page-safe selected copies.
/// @errors Throws `std::out_of_range` for a missing fact, `std::runtime_error` for a page-provider failure, and
///         `std::logic_error` for malformed row or text coordinates.
SemanticMachineDataReadFactView SemanticMachineDataReadFactTable::view(std::size_t index) const {
    // The fixed descriptor may live in the evictable page cache, so copy it before reading the strings.
    // Paged text also needs copy-out ownership because the shared cache can reuse its frames immediately.
    const auto row = read_row(index);
    validate_row(row);
    std::shared_ptr<SemanticMachineDataReadFactViewPayload> selected_text_owner;
    std::string_view address_space;
    std::string_view image_content;
    if (text_bytes_.is_paged_backed()) {
        auto selected_address_space = text_bytes_.read_range(row.address_space_offset, row.address_space_size);
        if (!selected_address_space)
            throw std::runtime_error{"A page-backed machine-read address-space label could not be read: " +
                                     selected_address_space.error().message};
        auto selected_image_content = text_bytes_.read_range(row.image_content_offset, row.image_content_size);
        if (!selected_image_content)
            throw std::runtime_error{"A page-backed machine-read digest could not be read: " +
                                     selected_image_content.error().message};
        selected_text_owner = std::make_shared<SemanticMachineDataReadFactViewPayload>();
        selected_text_owner->address_space_text = std::move(*selected_address_space);
        selected_text_owner->image_content_text = std::move(*selected_image_content);
        address_space = selected_text_owner->address_space_text.empty()
                            ? std::string_view{}
                            : std::string_view{selected_text_owner->address_space_text.data(),
                                               selected_text_owner->address_space_text.size()};
        image_content = selected_text_owner->image_content_text.empty()
                            ? std::string_view{}
                            : std::string_view{selected_text_owner->image_content_text.data(),
                                               selected_text_owner->image_content_text.size()};
    } else {
        address_space = text_range(row.address_space_offset, row.address_space_size);
        image_content = text_range(row.image_content_offset, row.image_content_size);
    }
    SemanticMachineDataReadFactView result{
        row.load_occurrence,
        address_space,
        row.address_offset,
        row.width_bytes,
        row.mapped_byte_count,
        row.read_only != 0U,
        row.executable != 0U,
        row.has_relocation != 0U ? std::optional<GlobalDfgRelocationKind>{row.relocation_kind} : std::nullopt,
        row.resolution,
        image_content,
        row.has_image_content != 0U};
    result.payload_owner = std::move(selected_text_owner);
    return result;
}

/// Classifies one edge inside an indirect-call target's bounded local provenance route.
enum class SemanticIndirectCallFlowKind : std::uint8_t {
    /// A defining operation produces an input consumed by a later expression operation.
    ssa_dependency,
    /// A reaching STORE supplies the bytes consumed by a later LOAD.
    memory_store_to_load,
    /// The final target expression supplies the selected CALLIND operation.
    target_to_call,
};

/// Retains one durable, operation-level edge on a resolved indirect-call expression route.
struct SemanticIndirectCallFlowEdge final {
    /// Source operation occurrence that supplies the target expression or memory contents.
    std::uint32_t source_occurrence{};
    /// Destination operation occurrence consuming the source value or memory state.
    std::uint32_t destination_occurrence{};
    /// Relationship type that distinguishes ordinary value flow from memory and call-target flow.
    SemanticIndirectCallFlowKind kind{SemanticIndirectCallFlowKind::ssa_dependency};
    /// Evidence strength retained by the resolver; may edges must never render as exact dependencies.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};

    /// Compares source/destination occurrences, dependency kind, and evidence strength.
    friend bool operator==(const SemanticIndirectCallFlowEdge&, const SemanticIndirectCallFlowEdge&) = default;
};

/// Retains candidate targets and the value/image paths that contributed them to one CALLIND.
struct SemanticIndirectCallTargetFact final {
    /// CALLIND operation occurrence that consumes the evaluated target expression.
    std::uint32_t call_occurrence{};
    /// Indexes into ProgramSemanticModel::machine_data_reads in expression traversal order.
    std::vector<std::uint32_t> image_read_indexes;
    /// Bounded operation-level data and memory dependencies that explain the target expression.
    std::vector<SemanticIndirectCallFlowEdge> value_flow_edges;
    /// Function manifests whose exact entry addresses matched discovered candidate addresses.
    std::vector<std::uint32_t> candidate_function_indexes;
    /// All discovered address alternatives, including targets whose function bodies are not installed.
    std::vector<Address> candidate_entries;
    /// True unless the analyzer proves every target and effect alternative is represented.
    bool residual_unknown{true};
    /// True when each supported expression, image read, and relocation step was evaluated.
    bool expression_resolution_complete{};
};

/// Fixed directory row for one indirect-call resolution and its flat provenance ranges.
struct SemanticIndirectCallTargetFactRow final {
    /// CALLIND operation occurrence that consumes the evaluated target expression.
    std::uint32_t call_occurrence{};
    /// First machine-image read index in the shared image-read arena.
    std::uint32_t image_read_offset{};
    /// Number of machine-image read indexes associated with this call.
    std::uint32_t image_read_count{};
    /// First value-flow edge in the shared edge arena.
    std::uint32_t value_flow_offset{};
    /// Number of bounded target-expression edges associated with this call.
    std::uint32_t value_flow_count{};
    /// First matched function-manifest index in the shared candidate arena.
    std::uint32_t candidate_function_offset{};
    /// Number of matched function-manifest indexes associated with this call.
    std::uint32_t candidate_function_count{};
    /// First address alternative in the shared candidate-entry arena.
    std::uint32_t candidate_entry_offset{};
    /// Number of discovered address alternatives, including uninstalled functions.
    std::uint32_t candidate_entry_count{};
    /// True unless all target and effect alternatives are proven represented.
    std::uint8_t residual_unknown{1U};
    /// True when each supported expression, image read, and relocation step was evaluated.
    std::uint8_t expression_resolution_complete{};
};
static_assert(std::is_trivially_copyable_v<SemanticIndirectCallTargetFactRow>);

/// Stores one interned address-space name in the indirect-target text arena.
struct SemanticIndirectCallAddressSpaceRow final {
    /// Start byte of the UTF-8 address-space name.
    std::uint32_t text_offset{};
    /// Number of bytes in the address-space name.
    std::uint32_t text_size{};
};
static_assert(std::is_trivially_copyable_v<SemanticIndirectCallAddressSpaceRow>);

/// Stores one target address as a dictionary reference and a fixed-width offset.
struct SemanticIndirectCallAddressRow final {
    /// Index in the table's deduplicated address-space dictionary.
    std::uint32_t address_space_index{};
    /// Absolute address offset within the referenced address space.
    std::uint64_t offset{};
};
static_assert(std::is_trivially_copyable_v<SemanticIndirectCallAddressRow>);

/// Non-owning view over one indirect-call target fact and its bounded provenance ranges.
struct SemanticIndirectCallTargetFactView final {
    /// Owns copied ranges when one or more target segments use the evictable page cache.
    /// Copies of the view share this storage so their spans remain valid without retaining page leases.
    struct PageOwnedRanges final {
        /// Copied image-read membership for this target row.
        std::vector<std::uint32_t> image_read_indexes;
        /// Copied operation-level value-flow proof for this target row.
        std::vector<SemanticIndirectCallFlowEdge> value_flow_edges;
        /// Copied matched-function indexes for this target row.
        std::vector<std::uint32_t> candidate_function_indexes;
        /// Copied candidate address coordinates for this target row.
        std::vector<SemanticIndirectCallAddressRow> candidate_entries;
        /// Copied interned address-space descriptors used to reconstruct candidate addresses.
        std::vector<SemanticIndirectCallAddressSpaceRow> address_spaces;
        /// Copied names referenced by this target row when the shared text arena is page-backed.
        std::vector<char> address_space_text;
    };

    /// CALLIND operation occurrence that consumes the evaluated target expression.
    std::uint32_t call_occurrence{};
    /// Image reads in expression traversal order.
    std::span<const std::uint32_t> image_read_indexes;
    /// Operation-level data and memory dependencies for the target expression.
    std::span<const SemanticIndirectCallFlowEdge> value_flow_edges;
    /// Function manifests matching discovered candidate addresses.
    std::span<const std::uint32_t> candidate_function_indexes;
    /// Address alternatives, including targets without installed function bodies.
    std::span<const SemanticIndirectCallAddressRow> candidate_entries;
    /// Interned address-space names used by candidate_entries.
    std::span<const SemanticIndirectCallAddressSpaceRow> address_spaces;
    /// Shared UTF-8 storage for address-space names.
    std::string_view address_space_text;
    /// True unless every target and effect alternative is represented.
    bool residual_unknown{true};
    /// True when every supported target-expression stage was evaluated.
    bool expression_resolution_complete{};
    /// Keeps page-copied ranges alive across view copies without pinning cache frames.
    std::shared_ptr<const PageOwnedRanges> page_owned_ranges;

    /// Reads one candidate entry without materializing all other nested fact data.
    /// @param index Dense index within candidate_entries.
    /// @return Address with an owning address-space name.
    /// @errors Throws std::out_of_range for an invalid candidate index and std::logic_error for corrupt dictionary ranges.
    [[nodiscard]] Address candidate_entry_at(std::size_t index) const {
        if (index >= candidate_entries.size())
            throw std::out_of_range{"Indirect-call candidate-entry index is out of range"};
        const auto& entry = candidate_entries[index];
        if (entry.address_space_index >= address_spaces.size())
            throw std::logic_error{"Indirect-call candidate entry references a missing address space"};
        const auto& space = address_spaces[entry.address_space_index];
        if (space.text_offset > address_space_text.size() ||
            space.text_size > address_space_text.size() - space.text_offset)
            throw std::logic_error{"Indirect-call address-space dictionary range exceeds its text arena"};
        return Address{AddressSpaceId{std::string{address_space_text.substr(space.text_offset, space.text_size)}},
                       entry.offset};
    }

    /// Materializes the compatibility contract at snapshot or public query boundaries.
    /// @return Owning target fact with copied provenance ranges and candidate addresses.
    [[nodiscard]] SemanticIndirectCallTargetFact to_value() const {
        SemanticIndirectCallTargetFact result;
        result.call_occurrence = call_occurrence;
        result.image_read_indexes.assign(image_read_indexes.begin(), image_read_indexes.end());
        result.value_flow_edges.assign(value_flow_edges.begin(), value_flow_edges.end());
        result.candidate_function_indexes.assign(candidate_function_indexes.begin(), candidate_function_indexes.end());
        result.candidate_entries.reserve(candidate_entries.size());
        for (std::size_t index = 0U; index < candidate_entries.size(); ++index)
            result.candidate_entries.push_back(candidate_entry_at(index));
        result.residual_unknown = residual_unknown;
        result.expression_resolution_complete = expression_resolution_complete;
        return result;
    }
};

/// Stores indirect-call target facts as fixed rows plus flat provenance arenas and an interned address-space table.
/// The service can spill every segment into one generation mapping; public and portable snapshot boundaries retain
/// the existing owning fact shape. Interning address-space names prevents repeated address-space strings from
/// multiplying with every virtual target alternative.
/// @invariants Every fixed row range is contained in its corresponding arena, every candidate entry names an interned
///             address space, and returned views expire after table mutation or destruction.
class SemanticIndirectCallTargetFactTable final {
public:
    /// Owning compatibility value yielded by the input cursor and public accessors.
    using value_type = SemanticIndirectCallTargetFact;

    /// Input cursor that materializes one target fact at a time from compact immutable segments.
    class const_iterator final {
    public:
        /// Value exposed by this cursor.
        using value_type = SemanticIndirectCallTargetFact;
        /// Signed cursor displacement type.
        using difference_type = std::ptrdiff_t;
        /// Dereference caches one compatibility fact until the cursor advances.
        using iterator_concept = std::input_iterator_tag;
        /// Legacy category reflects the input-only cache lifetime.
        using iterator_category = std::input_iterator_tag;
        /// Reference to the cursor-owned materialized target fact.
        using reference = const value_type&;
        /// Pointer to the cursor-owned materialized target fact.
        using pointer = const value_type*;

        /// Creates an unbound cursor required by standard input-range algorithms.
        const_iterator() = default;

        /// Binds a cursor to a dense target-fact position.
        /// @param table Immutable table containing the target rows and all payload arenas.
        /// @param index Dense row position, including the one-past-end position.
        const_iterator(const SemanticIndirectCallTargetFactTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}

        /// Materializes the current target fact only when requested by the client.
        /// @return Cursor-owned fact whose nested values remain valid until advancement.
        reference operator*() const {
            if (!cached_valid_) {
                cached_row_ = table_->get(index_);
                cached_valid_ = true;
            }
            return cached_row_;
        }

        /// Provides pointer-style access to the cursor's current fact.
        /// @return Pointer valid until this cursor advances.
        pointer operator->() const { return &operator*(); }

        /// Advances to the next dense target fact and invalidates the cached owner.
        /// @return This cursor after advancement.
        const_iterator& operator++() noexcept {
            ++index_;
            cached_valid_ = false;
            return *this;
        }

        /// Copies the current cursor and advances this cursor.
        /// @return Cursor positioned at the prior row.
        const_iterator operator++(int) noexcept {
            auto prior = *this;
            ++*this;
            return prior;
        }

        /// Compares the owning table and dense row position.
        /// @param left First cursor.
        /// @param right Second cursor.
        /// @return True when both cursors identify the same row or end position.
        friend bool operator==(const_iterator left, const_iterator right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Table whose compact rows and arenas define this cursor's generation lifetime.
        const SemanticIndirectCallTargetFactTable* table_{};
        /// Current dense target row.
        std::size_t index_{};
        /// One-row compatibility cache that avoids materializing an entire scan at once.
        mutable value_type cached_row_;
        /// Indicates whether cached_row_ represents index_.
        mutable bool cached_valid_{};
    };

    /// Creates an empty target table ready for canonical fact construction.
    SemanticIndirectCallTargetFactTable() = default;

    /// Returns the number of published indirect-call target facts.
    /// @return Dense fact row count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports whether no target facts have been published.
    /// @return True when the fixed row segment is empty.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether every nonempty fixed and payload segment uses immutable external backing.
    /// @return True when no target fact data remains in ordinary resident vectors.
    [[nodiscard]] bool is_backed() const noexcept {
        return rows_.is_backed() && (image_reads_.empty() || image_reads_.is_backed()) &&
               (value_flow_edges_.empty() || value_flow_edges_.is_backed()) &&
               (candidate_functions_.empty() || candidate_functions_.is_backed()) &&
               (candidate_entries_.empty() || candidate_entries_.is_backed()) &&
               (address_spaces_.empty() || address_spaces_.is_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Returns exact bytes supplied by external backing across every fixed and payload segment.
    /// @return Backed target rows, provenance, dictionary, and text bytes.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept { return sum_segment_bytes(true); }

    /// Returns resident row and arena capacity used by shared spill accounting.
    /// @return Resident bytes excluding allocator metadata and external mappings.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept { return sum_segment_bytes(false); }

    /// Returns resident capacity for shared model-table spill accounting.
    /// @return Resident target-table bytes.
    [[nodiscard]] std::uint64_t capacity_bytes() const noexcept { return resident_capacity_bytes(); }

    /// Returns a fixed row and checked spans over its provenance ranges.
    /// @param index Dense target-fact row index.
    /// @return View whose spans reference this generation or shared copies owned by the view when rows are paged.
    /// @errors Throws std::out_of_range for a missing row, std::runtime_error for a page-provider failure, and
    ///         std::logic_error for corrupt payload ranges or dictionary entries.
    [[nodiscard]] SemanticIndirectCallTargetFactView view(std::size_t index) const {
        const auto row = read_row(index);
        validate_row_ranges(row);
        SemanticIndirectCallTargetFactView result{
            row.call_occurrence, {}, {}, {}, {}, {},
            (text_bytes_.empty() || text_bytes_.is_paged_backed())
                ? std::string_view{} : std::string_view{text_bytes_.data(), text_bytes_.size()},
            row.residual_unknown != 0U, row.expression_resolution_complete != 0U, {}};
        const bool page_backed = rows_.is_paged_backed() || image_reads_.is_paged_backed() ||
            value_flow_edges_.is_paged_backed() || candidate_functions_.is_paged_backed() ||
            candidate_entries_.is_paged_backed() || address_spaces_.is_paged_backed() ||
            text_bytes_.is_paged_backed();
        if (page_backed) {
            auto owned = std::make_shared<SemanticIndirectCallTargetFactView::PageOwnedRanges>();
            if (image_reads_.is_paged_backed())
                owned->image_read_indexes = read_range(image_reads_, row.image_read_offset, row.image_read_count,
                                                       "indirect-call image-read indexes");
            if (value_flow_edges_.is_paged_backed())
                owned->value_flow_edges = read_range(value_flow_edges_, row.value_flow_offset, row.value_flow_count,
                                                     "indirect-call value-flow proof");
            if (candidate_functions_.is_paged_backed())
                owned->candidate_function_indexes = read_range(
                    candidate_functions_, row.candidate_function_offset, row.candidate_function_count,
                    "indirect-call candidate functions");
            const bool candidate_dictionary_is_paged = address_spaces_.is_paged_backed() ||
                text_bytes_.is_paged_backed();
            if (candidate_entries_.is_paged_backed() || candidate_dictionary_is_paged)
                owned->candidate_entries = read_range(candidate_entries_, row.candidate_entry_offset,
                                                      row.candidate_entry_count,
                                                      "indirect-call candidate addresses");
            if (candidate_dictionary_is_paged) {
                // Keep only dictionary entries referenced by this CALLIND fact. Copy and rebase their names into
                // view-owned text so neither the dictionary nor an evictable text-page lease escapes this read.
                std::vector<std::uint32_t> referenced_address_spaces;
                referenced_address_spaces.reserve(owned->candidate_entries.size());
                for (const auto& entry : owned->candidate_entries)
                    referenced_address_spaces.push_back(entry.address_space_index);
                std::sort(referenced_address_spaces.begin(), referenced_address_spaces.end());
                referenced_address_spaces.erase(
                    std::unique(referenced_address_spaces.begin(), referenced_address_spaces.end()),
                    referenced_address_spaces.end());
                owned->address_spaces.reserve(referenced_address_spaces.size());
                for (const auto address_space_index : referenced_address_spaces) {
                    if (address_space_index >= address_spaces_.size())
                        throw std::logic_error{"Indirect-call candidate entry references a missing address space"};
                    auto source_space = address_spaces_.read(address_space_index);
                    if (!source_space)
                        throw std::runtime_error{"Indirect-call address-space descriptor could not be read: " +
                                                 source_space.error().message};
                    if (source_space->text_offset > text_bytes_.size() ||
                        source_space->text_size > text_bytes_.size() - source_space->text_offset)
                        throw std::logic_error{"Indirect-call address-space name exceeds its text arena"};
                    auto name = read_range(text_bytes_, source_space->text_offset, source_space->text_size,
                                           "indirect-call address-space text");
                    const auto local_text_offset = checked_count(owned->address_space_text.size());
                    source_space->text_offset = local_text_offset;
                    owned->address_spaces.push_back(*source_space);
                    owned->address_space_text.insert(owned->address_space_text.end(), name.begin(), name.end());
                }
                for (auto& entry : owned->candidate_entries) {
                    const auto found = std::lower_bound(referenced_address_spaces.begin(),
                                                        referenced_address_spaces.end(),
                                                        entry.address_space_index);
                    if (found == referenced_address_spaces.end() || *found != entry.address_space_index)
                        throw std::logic_error{"Indirect-call candidate dictionary rebasing lost a referenced space"};
                    entry.address_space_index = checked_count(static_cast<std::size_t>(
                        std::distance(referenced_address_spaces.begin(), found)));
                }
                result.address_space_text = owned->address_space_text.empty()
                    ? std::string_view{}
                    : std::string_view{owned->address_space_text.data(), owned->address_space_text.size()};
            }
            result.page_owned_ranges = owned;
            result.image_read_indexes = image_reads_.is_paged_backed()
                ? std::span<const std::uint32_t>{owned->image_read_indexes}
                : arena_range(image_reads_, row.image_read_offset, row.image_read_count);
            result.value_flow_edges = value_flow_edges_.is_paged_backed()
                ? std::span<const SemanticIndirectCallFlowEdge>{owned->value_flow_edges}
                : arena_range(value_flow_edges_, row.value_flow_offset, row.value_flow_count);
            result.candidate_function_indexes = candidate_functions_.is_paged_backed()
                ? std::span<const std::uint32_t>{owned->candidate_function_indexes}
                : arena_range(candidate_functions_, row.candidate_function_offset, row.candidate_function_count);
            result.candidate_entries = candidate_entries_.is_paged_backed()
                ? std::span<const SemanticIndirectCallAddressRow>{owned->candidate_entries}
                : arena_range(candidate_entries_, row.candidate_entry_offset, row.candidate_entry_count);
            result.address_spaces = candidate_dictionary_is_paged
                ? std::span<const SemanticIndirectCallAddressSpaceRow>{owned->address_spaces}
                : resident_address_spaces();
        } else {
            result.image_read_indexes = arena_range(image_reads_, row.image_read_offset, row.image_read_count);
            result.value_flow_edges = arena_range(value_flow_edges_, row.value_flow_offset, row.value_flow_count);
            result.candidate_function_indexes = arena_range(candidate_functions_, row.candidate_function_offset,
                                                             row.candidate_function_count);
            result.candidate_entries = arena_range(candidate_entries_, row.candidate_entry_offset,
                                                    row.candidate_entry_count);
            result.address_spaces = resident_address_spaces();
        }
        validate_row_payload(result);
        return result;
    }

    /// Reads the occurrence key without materializing any nested provenance.
    /// @param index Dense target-fact row index.
    /// @return CALLIND operation occurrence.
    [[nodiscard]] std::uint32_t call_occurrence_at(std::size_t index) const { return read_row(index).call_occurrence; }

    /// Reads an owning compatibility fact by dense row index.
    /// @param index Dense target-fact row index.
    /// @return Independent fact with all nested candidate and provenance arrays.
    [[nodiscard]] SemanticIndirectCallTargetFact get(std::size_t index) const { return view(index).to_value(); }

    /// Reads one target fact using vector-compatible indexed access.
    /// @param index Dense target-fact row index.
    /// @return Independent compatibility fact.
    [[nodiscard]] SemanticIndirectCallTargetFact operator[](std::size_t index) const { return get(index); }

    /// Reads the first target fact as an owning compatibility value.
    /// @return First target fact.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticIndirectCallTargetFact front() const { return get(0U); }

    /// Reads the final target fact as an owning compatibility value.
    /// @return Last target fact.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] SemanticIndirectCallTargetFact back() const { return get(size() - 1U); }

    /// Returns an input cursor for the first target fact.
    /// @return Begin cursor.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }

    /// Returns the one-past-end target-fact cursor.
    /// @return End cursor.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Appends one target fact while flattening its nested ranges and interning address-space names.
    /// @param fact Owning target fact to encode.
    /// @return No value; the fact receives the next stable dense index.
    /// @errors Throws std::length_error when compact 32-bit row coordinates overflow.
    void push_back(const SemanticIndirectCallTargetFact& fact) { append(fact); }

    /// Appends a moved target fact while flattening its nested ranges and interning address-space names.
    /// @param fact Owning target fact whose nested storage may be consumed by the caller afterward.
    /// @return No value; the fact receives the next stable dense index.
    /// @errors Throws std::length_error when compact 32-bit row coordinates overflow.
    void push_back(SemanticIndirectCallTargetFact&& fact) { append(std::move(fact)); }

    /// Appends a decoded batch while rebasing ranges and merging interned address-space dictionaries.
    /// @param source Decoded batch whose rows follow the destination's existing rows.
    /// @return No value; source storage is transferred when the destination is empty.
    /// @sideeffects Clears a resident source after copying; an externally backed source remains immutable.
    void append_from(SemanticIndirectCallTargetFactTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty()) {
            *this = std::move(source);
            return;
        }
        const auto image_base = checked_count(image_reads_.size());
        const auto edge_base = checked_count(value_flow_edges_.size());
        const auto function_base = checked_count(candidate_functions_.size());
        const auto entry_base = checked_count(candidate_entries_.size());
        ensure_count(checked_count(rows_.size()), source.rows_.size());
        ensure_count(image_base, source.image_reads_.size());
        ensure_count(edge_base, source.value_flow_edges_.size());
        ensure_count(function_base, source.candidate_functions_.size());
        ensure_count(entry_base, source.candidate_entries_.size());
        std::vector<std::uint32_t> address_space_remap(source.address_spaces_.size());
        for (std::size_t index = 0U; index < source.address_spaces_.size(); ++index)
            address_space_remap[index] = intern_address_space(source.address_space_name(index));
        rows_.reserve_for_append(source.rows_.size());
        image_reads_.append_range(source.image_reads_.begin(), source.image_reads_.end());
        value_flow_edges_.append_range(source.value_flow_edges_.begin(), source.value_flow_edges_.end());
        candidate_functions_.append_range(source.candidate_functions_.begin(), source.candidate_functions_.end());
        for (const auto& entry : source.candidate_entries_) {
            if (entry.address_space_index >= address_space_remap.size())
                throw std::logic_error{"Decoded indirect-call entry references a missing address space"};
            candidate_entries_.push_back(SemanticIndirectCallAddressRow{
                address_space_remap[entry.address_space_index], entry.offset});
        }
        for (const auto& source_row : source.rows_) {
            auto row = source_row;
            row.image_read_offset += image_base;
            row.value_flow_offset += edge_base;
            row.candidate_function_offset += function_base;
            row.candidate_entry_offset += entry_base;
            rows_.push_back(row);
        }
        if (!source.is_backed())
            source.clear();
    }

    /// Clears all rows, payload arenas, dictionary entries, and backing owners.
    /// @return No value; the table becomes empty and ready for reuse.
    void clear() noexcept {
        rows_.clear();
        image_reads_.clear();
        value_flow_edges_.clear();
        candidate_functions_.clear();
        candidate_entries_.clear();
        address_spaces_.clear();
        text_bytes_.clear();
    }

    /// Releases capacity from empty resident segments without disturbing nonempty generation data.
    /// @return No value; empty row and payload vectors release their allocations.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        image_reads_.release_empty_resident_capacity();
        value_flow_edges_.release_empty_resident_capacity();
        candidate_functions_.release_empty_resident_capacity();
        candidate_entries_.release_empty_resident_capacity();
        address_spaces_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Exposes fixed directory rows for one atomic shared spill mapping.
    /// @return Mutable target-row segment.
    [[nodiscard]] SemanticRowTable<SemanticIndirectCallTargetFactRow>& row_segment() noexcept { return rows_; }

    /// Exposes flat machine-image read indexes for one atomic shared spill mapping.
    /// @return Mutable image-read index segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& image_read_index_segment() noexcept { return image_reads_; }

    /// Exposes bounded target-expression edges for one atomic shared spill mapping.
    /// @return Mutable value-flow edge segment.
    [[nodiscard]] SemanticRowTable<SemanticIndirectCallFlowEdge>& value_flow_edge_segment() noexcept {
        return value_flow_edges_;
    }

    /// Exposes matched function indexes for one atomic shared spill mapping.
    /// @return Mutable candidate-function segment.
    [[nodiscard]] SemanticRowTable<std::uint32_t>& candidate_function_segment() noexcept {
        return candidate_functions_;
    }

    /// Exposes candidate address offsets and dictionary handles for one atomic shared spill mapping.
    /// @return Mutable candidate-entry segment.
    [[nodiscard]] SemanticRowTable<SemanticIndirectCallAddressRow>& candidate_entry_segment() noexcept {
        return candidate_entries_;
    }

    /// Exposes candidate address rows for immutable backing and resource inspection.
    /// @return Const candidate-entry segment.
    [[nodiscard]] const SemanticRowTable<SemanticIndirectCallAddressRow>& candidate_entry_segment() const noexcept {
        return candidate_entries_;
    }

    /// Exposes the interned address-space dictionary for one atomic shared spill mapping.
    /// @return Mutable address-space row segment.
    [[nodiscard]] SemanticRowTable<SemanticIndirectCallAddressSpaceRow>& address_space_segment() noexcept {
        return address_spaces_;
    }

    /// Exposes deduplicated address-space names for one atomic shared spill mapping.
    /// @return Mutable UTF-8 byte segment.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

private:
    /// Reads one fixed target row without allowing an evictable frame reference to escape.
    /// @param index Dense target-fact row index.
    /// @return Checked row value used to select the provenance ranges.
    /// @errors Throws std::out_of_range for a missing row and std::runtime_error for a page-provider failure.
    [[nodiscard]] SemanticIndirectCallTargetFactRow read_row(std::size_t index) const {
        if (index >= rows_.size())
            throw std::out_of_range{"Indirect-call target row index is out of range"};
        auto row = rows_.read(index);
        if (!row)
            throw std::runtime_error{"Indirect-call target row could not be read: " + row.error().message};
        return *row;
    }

    /// Copies one compact range from an evictable page-backed arena.
    /// @tparam Row Arena row type.
    /// @param table Arena whose range is requested.
    /// @param offset First row in the requested range.
    /// @param count Number of rows in the requested range.
    /// @param label Bounded diagnostic name for the affected payload segment.
    /// @return Owning row vector safe after page-cache leases have been released.
    /// @errors Throws std::runtime_error when the page provider cannot read the requested payload.
    template <typename Row>
    [[nodiscard]] static std::vector<Row> read_range(const SemanticRowTable<Row>& table,
                                                      std::uint32_t offset, std::uint32_t count,
                                                      std::string_view label) {
        auto rows = table.read_range(offset, count);
        if (!rows)
            throw std::runtime_error{"Cannot read " + std::string{label} + ": " + rows.error().message};
        return std::move(*rows);
    }

    /// Returns the full resident address-space dictionary without allocating a second copy.
    /// @return Empty span for an empty dictionary or the stable primary-mapped rows.
    [[nodiscard]] std::span<const SemanticIndirectCallAddressSpaceRow> resident_address_spaces() const noexcept {
        return address_spaces_.empty()
            ? std::span<const SemanticIndirectCallAddressSpaceRow>{}
            : std::span<const SemanticIndirectCallAddressSpaceRow>{address_spaces_.data(), address_spaces_.size()};
    }

    /// Checks a stored range without touching row data, including for paged arenas.
    /// @tparam Row Arena row type.
    /// @param table Arena defining the range extent.
    /// @param offset First row in the range.
    /// @param count Number of rows in the range.
    /// @return True when the complete half-open interval is contained in the arena.
    template <typename Row>
    [[nodiscard]] static bool range_fits(const SemanticRowTable<Row>& table,
                                          std::uint32_t offset, std::uint32_t count) noexcept {
        return offset <= table.size() && count <= table.size() - offset;
    }

    /// Validates markers and row-to-arena ranges before any payload is read.
    /// @param row Fixed target row containing the compact offsets and counts.
    /// @return No value when every range is representable by the current generation.
    /// @errors Throws std::logic_error for invalid markers or an out-of-range arena reference.
    void validate_row_ranges(const SemanticIndirectCallTargetFactRow& row) const {
        if (row.residual_unknown > 1U || row.expression_resolution_complete > 1U)
            throw std::logic_error{"Indirect-call target row has an invalid boolean marker"};
        if (!range_fits(image_reads_, row.image_read_offset, row.image_read_count) ||
            !range_fits(value_flow_edges_, row.value_flow_offset, row.value_flow_count) ||
            !range_fits(candidate_functions_, row.candidate_function_offset, row.candidate_function_count) ||
            !range_fits(candidate_entries_, row.candidate_entry_offset, row.candidate_entry_count))
            throw std::logic_error{"Indirect-call target payload range exceeds its arena"};
    }

    /// Validates copied or resident payload spans after range materialization.
    /// @param view Target view containing the resolved ranges and address dictionary.
    /// @return No value when edge categories, address indexes, and text ranges are valid.
    /// @errors Throws std::logic_error for corrupt proof edges or candidate dictionary coordinates.
    void validate_row_payload(const SemanticIndirectCallTargetFactView& view) const {
        for (const auto& edge : view.value_flow_edges) {
            if (std::to_underlying(edge.kind) > std::to_underlying(SemanticIndirectCallFlowKind::target_to_call) ||
                std::to_underlying(edge.strength) > std::to_underlying(SemanticEvidenceStrength::unknown))
                throw std::logic_error{"Indirect-call target edge has an invalid category"};
        }
        for (const auto& entry : view.candidate_entries) {
            if (entry.address_space_index >= view.address_spaces.size())
                throw std::logic_error{"Indirect-call candidate entry references a missing address space"};
            const auto& space = view.address_spaces[entry.address_space_index];
            if (space.text_offset > view.address_space_text.size() ||
                space.text_size > view.address_space_text.size() - space.text_offset)
                throw std::logic_error{"Indirect-call address-space name exceeds its text arena"};
        }
    }

    /// Returns one checked subrange of a fixed arena without forming a pointer for an empty range.
    /// @tparam Row Arena element type.
    /// @param table Flat source arena.
    /// @param offset First element in the arena.
    /// @param count Number of elements in the range.
    /// @return Read-only span over the requested range.
    /// @errors Throws std::logic_error when the range exceeds its arena.
    template <typename Row>
    [[nodiscard]] static std::span<const Row> arena_range(const SemanticRowTable<Row>& table,
                                                          std::uint32_t offset, std::uint32_t count) {
        if (offset > table.size() || count > table.size() - offset)
            throw std::logic_error{"Indirect-call target payload range exceeds its arena"};
        if (count == 0U)
            return {};
        return {table.data() + offset, count};
    }

    /// Returns one checked address-space string from the interned dictionary.
    /// @param index Dictionary index assigned when the space was first observed.
    /// @return Non-owning name view valid while this table remains unchanged.
    /// @errors Throws std::out_of_range or std::logic_error for corrupt dictionary coordinates.
    [[nodiscard]] std::string address_space_name(std::size_t index) const {
        if (index >= address_spaces_.size())
            throw std::out_of_range{"Indirect-call address-space index is out of range"};
        auto row_result = address_spaces_.read(index);
        if (!row_result)
            throw std::runtime_error{"Indirect-call address-space row could not be read: " +
                                     row_result.error().message};
        const auto row = std::move(*row_result);
        if (row.text_offset > text_bytes_.size() || row.text_size > text_bytes_.size() - row.text_offset)
            throw std::logic_error{"Indirect-call address-space name exceeds its text arena"};
        if (row.text_size == 0U)
            return {};
        if (text_bytes_.is_paged_backed()) {
            auto text = text_bytes_.read_range(row.text_offset, row.text_size);
            if (!text)
                throw std::runtime_error{"Indirect-call address-space text could not be read: " +
                                         text.error().message};
            return std::string{text->begin(), text->end()};
        }
        return std::string{text_bytes_.data() + row.text_offset, row.text_size};
    }

    /// Interns one address-space name to avoid repeating it for every target entry.
    /// @param name Address-space label from the source address.
    /// @return Stable dictionary index for this table generation.
    /// @errors Throws std::length_error when a dictionary or text coordinate exceeds 32 bits.
    std::uint32_t intern_address_space(std::string_view name) {
        for (std::size_t index = 0U; index < address_spaces_.size(); ++index) {
            if (address_space_name(index) == name)
                return checked_count(index);
        }
        const auto index = checked_count(address_spaces_.size());
        const auto offset = checked_count(text_bytes_.size());
        ensure_count(offset, name.size());
        text_bytes_.reserve_for_append(name.size());
        text_bytes_.append_range(name.begin(), name.end());
        address_spaces_.push_back(SemanticIndirectCallAddressSpaceRow{offset, checked_count(name.size())});
        return index;
    }

    /// Encodes one fact into fixed rows and flattened provenance arenas.
    /// @tparam Fact Lvalue or rvalue owning compatibility fact selected by the caller.
    /// @param fact Owning source fact whose nested arrays become canonical segments.
    /// @return No value; the row is published after its nested ranges are recorded.
    /// @errors Throws std::length_error when any compact range coordinate overflows.
    template <typename Fact>
    void append(Fact&& fact) {
        const auto row_index = checked_count(rows_.size());
        const auto image_offset = checked_count(image_reads_.size());
        const auto edge_offset = checked_count(value_flow_edges_.size());
        const auto function_offset = checked_count(candidate_functions_.size());
        const auto entry_offset = checked_count(candidate_entries_.size());
        ensure_count(image_offset, fact.image_read_indexes.size());
        ensure_count(edge_offset, fact.value_flow_edges.size());
        ensure_count(function_offset, fact.candidate_function_indexes.size());
        ensure_count(entry_offset, fact.candidate_entries.size());
        ensure_count(row_index, 1U);
        SemanticIndirectCallTargetFactRow row;
        row.call_occurrence = fact.call_occurrence;
        row.image_read_offset = image_offset;
        row.image_read_count = checked_count(fact.image_read_indexes.size());
        row.value_flow_offset = edge_offset;
        row.value_flow_count = checked_count(fact.value_flow_edges.size());
        row.candidate_function_offset = function_offset;
        row.candidate_function_count = checked_count(fact.candidate_function_indexes.size());
        row.candidate_entry_offset = entry_offset;
        row.candidate_entry_count = checked_count(fact.candidate_entries.size());
        row.residual_unknown = static_cast<std::uint8_t>(fact.residual_unknown);
        row.expression_resolution_complete = static_cast<std::uint8_t>(fact.expression_resolution_complete);
        image_reads_.reserve_for_append(fact.image_read_indexes.size());
        value_flow_edges_.reserve_for_append(fact.value_flow_edges.size());
        candidate_functions_.reserve_for_append(fact.candidate_function_indexes.size());
        candidate_entries_.reserve_for_append(fact.candidate_entries.size());
        rows_.reserve_for_append(1U);
        for (const auto& entry : fact.candidate_entries)
            candidate_entries_.push_back(SemanticIndirectCallAddressRow{
                intern_address_space(entry.space.name()), entry.offset});
        image_reads_.append_range(std::make_move_iterator(fact.image_read_indexes.begin()),
                                  std::make_move_iterator(fact.image_read_indexes.end()));
        value_flow_edges_.append_range(std::make_move_iterator(fact.value_flow_edges.begin()),
                                       std::make_move_iterator(fact.value_flow_edges.end()));
        candidate_functions_.append_range(std::make_move_iterator(fact.candidate_function_indexes.begin()),
                                           std::make_move_iterator(fact.candidate_function_indexes.end()));
        rows_.push_back(row);
    }

    /// Converts a host count into the table's checked 32-bit coordinate representation.
    /// @param count Row or byte count to encode.
    /// @return Exact compact coordinate.
    /// @errors Throws std::length_error when count exceeds the persisted row format.
    [[nodiscard]] static std::uint32_t checked_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Indirect-call target table exceeds compact 32-bit coordinates"};
        return static_cast<std::uint32_t>(count);
    }

    /// Validates that an existing offset and appended payload fit the compact coordinate format.
    /// @param base Current range end before append.
    /// @param additional Number of rows or bytes to append.
    /// @return No value when the combined range is representable.
    /// @errors Throws std::length_error when the range would overflow.
    static void ensure_count(std::uint32_t base, std::size_t additional) {
        if (additional > std::numeric_limits<std::uint32_t>::max() - base)
            throw std::length_error{"Indirect-call target payload exceeds compact 32-bit coordinates"};
    }

    /// Sums segment backing bytes or resident capacities with saturating arithmetic.
    /// @param backing True to count external bytes; false to count ordinary vector capacity.
    /// @return Saturated byte total for all fixed and variable segments.
    [[nodiscard]] std::uint64_t sum_segment_bytes(bool backing) const noexcept {
        constexpr auto maximum = std::numeric_limits<std::uint64_t>::max();
        std::uint64_t total{};
        const auto add = [&](std::uint64_t bytes) {
            total = bytes > maximum - total ? maximum : total + bytes;
        };
        const auto add_rows = [&]<typename Row>(const SemanticRowTable<Row>& table) {
            if (backing) {
                add(static_cast<std::uint64_t>(table.backed_bytes()));
            } else if (table.capacity() <= maximum / sizeof(Row)) {
                add(static_cast<std::uint64_t>(table.capacity()) * sizeof(Row));
            } else {
                add(maximum);
            }
        };
        add_rows(rows_);
        add_rows(image_reads_);
        add_rows(value_flow_edges_);
        add_rows(candidate_functions_);
        add_rows(candidate_entries_);
        add_rows(address_spaces_);
        add_rows(text_bytes_);
        return total;
    }

    /// One fixed row per CALLIND target-resolution bundle.
    SemanticRowTable<SemanticIndirectCallTargetFactRow> rows_;
    /// Flat image-read indexes retained in expression traversal order.
    SemanticRowTable<std::uint32_t> image_reads_;
    /// Flat local value-flow provenance edges.
    SemanticRowTable<SemanticIndirectCallFlowEdge> value_flow_edges_;
    /// Flat function-manifest candidates matching discovered addresses.
    SemanticRowTable<std::uint32_t> candidate_functions_;
    /// Flat candidate address offsets and dictionary handles.
    SemanticRowTable<SemanticIndirectCallAddressRow> candidate_entries_;
    /// Deduplicated address-space names used by all candidate address rows.
    SemanticRowTable<SemanticIndirectCallAddressSpaceRow> address_spaces_;
    /// Shared UTF-8 bytes for the interned address-space dictionary.
    SemanticRowTable<char> text_bytes_;
};

/// Compact posting from one source occurrence to one row in a semantic fact table.
struct SemanticOccurrencePosting final {
    /// Dense semantic occurrence owning or touching the fact.
    std::uint32_t occurrence{};
    /// Row index in the fact table selected by the posting vector.
    std::uint32_t row_index{};
};

/// Compact posting from a candidate object group to one row in an owned-field fact table.
struct SemanticGroupPosting final {
    /// Candidate owner group whose field rows are selected by this posting.
    std::uint32_t group_id{};
    /// Row index in the fact table selected by the posting vector.
    std::uint32_t row_index{};
};

/// Compact posting from one imported call context to a primary argument or return substitution relation.
struct SemanticContextRelationPosting final {
    /// Context whose typed local guard qualifies this exact boundary binding.
    std::uint32_t context_id{};
    /// Primary call_argument or call_return relation row that maps the bound values.
    std::uint32_t relation_index{};
};

/// Derived sorted postings used to answer client queries without rescanning every semantic fact.
struct SemanticModelQueryIndex final {
    /// Model generation whose authoritative fact tables produced these transient postings.
    std::string model_id;
    /// Relation rows grouped by source, destination, or boundary occurrence.
    SemanticRowTable<SemanticOccurrencePosting> relations_by_occurrence;
    /// Primary call argument and return substitutions grouped by their imported caller context.
    SemanticRowTable<SemanticContextRelationPosting> call_bindings_by_context;
    /// Field rows grouped by access operation or data-content occurrence.
    SemanticRowTable<SemanticOccurrencePosting> fields_by_occurrence;
    /// Field rows grouped by candidate owner view for bounded recursive-type graph expansion.
    SemanticRowTable<SemanticGroupPosting> fields_by_owner_group;
    /// Memory-state rows grouped by access point, reaching STORE, or stored-value occurrence.
    SemanticRowTable<SemanticOccurrencePosting> memory_state_facts_by_occurrence;
    /// Points-to memberships grouped by their pointer value and retained transfer support.
    SemanticRowTable<SemanticOccurrencePosting> points_to_facts_by_occurrence;
    /// Escape facts grouped by pointer value and optional publication/call boundary.
    SemanticRowTable<SemanticOccurrencePosting> escape_facts_by_occurrence;
    /// Type-use rows grouped by constrained occurrence.
    SemanticRowTable<SemanticOccurrencePosting> type_evidence_by_occurrence;
    /// Machine-use role rows grouped by subject, operation/boundary, and related value occurrence.
    SemanticRowTable<SemanticOccurrencePosting> use_observations_by_occurrence;
    /// Frontier rows grouped by their affected occurrence.
    SemanticRowTable<SemanticOccurrencePosting> frontiers_by_occurrence;
    /// Candidate object groups grouped by each supporting root occurrence.
    SemanticRowTable<SemanticOccurrencePosting> object_groups_by_root;
    /// Machine-image LOAD facts grouped by their source operation occurrence.
    SemanticRowTable<SemanticOccurrencePosting> machine_data_reads_by_occurrence;
    /// Indirect target facts grouped by the CALLIND operation occurrence.
    SemanticRowTable<SemanticOccurrencePosting> indirect_call_targets_by_occurrence;
    /// Optional ABI metadata facts grouped by every CALLIND that reached their address point.
    SemanticRowTable<SemanticOccurrencePosting> virtual_table_metadata_by_occurrence;
    /// Node-index rows ordered by durable function/node identity for local-ID-independent rebinding.
    SemanticRowTable<std::uint32_t> stable_node_index_rows;
    /// CFG edge-directory rows ordered by durable function/edge identity for local-ID-independent rebinding.
    SemanticRowTable<std::uint32_t> stable_cfg_edge_index_rows;
    /// Global-storage rows ordered by durable range identity for bounded lookup.
    SemanticRowTable<std::uint32_t> stable_global_storage_index_rows;
};

/// Aggregates source coverage and bounded work counters for one immutable model generation.
struct SemanticModelStatistics final {
    /// Number of function graphs included in the coherent input inventory.
    std::uint64_t functions_scanned{};
    /// Number of operations indexed from those graphs.
    std::uint64_t operations_scanned{};
    /// Number of SSA values indexed from those graphs.
    std::uint64_t values_scanned{};
    /// Number of raw memory accesses inspected for field observations.
    std::uint64_t memory_accesses_scanned{};
    /// Number of Global DFG value-flow transitions used by semantic analysis.
    std::uint64_t value_flow_transitions{};
    /// Number of bounded Global DFG flow and slice queries performed during model construction.
    std::uint64_t value_flow_queries{};
    /// Number of caller-to-callee argument requests resolved, including exact local-entry CFG fast paths.
    std::uint64_t call_input_queries{};
    /// Number of call-return resolver queries used to bind callee outputs to caller continuations.
    std::uint64_t call_output_queries{};
    /// Longest productive full-width pointer-transfer path, excluding the original pointer seed.
    std::uint64_t pointer_propagation_depth{};
};

/// Declares one trusted external function's complete effect on existing object lifetimes.
/// A contract is intentionally narrow: it does not describe allocation, memory reads/writes, exceptions, or return
/// values. Absence means the effect is unknown; presence replaces only the lifetime-effect uncertainty for this
/// exact target address. Function names and source-language types are never used as matching keys.
struct SemanticExternalLifetimeEffectContract final {
    /// Stable provider-owned identity for the versioned effect statement.
    std::string contract_id;
    /// Exact code address that identifies the external target in the current machine image.
    Address target_entry;
    /// True when the call may end the lifetime of one or more existing objects reachable by the analyzed program.
    bool may_end_any_object_lifetime{};

    /// Compares the full provider statement so contracts can be canonicalized and checked for duplicates.
    friend bool operator==(const SemanticExternalLifetimeEffectContract&,
                           const SemanticExternalLifetimeEffectContract&) = default;
};

/// Declares that one exact external code target performs no writes to program memory.
/// The statement closes only memory-write uncertainty for that direct target. Register clobbers, return values,
/// exceptions, object lifetimes, indirect calls, and residual targets remain governed by their own contracts.
struct SemanticExternalMemoryNoWriteContract final {
    /// Stable provider-owned identity for this versioned effect statement.
    std::string contract_id;
    /// Exact code address that identifies the external target in the current machine image.
    Address target_entry;

    /// Compares the complete provider statement for canonicalization and snapshot validation.
    friend bool operator==(const SemanticExternalMemoryNoWriteContract&,
                           const SemanticExternalMemoryNoWriteContract&) = default;
};

/// Fixed row for one compact external effect contract; string ranges are stored in a sibling text arena.
export struct SemanticExternalEffectContractRow final {
    /// UTF-8 contract-ID range in the shared text segment.
    std::uint32_t contract_id_offset{};
    std::uint32_t contract_id_size{};
    /// UTF-8 target-space range in the shared text segment.
    std::uint32_t address_space_offset{};
    std::uint32_t address_space_size{};
    /// Exact offset in the named code address space.
    std::uint64_t target_offset{};
    /// Nonzero only for a lifetime contract that may end an object lifetime.
    std::uint8_t may_end_any_object_lifetime{};
};
static_assert(std::is_trivially_copyable_v<SemanticExternalEffectContractRow>);
static_assert(sizeof(SemanticExternalEffectContractRow) <= 32U,
              "External effect contract rows should remain substantially smaller than owning strings and addresses");

/// Stores trusted external effect contracts as compact fixed rows and one copy-out text arena.
/// @tparam Contract A lifetime-effect or exact memory-no-write contract value.
export template <typename Contract>
class SemanticExternalEffectContractTable final {
    static_assert(std::is_same_v<Contract, SemanticExternalLifetimeEffectContract> ||
                  std::is_same_v<Contract, SemanticExternalMemoryNoWriteContract>);

public:
    /// Owning contract value materialized by this typed table.
    using value_type = Contract;
    /// Fixed-width row representation consumed by the spill owner.
    using storage_row_type = SemanticExternalEffectContractRow;

    /// Returns the dense contract count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }
    /// Reports whether this contract table is empty.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }
    /// Reports whether all populated segments use immutable external backing.
    [[nodiscard]] bool is_backed() const noexcept {
        return (rows_.empty() || rows_.is_backed()) && (text_.empty() || text_.is_backed());
    }
    /// Returns resident capacity for fixed rows and UTF-8 bytes.
    [[nodiscard]] std::size_t resident_capacity_bytes() const noexcept {
        const auto max = std::numeric_limits<std::size_t>::max();
        const auto row_bytes = rows_.capacity() > max / sizeof(storage_row_type)
                                   ? max : rows_.capacity() * sizeof(storage_row_type);
        return text_.capacity() > max - row_bytes ? max : row_bytes + text_.capacity();
    }
    /// Returns compact row and text payload bytes independent of their backing.
    [[nodiscard]] std::size_t payload_bytes() const noexcept {
        if (rows_.size() > std::numeric_limits<std::size_t>::max() / sizeof(storage_row_type))
            return std::numeric_limits<std::size_t>::max();
        const auto row_bytes = rows_.size() * sizeof(storage_row_type);
        return text_.size() > std::numeric_limits<std::size_t>::max() - row_bytes
                   ? std::numeric_limits<std::size_t>::max() : row_bytes + text_.size();
    }
    /// Reserves a known number of fixed contract rows.
    void reserve(std::size_t capacity) {
        rows_.reserve_for_append(capacity > size() ? capacity - size() : 0U);
    }

    /// Materializes one owning contract, copying only its selected text ranges from paged backing.
    /// @param index Dense row ordinal.
    /// @return Independent provider contract value.
    /// @errors Throws std::out_of_range, std::logic_error for malformed ranges, or std::runtime_error for page errors.
    [[nodiscard]] Contract get(std::size_t index) const {
        const auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"External effect contract row read failed: " + row_result.error().message};
        const auto& row = *row_result;
        auto id = copy_text(row.contract_id_offset, row.contract_id_size);
        auto space = copy_text(row.address_space_offset, row.address_space_size);
        if (space.empty())
            throw std::logic_error{"External effect contract has an empty address-space name"};
        if constexpr (std::is_same_v<Contract, SemanticExternalLifetimeEffectContract>) {
            if (row.may_end_any_object_lifetime > 1U)
                throw std::logic_error{"External lifetime contract has an invalid effect flag"};
            return Contract{std::move(id), Address{AddressSpaceId{std::move(space)}, row.target_offset},
                            row.may_end_any_object_lifetime != 0U};
        } else {
            if (row.may_end_any_object_lifetime != 0U)
                throw std::logic_error{"External no-write contract has a lifetime-effect flag"};
            return Contract{std::move(id), Address{AddressSpaceId{std::move(space)}, row.target_offset}};
        }
    }
    /// Provides indexed owning-value compatibility access.
    [[nodiscard]] Contract operator[](std::size_t index) const { return get(index); }
    /// Materializes the first row for compatibility callers.
    [[nodiscard]] Contract front() const { return get(0U); }

    /// Encodes one provider contract without retaining its string allocations.
    /// @param contract Provider-authored contract to store.
    /// @errors Throws std::length_error when compact 32-bit text coordinates cannot represent the new row.
    void push_back(const Contract& contract) {
        const auto& id = contract.contract_id;
        const auto& space = contract.target_entry.space.name();
        const auto max = static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max());
        if (id.size() > max || space.size() > max || text_.size() > max - id.size() ||
            text_.size() + id.size() > max - space.size())
            throw std::length_error{"External effect contract text exceeds compact coordinates"};
        storage_row_type row{};
        row.contract_id_offset = static_cast<std::uint32_t>(text_.size());
        row.contract_id_size = static_cast<std::uint32_t>(id.size());
        const auto appended_text_size = id.size() + space.size();
        // Reserve both segments first so a later allocation failure cannot leave a half-encoded contract behind.
        rows_.reserve_for_append(1U);
        text_.reserve_for_append(appended_text_size);
        text_.append_range(id.begin(), id.end());
        row.address_space_offset = static_cast<std::uint32_t>(text_.size());
        row.address_space_size = static_cast<std::uint32_t>(space.size());
        text_.append_range(space.begin(), space.end());
        row.target_offset = contract.target_entry.offset;
        if constexpr (std::is_same_v<Contract, SemanticExternalLifetimeEffectContract>)
            row.may_end_any_object_lifetime = static_cast<std::uint8_t>(contract.may_end_any_object_lifetime);
        rows_.push_back(row);
    }
    /// Encodes a temporary decoded value into independent compact storage.
    void push_back(Contract&& contract) { push_back(static_cast<const Contract&>(contract)); }

    /// Iterator that keeps one materialized row alive while the caller inspects it.
    class const_iterator final {
    public:
        using value_type = Contract;
        using difference_type = std::ptrdiff_t;
        using reference = const Contract&;
        using pointer = const Contract*;
        using iterator_category = std::forward_iterator_tag;
        using iterator_concept = std::forward_iterator_tag;
        const_iterator() = default;
        const_iterator(const SemanticExternalEffectContractTable* table, std::size_t index) noexcept
            : table_{table}, index_{index} {}
        [[nodiscard]] reference operator*() const {
            if (!table_ || index_ >= table_->size())
                throw std::out_of_range{"External effect contract iterator is not dereferenceable"};
            if (!cached_)
                cached_ = table_->get(index_);
            return *cached_;
        }
        [[nodiscard]] pointer operator->() const { return std::addressof(operator*()); }
        const_iterator& operator++() {
            if (!table_ || index_ >= table_->size())
                throw std::out_of_range{"External effect contract iterator cannot advance past its end"};
            ++index_;
            cached_.reset();
            return *this;
        }
        const_iterator operator++(int) { auto prior = *this; ++(*this); return prior; }
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }
    private:
        const SemanticExternalEffectContractTable* table_{};
        std::size_t index_{};
        mutable std::optional<Contract> cached_;
    };
    /// Returns an iterator to the first contract.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }
    /// Returns the one-past-end iterator.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }

    /// Exposes fixed rows to the shared spill owner.
    [[nodiscard]] SemanticRowTable<storage_row_type>& row_segment() noexcept { return rows_; }
    /// Exposes immutable fixed rows to storage inspection.
    [[nodiscard]] const SemanticRowTable<storage_row_type>& row_segment() const noexcept { return rows_; }
    /// Exposes compact contract strings to the shared spill owner.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_; }
    /// Exposes immutable compact strings to storage inspection.
    [[nodiscard]] const SemanticRowTable<char>& text_segment() const noexcept { return text_; }

private:
    /// Copies a checked string range without retaining an evictable page lease.
    [[nodiscard]] std::string copy_text(std::uint32_t offset, std::uint32_t size) const {
        if (offset > text_.size() || size > text_.size() - offset)
            throw std::logic_error{"External effect contract text range exceeds its arena"};
        const auto bytes = text_.read_range(offset, size);
        if (!bytes)
            throw std::runtime_error{"External effect contract text read failed: " + bytes.error().message};
        return {bytes->begin(), bytes->end()};
    }

    SemanticRowTable<storage_row_type> rows_;
    SemanticRowTable<char> text_;
};

/// Installs one narrowly scoped environment relation across opaque registration and event-dispatch calls.
/// Registration does not imply that the callback runs synchronously. This contract only relates one selected
/// registration's callback/context ABI inputs and one selected dispatch's event input to the callback's ABI entries;
/// all other registrations, events, and callback targets remain unresolved.
struct SemanticExternalCallbackRelationContract final {
    /// Stable provider-owned identity for this exact external callback interpretation.
    std::string contract_id;
    /// Exact function-local CALL operation that registers the callback and its captured context.
    GlobalDfgNodeRef registration_call;
    /// Exact installed machine function hypothesized as the registered callback implementation.
    FunctionKey callback_function;
    /// ABI storage slice carrying the callback code pointer at the registration boundary.
    StorageLocation callback_argument_storage;
    /// ABI storage slice carrying the context pointer captured by this registration.
    StorageLocation captured_context_argument_storage;
    /// Exact function-local CALL operation that asks an opaque source to dispatch an event.
    GlobalDfgNodeRef dispatch_call;
    /// ABI storage slice carrying the event value at the opaque dispatch boundary.
    StorageLocation dispatch_event_argument_storage;
    /// Callback entry storage receiving the previously captured context pointer.
    StorageLocation callback_context_entry_storage;
    /// Callback entry storage receiving the event delivered by the opaque dispatcher.
    StorageLocation callback_event_entry_storage;

    /// Compares the complete provider statement, including both external boundaries and ABI slices.
    friend bool operator==(const SemanticExternalCallbackRelationContract&,
                           const SemanticExternalCallbackRelationContract&) = default;
};

/// Bounds trusted external lifetime summaries so malformed clients cannot inflate build or snapshot state.
inline constexpr std::size_t semantic_external_lifetime_contract_limit{65536U};

/// Bounds trusted external memory no-write facts retained in one model generation.
inline constexpr std::size_t semantic_external_memory_no_write_contract_limit{
    global_dfg_query_no_write_call_target_limit};

/// Bounds explicit callback relations before call-input resolution or model publication.
inline constexpr std::size_t semantic_external_callback_contract_limit{65536U};

/// Persists the deterministic controls that bounded one whole-program model build.
struct SemanticBuildPolicyManifest final {
    /// Versioned SHA-256 digest of the fields below; callback objects and live revision counters are excluded.
    std::string policy_id;
    /// Maximum function bodies accepted from the pinned graph inventory.
    std::uint64_t maximum_functions{};
    /// Maximum source operation and value occurrences retained in staging tables.
    std::uint64_t maximum_occurrences{};
    /// Maximum tracked detached-graph projection payload; zero means no byte cap and uses the v1-compatible digest.
    std::uint64_t maximum_estimated_graph_projection_bytes{};
    /// Maximum field observations retained before build degradation or failure.
    std::uint64_t maximum_field_observations{};
    /// Maximum transparent bit-range and shared-memory queries issued during construction.
    std::uint64_t maximum_value_flow_queries{};
    /// Maximum semantic worklist steps used to reach a fixed point.
    std::uint64_t maximum_work_items{};
    /// Maximum productive static-dispatch feedback rounds allowed in this build.
    std::uint32_t maximum_static_dispatch_feedback_rounds{};
    /// Maximum nested pointer-field loads followed from one object path.
    std::uint32_t maximum_pointer_depth{};
    /// Maximum exact value/call transfers used to propagate pointer and general type-use interpretations.
    std::uint32_t maximum_pointer_transfer_depth{};
    /// Maximum SSA definitions visited while normalizing one address expression.
    std::uint32_t maximum_address_expression_depth{};
    /// Maximum local/global states visited by each bounded Global DFG query.
    std::uint64_t query_maximum_visited_states{};
    /// Maximum matched call depth used by one interprocedural query.
    std::uint64_t query_maximum_call_depth{};
    /// Maximum call frames expanded into compatibility call-chain vectors.
    std::uint64_t query_maximum_materialized_call_chain_depth{};
    /// Maximum may-alias alternatives retained for one memory query.
    std::uint64_t query_maximum_alias_candidates{};
    /// Maximum nested pointer LOADs followed by a Global DFG memory query.
    std::uint64_t query_maximum_pointer_dereference_depth{};
    /// Whether Global DFG keeps unresolved effect alternatives explicit.
    bool query_include_unknown_remainders{};
    /// Execution boundary used to interpret local and effective input-use proofs.
    GlobalDfgExitPolicy query_exit_policy{GlobalDfgExitPolicy::all_reachable_paths_including_divergence};
    /// Algorithm selected for resolving exact return-only relays.
    GlobalDfgReturnResolutionMode query_return_resolution_mode{
        GlobalDfgReturnResolutionMode::iterative_relay_summaries};
    /// Whether work limits publish a partial model with explicit frontiers or fail the build.
    bool allow_partial_results{};

    /// Compares the full reproducibility-relevant policy snapshot.
    friend bool operator==(const SemanticBuildPolicyManifest&, const SemanticBuildPolicyManifest&) = default;
};

/// Owns the compact queryable semantic result for one coherent Global DFG input generation.
struct ProgramSemanticModel final {
    /// Content-addressed identity of this model and its rule/policy version.
    std::string model_id;
    /// Stable identifier supplied for the analyzed program image or function corpus.
    std::string program_identity;
    /// Explicit target architecture and loaded-module mappings supplied by the source provider.
    SemanticProgramSourceManifest source_manifest;
    /// Derived digest-only byte and relocation inventory read from the exact pinned Global DFG image revision.
    SemanticProgramDataManifest data_manifest;
    /// Function manifest used to resolve dense occurrence indexes and provenance.
    SemanticFunctionManifestTable functions;
    /// Exact-byte source ranges are stored in flat fixed-row/text segments, one membership row per function.
    SemanticSourceBodyRangeTable source_body_ranges;
    /// Canonical occurrence identity and semantic memberships share one spillable row/text directory.
    /// Node identity, value-group/domain membership, and stable provenance are stored together to avoid duplicating
    /// function/kind/local-ID keys in a second dense occurrence table.
    SemanticNodeIndexTable occurrences;
    /// Demand-created symbolic input ports with exact storage coordinates and interned address-space names.
    /// These rows preserve call-input sources that Global DFG intentionally leaves implicit in the caller graph.
    SemanticRowTable<SemanticImplicitEntryPortFact> implicit_entry_ports;
    /// Deduplicated storage-space names referenced by implicit_entry_ports rows.
    /// Fixed range rows and UTF-8 bytes spill with the port facts under the same page-cache policy.
    SemanticImplicitEntryPortAddressSpaceTable implicit_entry_port_address_spaces;
    /// Durable CFG edge directory; function-local edge IDs resolve only with their function content generation.
    SemanticCfgEdgeIdentityTable cfg_edge_identities;
    /// Stable static ranges use fixed rows, interned labels, shared text, and flat access provenance.
    SemanticGlobalStorageIdentityTable global_storage_identities;
    /// Fixed-layout full-width identity groups; their member handles live in a separate flat arena.
    SemanticRowTable<SemanticExactValueGroupRow> exact_value_groups;
    /// Contiguous sorted occurrence-member ranges referenced by exact_value_groups rows.
    SemanticRowTable<std::uint32_t> exact_value_group_members;
    /// Fixed-layout quantity-domain rows; member and policy-rule handles live in separate flat arenas.
    SemanticRowTable<SemanticDomainRow> semantic_domains;
    /// Contiguous sorted value occurrences referenced by semantic-domain rows.
    SemanticRowTable<std::uint32_t> semantic_domain_members;
    /// Contiguous sorted policy rule codes referenced by semantic-domain rows.
    SemanticRowTable<SemanticDomainRuleKind> semantic_domain_rules;
    /// Client-supplied semantic tags stored as a lightweight projection over semantic domains.
    SemanticTagAssignmentTable tag_assignments;
    /// Candidate object/type views with compact fixed rows and flat root/field/relation/memory memberships.
    /// Mutable analysis stages use owning values; published generations compact and spill this authoritative family.
    SemanticObjectGroupTable object_groups;
    /// Abstract regions use fixed rows and shared identity/address-space text while retaining the owning API shape.
    SemanticAbstractRegionTable abstract_regions;
    /// Deduplicated observed layouts use fixed slot rows and flat bit/stride/type/membership segments.
    SemanticObservedLayoutShapeTable observed_layout_shapes;
    /// Machine-grounded field and packed-range observations in fixed rows with flat variable-payload arenas.
    SemanticFieldObservationTable fields;
    /// Current memory values in fixed rows plus one flat payload, preserving separate reaching STORE alternatives.
    SemanticMemoryStateFactTable memory_state_facts;
    /// Domain-separated identity of the immutable model generation that owns these whole-program memory facts.
    /// It changes whenever the generation changes, so a resumed dependency cannot silently bind to another snapshot.
    std::string memory_state_epoch_identity;
    /// Fixed-layout inclusion rows; nested route support occurrences are stored in the adjacent flat table.
    SemanticRowTable<SemanticPointsToFactRow> points_to_facts;
    /// Contiguous support-occurrence ranges referenced by points_to_facts rows.
    SemanticRowTable<std::uint32_t> points_to_support_occurrences;
    /// Possible region publication, return, unknown-call, and callback escape routes in canonical row order.
    SemanticRowTable<SemanticEscapeFact> escape_facts;
    /// Typed pointer-inclusion deltas retained when the build work budget stopped before reaching a fixed point.
    SemanticRowTable<SemanticPendingDependency> pending_dependencies;
    /// Pinned query-session identity shared by every pending dependency in this generation.
    std::string pending_dependency_session_identity;
    /// True only when draining pending dependencies can restore completeness without another known frontier.
    bool pending_dependency_drain_restores_completeness{};
    /// Next canonical relation row whose call, return, PHI, or callback use role still needs materialization.
    /// This cursor is value-owned and generation-scoped, so it remains valid after the source graphs are released.
    std::optional<std::uint32_t> pending_use_observation_relation_index;
    /// True only when draining the relation-use cursor can restore completeness without another known frontier.
    bool pending_use_observation_drain_restores_completeness{};
    /// Context-qualified argument/return, PHI, memory, and derived object relations in compact row/arena storage.
    SemanticRelationFactTable relations;
    /// Read-only image facts used to evaluate static indirect-call target expressions; raw bytes are never stored.
    /// Fixed coordinates and digest/address-space strings share a spillable compact row table.
    SemanticMachineDataReadFactTable machine_data_reads;
    /// Candidate target alternatives with exact call and image-read provenance.
    SemanticIndirectCallTargetFactTable indirect_call_targets;
    /// Optional, schema-validated table metadata candidates; these never prove a source class by themselves.
    SemanticVirtualTableMetadataFactTable virtual_table_metadata;
    /// Machine-use constraints for scalar, pointer, vector, and aggregate interpretations.
    SemanticRowTable<SemanticTypeEvidence> type_evidence;
    /// Explicit operand, memory, control-flow, PHI, and call-boundary roles for indexed source values.
    SemanticRowTable<SemanticUseObservation> use_observations;
    /// Interned path and caller-context facts used by field and type observations.
    SemanticContextFactTable contexts;
    /// Bounded unresolved dependencies that prevent a stronger claim.
    SemanticFrontierTable frontiers;
    /// Rebuildable compact query postings; source facts remain authoritative and this index is not serialized.
    SemanticModelQueryIndex query_index;
    /// Bounded work and input coverage counts.
    SemanticModelStatistics statistics;
    /// True when no modeled path, source, or configured work frontier remains unresolved.
    bool complete{};
    /// Global DFG target-set epoch used by every interprocedural result in this model.
    std::uint64_t target_snapshot_version{};
    /// Global DFG machine-image revision used by image reads and virtual-target hypotheses.
    std::uint64_t machine_data_snapshot_version{};
    /// Versioned analyzer rule vocabulary used to create this model's derived relations.
    std::string rule_set_version{"program-semantic-model.rules.v48"};
    /// Canonically ordered external lifetime summaries that were part of this model's explicit analysis inputs.
    SemanticExternalEffectContractTable<SemanticExternalLifetimeEffectContract> external_lifetime_effect_contracts;
    /// Canonically ordered exact external targets whose memory-write effect was explicitly proven empty.
    SemanticExternalEffectContractTable<SemanticExternalMemoryNoWriteContract> external_memory_no_write_contracts;
    /// Separate build provenance; absent only for legacy snapshots and excluded from the semantic-fact model ID.
    std::optional<SemanticBuildPolicyManifest> build_policy_manifest;

    /// Returns the exact-byte range count attached to one function manifest.
    /// @param function_index Dense function-manifest ordinal.
    /// @return Number of exact source-body ranges for the function.
    /// @errors Throws `std::out_of_range` when the function ordinal is absent from the model.
    [[nodiscard]] std::size_t source_body_range_count(std::size_t function_index) const {
        if (function_index >= functions.size())
            throw std::out_of_range{"Semantic function manifest index is out of range"};
        return function_index < source_body_ranges.function_count() ? source_body_ranges.range_count(function_index) : 0U;
    }

    /// Returns a compact exact-byte range view for one function manifest.
    /// @param function_index Dense function-manifest ordinal.
    /// @param range_index Range ordinal within that function.
    /// @return Non-owning range view; its text remains valid while the model's source-range table is unchanged.
    /// @errors Throws `std::out_of_range` when the function or range is absent.
    [[nodiscard]] SemanticSourceBodyRangeView source_body_range(std::size_t function_index,
                                                                 std::size_t range_index) const {
        if (function_index >= functions.size())
            throw std::out_of_range{"Semantic function manifest index is out of range"};
        return source_body_ranges.view(function_index, range_index);
    }
};

/// Resolves one symbolic input-port occurrence to its exact typed storage range.
/// @param model Immutable semantic model whose port table owns the range.
/// @param occurrence_index Dense semantic occurrence handle being inspected.
/// @return Exact address-space-qualified storage, or no value when the occurrence is not an input port.
[[nodiscard]] inline std::optional<StorageLocation> semantic_implicit_entry_port_storage(
    const ProgramSemanticModel& model, std::uint32_t occurrence_index) {
    const auto fact = std::ranges::lower_bound(model.implicit_entry_ports, occurrence_index, {},
                                               &SemanticImplicitEntryPortFact::occurrence_index);
    if (fact == model.implicit_entry_ports.end() || fact->occurrence_index != occurrence_index ||
        fact->address_space_index >= model.implicit_entry_port_address_spaces.size() ||
        fact->storage_size > std::numeric_limits<std::uint32_t>::max())
        return std::nullopt;
    return StorageLocation{AddressSpaceId{model.implicit_entry_port_address_spaces[fact->address_space_index]},
                           fact->storage_offset, static_cast<std::uint32_t>(fact->storage_size)};
}

/// Returns the stable occurrence-member range belonging to one exact-value group row.
/// @param model Immutable model whose flat exact-group member arena owns the row's range.
/// @param row Fixed-layout group row containing the generation-local member coordinates.
/// @return Lifetime-safe member range, or an empty range if the row range is invalid or empty.
/// @invariants Published models validate every row range before exposure; the empty fallback keeps diagnostics safe.
[[nodiscard]] inline SemanticRowRangeView<std::uint32_t> semantic_exact_value_group_members(
    const ProgramSemanticModel& model, const SemanticExactValueGroupRow& row) {
    const auto member_count = model.exact_value_group_members.size();
    if (row.member_offset > member_count || row.member_count > member_count - row.member_offset ||
        row.member_count == 0U)
        return {};
    return model.exact_value_group_members.read_range_view(static_cast<std::size_t>(row.member_offset),
                                                           static_cast<std::size_t>(row.member_count));
}

/// Materializes one owning exact-value group from its compact row and member range.
/// @param model Immutable model owning the fixed row and flat member arena.
/// @param row Fixed-layout group row to expand for a value-oriented result.
/// @return Group value with an independently owned, canonically ordered member vector.
[[nodiscard]] inline SemanticExactValueGroup semantic_exact_value_group(
    const ProgramSemanticModel& model, const SemanticExactValueGroupRow& row) {
    const auto members = semantic_exact_value_group_members(model, row);
    return SemanticExactValueGroup{row.id, std::vector<std::uint32_t>{members.begin(), members.end()}};
}

/// Appends one owning exact-value group as a fixed row plus its contiguous member occurrences.
/// @param model Mutable destination model being constructed or decoded.
/// @param group Value-oriented exact group whose member sequence is already canonicalized.
/// @return No value; the row addresses the appended member range.
/// @errors Throws std::length_error if the arena range exceeds the portable/host addressable range.
/// @sideeffects Reserves both tables before appending so allocation failure cannot publish a row without its members.
inline void append_semantic_exact_value_group(ProgramSemanticModel& model, SemanticExactValueGroup group) {
    const auto member_offset = static_cast<std::uint64_t>(model.exact_value_group_members.size());
    if (group.members.size() > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        group.members.size() >
            std::numeric_limits<std::size_t>::max() - model.exact_value_group_members.size() ||
        model.exact_value_groups.size() == std::numeric_limits<std::size_t>::max())
        throw std::length_error{"Exact-value group member arena exceeds the supported range"};
    model.exact_value_group_members.reserve_for_append(group.members.size());
    model.exact_value_groups.reserve_for_append(1U);
    model.exact_value_group_members.append_range(group.members.begin(), group.members.end());
    model.exact_value_groups.push_back(SemanticExactValueGroupRow{
        group.id, member_offset, static_cast<std::uint64_t>(group.members.size())});
}

/// Appends a streamed batch of exact-value groups and rebases every flat member range.
/// @param destination Mutable whole-model generation that already owns all rows preceding the batch.
/// @param source Temporary decoded batch whose group IDs already equal their final whole-model row positions.
/// @return No value; copied rows address the corresponding member values in destination.
/// @precondition Destination rows are canonical and source group IDs are dense beginning at
///               destination.exact_value_groups.size(); this preserves occurrence-to-group handles while snapshot
///               rows are streamed in serialized order.
/// @errors Throws std::length_error for an unrepresentable combined arena and std::invalid_argument for invalid source
///          ranges or noncontiguous generation-global group IDs.
/// @sideeffects Reserves both destination tables before copying any rows or member handles.
inline void append_semantic_exact_value_groups(ProgramSemanticModel& destination,
                                               const ProgramSemanticModel& source) {
    if (&destination == &source)
        throw std::invalid_argument{"An exact-value group table cannot append itself"};
    const auto member_offset = static_cast<std::uint64_t>(destination.exact_value_group_members.size());
    const auto source_member_count = static_cast<std::uint64_t>(source.exact_value_group_members.size());
    if (source_member_count > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        source.exact_value_group_members.size() >
            std::numeric_limits<std::size_t>::max() - destination.exact_value_group_members.size() ||
        source.exact_value_groups.size() >
            std::numeric_limits<std::size_t>::max() - destination.exact_value_groups.size())
        throw std::length_error{"Combined exact-value group tables exceed the supported range"};
    std::uint64_t expected_source_offset{};
    auto expected_group_id = destination.exact_value_groups.size();
    for (const auto& source_row : source.exact_value_groups) {
        if (source_row.id != expected_group_id)
            throw std::invalid_argument{"Source exact-value group IDs are not contiguous in the destination generation"};
        ++expected_group_id;
        if (source_row.member_offset != expected_source_offset ||
            source_row.member_offset > source_member_count ||
            source_row.member_count < 2U ||
            source_row.member_count > source_member_count - source_row.member_offset)
            throw std::invalid_argument{"Source exact-value group has a noncanonical member range"};
        if (source_row.member_offset > std::numeric_limits<std::uint64_t>::max() - member_offset)
            throw std::length_error{"Rebased exact-value member range exceeds the portable offset range"};
        expected_source_offset += source_row.member_count;
    }
    if (expected_source_offset != source_member_count)
        throw std::invalid_argument{"Source exact-value member arena has unreferenced rows"};
    destination.exact_value_group_members.reserve_for_append(source.exact_value_group_members.size());
    destination.exact_value_groups.reserve_for_append(source.exact_value_groups.size());
    destination.exact_value_group_members.append_range(source.exact_value_group_members.begin(),
                                                        source.exact_value_group_members.end());
    for (const auto& source_row : source.exact_value_groups) {
        auto row = source_row;
        row.member_offset += member_offset;
        destination.exact_value_groups.push_back(row);
    }
}

/// Returns the canonical persisted spelling for one built-in semantic-domain policy rule.
/// @param rule Typed policy rule stored in the compact rule-code arena.
/// @return Stable ASCII spelling used by snapshots and semantic model identity; empty for an invalid enum value.
[[nodiscard]] inline std::string_view semantic_domain_rule_name(SemanticDomainRuleKind rule) noexcept {
    switch (rule) {
    case SemanticDomainRuleKind::copy_same_width_bits:
        return "copy.same-width.bits.v1";
    case SemanticDomainRuleKind::float_constant_quantity_update:
        return "float.constant.quantity_update.v1";
    case SemanticDomainRuleKind::integer_constant_quantity_update:
        return "integer.constant.quantity_update.v1";
    }
    return {};
}

/// Parses one stable snapshot spelling into its compact policy rule code.
/// @param name Persisted semantic-domain rule spelling.
/// @return The matching built-in rule, or no value when the spelling is unsupported.
[[nodiscard]] inline std::optional<SemanticDomainRuleKind> semantic_domain_rule_kind(std::string_view name) noexcept {
    if (name == semantic_domain_rule_name(SemanticDomainRuleKind::copy_same_width_bits))
        return SemanticDomainRuleKind::copy_same_width_bits;
    if (name == semantic_domain_rule_name(SemanticDomainRuleKind::float_constant_quantity_update))
        return SemanticDomainRuleKind::float_constant_quantity_update;
    if (name == semantic_domain_rule_name(SemanticDomainRuleKind::integer_constant_quantity_update))
        return SemanticDomainRuleKind::integer_constant_quantity_update;
    return std::nullopt;
}

/// Returns the occurrence-member range belonging to one compact semantic-domain row.
/// @param model Immutable owner of the flat quantity-domain member arena.
/// @param row Fixed-layout domain row containing generation-local member coordinates.
/// @return Lifetime-safe member range, or an empty range when the row range is invalid or empty.
/// @invariants Published models validate contiguous in-bounds ranges; the empty fallback makes diagnostics safe.
[[nodiscard]] inline SemanticRowRangeView<std::uint32_t> semantic_domain_members(
    const ProgramSemanticModel& model, const SemanticDomainRow& row) {
    const auto member_count = model.semantic_domain_members.size();
    if (row.member_offset > member_count || row.member_count > member_count - row.member_offset ||
        row.member_count == 0U)
        return {};
    return model.semantic_domain_members.read_range_view(static_cast<std::size_t>(row.member_offset),
                                                         static_cast<std::size_t>(row.member_count));
}

/// Returns the compact policy-rule range belonging to one semantic-domain row.
/// @param model Immutable owner of the flat quantity-domain rule arena.
/// @param row Fixed-layout domain row containing generation-local rule coordinates.
/// @return Lifetime-safe rule range, or an empty range when the row range is invalid or empty.
/// @invariants Published models validate contiguous in-bounds ranges and supported enum values.
[[nodiscard]] inline SemanticRowRangeView<SemanticDomainRuleKind> semantic_domain_rule_kinds(
    const ProgramSemanticModel& model, const SemanticDomainRow& row) {
    const auto rule_count = model.semantic_domain_rules.size();
    if (row.rule_offset > rule_count || row.rule_count > rule_count - row.rule_offset || row.rule_count == 0U)
        return {};
    return model.semantic_domain_rules.read_range_view(static_cast<std::size_t>(row.rule_offset),
                                                       static_cast<std::size_t>(row.rule_count));
}

/// Materializes one owning semantic domain for value-oriented callers and snapshot output.
/// @param model Immutable owner of the compact row and both flat arenas.
/// @param row Fixed-layout domain row to expand.
/// @return Domain value with independently owned members and stable rule spellings.
[[nodiscard]] inline SemanticDomain semantic_domain(const ProgramSemanticModel& model,
                                                     const SemanticDomainRow& row) {
    const auto members = semantic_domain_members(model, row);
    SemanticDomain result{row.id, std::vector<std::uint32_t>{members.begin(), members.end()}, {}};
    const auto rule_kinds = semantic_domain_rule_kinds(model, row);
    result.propagation_rules.reserve(rule_kinds.size());
    for (const auto kind : rule_kinds) {
        const auto name = semantic_domain_rule_name(kind);
        if (!name.empty())
            result.propagation_rules.emplace_back(name);
    }
    return result;
}

/// Appends canonical member and typed-rule ranges to one semantic-domain row.
/// @param model Mutable whole-model generation receiving the quantity domain.
/// @param id Dense generation-local identity assigned to this semantic domain.
/// @param members Sorted unique value-occurrence handles; at least two are required for a nontrivial domain.
/// @param rules Sorted unique built-in transfer policies; an empty rule range is not meaningful evidence.
/// @return No value; the fixed row refers to the copied member and typed-rule ranges.
/// @errors Throws std::invalid_argument for unsupported, unsorted, duplicate, or undersized domain evidence and
///          std::length_error when a table offset exceeds the host or portable range.
/// @sideeffects Reserves all destination tables before appending, so no row can refer to a partially copied arena.
inline void append_semantic_domain(ProgramSemanticModel& model, std::uint32_t id,
                                   std::span<const std::uint32_t> members,
                                   std::span<const SemanticDomainRuleKind> rules) {
    if (members.size() < 2U || rules.empty() || !std::ranges::is_sorted(members) ||
        std::ranges::adjacent_find(members) != members.end() || !std::ranges::is_sorted(rules) ||
        std::ranges::adjacent_find(rules) != rules.end() ||
        std::ranges::any_of(rules, [](SemanticDomainRuleKind rule) { return semantic_domain_rule_name(rule).empty(); }))
        throw std::invalid_argument{"Semantic domain members and rules must be nonempty canonical sets"};

    const auto member_offset = static_cast<std::uint64_t>(model.semantic_domain_members.size());
    const auto rule_offset = static_cast<std::uint64_t>(model.semantic_domain_rules.size());
    if (members.size() > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        rules.size() > std::numeric_limits<std::uint64_t>::max() - rule_offset ||
        members.size() > std::numeric_limits<std::size_t>::max() - model.semantic_domain_members.size() ||
        rules.size() > std::numeric_limits<std::size_t>::max() - model.semantic_domain_rules.size() ||
        model.semantic_domains.size() == std::numeric_limits<std::size_t>::max())
        throw std::length_error{"Semantic-domain arenas exceed the supported range"};
    model.semantic_domain_members.reserve_for_append(members.size());
    model.semantic_domain_rules.reserve_for_append(rules.size());
    model.semantic_domains.reserve_for_append(1U);
    model.semantic_domain_members.append_range(members.begin(), members.end());
    model.semantic_domain_rules.append_range(rules.begin(), rules.end());
    model.semantic_domains.push_back(SemanticDomainRow{
        id, member_offset, static_cast<std::uint64_t>(members.size()), rule_offset,
        static_cast<std::uint64_t>(rules.size())});
}

/// Appends a moved staging member buffer without retaining a second per-domain allocation.
/// @param model Mutable whole-model generation receiving the quantity domain.
/// @param id Dense generation-local identity assigned to this semantic domain.
/// @param members Ordered member partition whose buffer transfers to this bounded append operation.
/// @param rules Sorted unique built-in transfer policies in a caller-owned short-lived span.
/// @return No value; the canonical model keeps the flattened range and releases the staging buffer on return.
/// @errors Forwards canonicality and address-range errors from the span-based appender.
/// @ownership The input vector is passed by value so callers can move their sole staging allocation into this function.
inline void append_semantic_domain(ProgramSemanticModel& model, std::uint32_t id,
                                   std::vector<std::uint32_t> members,
                                   std::span<const SemanticDomainRuleKind> rules) {
    append_semantic_domain(model, id, std::span<const std::uint32_t>{members}, rules);
}

/// Appends one owning semantic domain into its fixed row and flat member/rule arenas.
/// @param model Mutable whole-model generation receiving the quantity domain.
/// @param domain Value-oriented domain with canonically sorted unique members and known rules.
/// @return No value; the fixed row refers to the appended member and typed-rule ranges.
/// @errors Throws std::invalid_argument for unsupported, unsorted, duplicate, or undersized domain evidence.
/// @sideeffects Converts stable rule spellings to compact codes, then delegates to the span-based canonical appender.
inline void append_semantic_domain(ProgramSemanticModel& model, SemanticDomain domain) {
    if (!std::ranges::is_sorted(domain.propagation_rules) ||
        std::ranges::adjacent_find(domain.propagation_rules) != domain.propagation_rules.end())
        throw std::invalid_argument{"Semantic domain rules must be sorted and unique"};
    std::array<SemanticDomainRuleKind, 3U> rule_kinds{};
    if (domain.propagation_rules.size() > rule_kinds.size())
        throw std::invalid_argument{"Semantic domain contains more rules than the built-in policy set"};
    std::size_t rule_count{};
    for (const auto& name : domain.propagation_rules) {
        const auto kind = semantic_domain_rule_kind(name);
        if (!kind)
            throw std::invalid_argument{"Semantic domain contains an unsupported propagation rule"};
        rule_kinds[rule_count++] = *kind;
    }
    append_semantic_domain(model, domain.id, std::move(domain.members),
                           std::span<const SemanticDomainRuleKind>{rule_kinds.data(), rule_count});
}

/// Appends a streamed domain batch and rebases both flat member and rule-code ranges.
/// @param destination Whole-model generation that owns every row preceding the streamed batch.
/// @param source Temporary decoded batch whose domain IDs already equal their final generation row positions.
/// @return No value; each appended row addresses its copied member and rule-code slices.
/// @precondition Destination rows are canonical and source IDs are dense starting at destination.semantic_domains.size().
/// @errors Throws std::invalid_argument for noncanonical source ranges, rules, or IDs and std::length_error when either
///          combined arena exceeds its portable/host addressable range.
/// @sideeffects Reserves all destination tables after validating the batch, then copies and rebases its flat ranges.
inline void append_semantic_domains(ProgramSemanticModel& destination, const ProgramSemanticModel& source) {
    if (&destination == &source)
        throw std::invalid_argument{"A semantic-domain table cannot append itself"};
    const auto member_offset = static_cast<std::uint64_t>(destination.semantic_domain_members.size());
    const auto rule_offset = static_cast<std::uint64_t>(destination.semantic_domain_rules.size());
    const auto source_member_count = static_cast<std::uint64_t>(source.semantic_domain_members.size());
    const auto source_rule_count = static_cast<std::uint64_t>(source.semantic_domain_rules.size());
    if (source_member_count > std::numeric_limits<std::uint64_t>::max() - member_offset ||
        source_rule_count > std::numeric_limits<std::uint64_t>::max() - rule_offset ||
        source.semantic_domain_members.size() >
            std::numeric_limits<std::size_t>::max() - destination.semantic_domain_members.size() ||
        source.semantic_domain_rules.size() >
            std::numeric_limits<std::size_t>::max() - destination.semantic_domain_rules.size() ||
        source.semantic_domains.size() >
            std::numeric_limits<std::size_t>::max() - destination.semantic_domains.size())
        throw std::length_error{"Combined semantic-domain tables exceed the supported range"};

    std::uint64_t expected_member_offset{};
    std::uint64_t expected_rule_offset{};
    auto expected_domain_id = destination.semantic_domains.size();
    for (const auto& source_row : source.semantic_domains) {
        if (source_row.id != expected_domain_id)
            throw std::invalid_argument{"Source semantic-domain IDs are not contiguous in the destination generation"};
        ++expected_domain_id;
        if (source_row.member_offset != expected_member_offset || source_row.member_count < 2U ||
            source_row.member_offset > source_member_count ||
            source_row.member_count > source_member_count - source_row.member_offset ||
            source_row.rule_offset != expected_rule_offset || source_row.rule_count == 0U ||
            source_row.rule_offset > source_rule_count ||
            source_row.rule_count > source_rule_count - source_row.rule_offset)
            throw std::invalid_argument{"Source semantic domain has a noncanonical arena range"};
        const auto members = semantic_domain_members(source, source_row);
        const auto rules = semantic_domain_rule_kinds(source, source_row);
        if (!std::ranges::is_sorted(members) || std::ranges::adjacent_find(members) != members.end() ||
            !std::ranges::is_sorted(rules) || std::ranges::adjacent_find(rules) != rules.end() ||
            std::ranges::any_of(rules, [](SemanticDomainRuleKind kind) {
                return semantic_domain_rule_name(kind).empty();
            }))
            throw std::invalid_argument{"Source semantic domain contains noncanonical members or rules"};
        expected_member_offset += source_row.member_count;
        expected_rule_offset += source_row.rule_count;
    }
    if (expected_member_offset != source_member_count || expected_rule_offset != source_rule_count)
        throw std::invalid_argument{"Source semantic-domain arenas contain unreferenced rows"};

    destination.semantic_domain_members.reserve_for_append(source.semantic_domain_members.size());
    destination.semantic_domain_rules.reserve_for_append(source.semantic_domain_rules.size());
    destination.semantic_domains.reserve_for_append(source.semantic_domains.size());
    destination.semantic_domain_members.append_range(source.semantic_domain_members.begin(),
                                                     source.semantic_domain_members.end());
    destination.semantic_domain_rules.append_range(source.semantic_domain_rules.begin(),
                                                    source.semantic_domain_rules.end());
    for (const auto& source_row : source.semantic_domains) {
        auto row = source_row;
        row.member_offset += member_offset;
        row.rule_offset += rule_offset;
        destination.semantic_domains.push_back(row);
    }
}

/// Returns the stable support-occurrence range belonging to a points-to fact row.
/// @param model Immutable model whose flat points-to support array owns the row's range.
/// @param row Fixed-layout points-to row containing the generation-local range.
/// @return Lifetime-safe support range, or an empty range if the row range is invalid or empty.
/// @invariants Published models validate every row range before exposure; the empty fallback keeps diagnostics safe.
[[nodiscard]] inline SemanticRowRangeView<std::uint32_t> semantic_points_to_supports(
    const ProgramSemanticModel& model, const SemanticPointsToFactRow& row) {
    const auto support_count = model.points_to_support_occurrences.size();
    if (row.support_occurrence_offset > support_count ||
        row.support_occurrence_count > support_count - row.support_occurrence_offset ||
        row.support_occurrence_count == 0U)
        return {};
    return model.points_to_support_occurrences.read_range_view(
        static_cast<std::size_t>(row.support_occurrence_offset),
        static_cast<std::size_t>(row.support_occurrence_count));
}

/// Materializes one public points-to query value from its compact canonical row and support range.
/// @param model Immutable model owning the fixed row and its flat support array.
/// @param row Fixed-layout points-to row to expand for an owning query result.
/// @return Value-oriented fact with an independently owned support-occurrence vector.
[[nodiscard]] inline SemanticPointsToFact semantic_points_to_fact(
    const ProgramSemanticModel& model, const SemanticPointsToFactRow& row) {
    const auto supports = semantic_points_to_supports(model, row);
    return SemanticPointsToFact{row.pointer_occurrence, row.region_id, row.target_object_group, row.context_id,
                                std::vector<std::uint32_t>{supports.begin(), supports.end()}, row.strength,
                                row.target_set_open, row.byte_displacement};
}

/// Appends one owning points-to fact as a fixed row plus its contiguous support occurrences.
/// @param model Mutable destination model being constructed or decoded.
/// @param fact Value-oriented points-to fact whose support list is already canonicalized.
/// @return No value; both flat tables preserve the input fact's support order.
/// @errors Throws std::length_error if row offsets exceed the portable or host range; allocation failures propagate.
/// @sideeffects Reserves both tables before changing either row sequence, then appends one row and its support range.
inline void append_semantic_points_to_fact(ProgramSemanticModel& model, SemanticPointsToFact fact) {
    const auto support_offset = static_cast<std::uint64_t>(model.points_to_support_occurrences.size());
    if (fact.support_occurrences.size() > std::numeric_limits<std::uint64_t>::max() - support_offset)
        throw std::length_error{"Points-to support table exceeds its portable offset range"};
    if (fact.support_occurrences.size() >
            std::numeric_limits<std::size_t>::max() - model.points_to_support_occurrences.size() ||
        model.points_to_facts.size() == std::numeric_limits<std::size_t>::max())
        throw std::length_error{"Points-to fact tables exceed the host addressable range"};
    model.points_to_support_occurrences.reserve_for_append(fact.support_occurrences.size());
    model.points_to_facts.reserve_for_append(1U);
    model.points_to_support_occurrences.append_range(fact.support_occurrences.begin(),
                                                      fact.support_occurrences.end());
    model.points_to_facts.push_back(SemanticPointsToFactRow{
        fact.pointer_occurrence, fact.region_id, fact.target_object_group, fact.context_id, support_offset,
        static_cast<std::uint64_t>(fact.support_occurrences.size()), fact.strength, fact.target_set_open,
        fact.byte_displacement});
}

/// Appends another model's compact points-to ranges while rebasing their flat support offsets.
/// @param destination Mutable model receiving rows in source order.
/// @param source Model owning rows and support ranges to append.
/// @return No value; every copied row addresses the corresponding support occurrences in destination.
/// @errors Throws std::length_error if the combined arena exceeds the portable/host range, or
///          std::invalid_argument if a source row references an invalid or nonrepresentable range.
inline void append_semantic_points_to_facts(ProgramSemanticModel& destination,
                                            const ProgramSemanticModel& source) {
    if (&destination == &source)
        throw std::invalid_argument{"A points-to fact table cannot append itself"};
    const auto support_offset = static_cast<std::uint64_t>(destination.points_to_support_occurrences.size());
    if (source.points_to_support_occurrences.size() >
        std::numeric_limits<std::uint64_t>::max() - support_offset)
        throw std::length_error{"Points-to support table exceeds its portable offset range"};
    if (source.points_to_support_occurrences.size() >
            std::numeric_limits<std::size_t>::max() - destination.points_to_support_occurrences.size() ||
        source.points_to_facts.size() >
            std::numeric_limits<std::size_t>::max() - destination.points_to_facts.size())
        throw std::length_error{"Points-to fact tables exceed the host addressable range"};
    for (const auto& source_row : source.points_to_facts) {
        if (source_row.support_occurrence_offset > source.points_to_support_occurrences.size() ||
            source_row.support_occurrence_count >
                source.points_to_support_occurrences.size() - source_row.support_occurrence_offset ||
            source_row.support_occurrence_offset >
                std::numeric_limits<std::uint64_t>::max() - support_offset)
            throw std::invalid_argument{"Source points-to fact has an invalid support range"};
    }
    destination.points_to_support_occurrences.reserve_for_append(source.points_to_support_occurrences.size());
    destination.points_to_facts.reserve_for_append(source.points_to_facts.size());
    destination.points_to_support_occurrences.append_range(source.points_to_support_occurrences.begin(),
                                                            source.points_to_support_occurrences.end());
    for (const auto& source_row : source.points_to_facts) {
        auto row = source_row;
        row.support_occurrence_offset += support_offset;
        destination.points_to_facts.push_back(row);
    }
}

/// Namespaces the content-addressed model generation as the whole-program memory-state epoch.
/// @param model_id Stable identity of the immutable semantic generation, including its memory facts and pending work.
/// @return Empty for an empty model identity; otherwise a versioned memory-epoch identifier scoped to this generation.
/// @invariants The value identifies this persisted generation, embeds no graph pointer/handle, and is not a
///             cross-build memory-equivalence digest; independent model builds may have different epoch labels.
[[nodiscard]] inline std::string semantic_memory_state_epoch_identity(std::string_view model_id) {
    if (model_id.empty())
        return {};
    return "psm-memory-state-epoch.v1/" + std::string{model_id};
}

/// Rebuilds deterministic compact query postings after model construction or snapshot reload.
/// @param model Mutable staging model whose authoritative fact tables have already been validated.
/// @return No value; replaces derived postings with sorted occurrence-to-row indexes.
/// @errors Throws std::runtime_error with the page-store diagnostic when an authoritative points-to row cannot be read.
inline void rebuild_semantic_query_index(ProgramSemanticModel& model) {
    SemanticModelQueryIndex index;
    index.model_id = model.model_id;
    for (std::uint32_t row_index = 0; row_index < model.occurrences.size(); ++row_index)
        if (!model.occurrences.view(row_index).stable_anchor.empty())
            index.stable_node_index_rows.push_back(row_index);
    index.stable_node_index_rows.sort([&](std::uint32_t left, std::uint32_t right) {
        const auto left_row = model.occurrences.view(left);
        const auto right_row = model.occurrences.view(right);
        return std::tuple{model.functions[left_row.function_index].function_anchor,
                          left_row.stable_anchor, left_row.kind} <
               std::tuple{model.functions[right_row.function_index].function_anchor,
                          right_row.stable_anchor, right_row.kind};
    });
    for (std::uint32_t row_index = 0; row_index < model.cfg_edge_identities.size(); ++row_index)
        if (!model.cfg_edge_identities.view(row_index).stable_anchor.empty())
            index.stable_cfg_edge_index_rows.push_back(row_index);
    index.stable_cfg_edge_index_rows.sort([&](std::uint32_t left, std::uint32_t right) {
        const auto left_row = model.cfg_edge_identities.view(left);
        const auto right_row = model.cfg_edge_identities.view(right);
        return std::tuple{model.functions[left_row.function_index].function_anchor,
                          left_row.stable_anchor} <
               std::tuple{model.functions[right_row.function_index].function_anchor,
                          right_row.stable_anchor};
    });
    for (std::uint32_t row_index = 0; row_index < model.global_storage_identities.size(); ++row_index)
        if (!model.global_storage_identities.view(row_index).stable_anchor.empty())
            index.stable_global_storage_index_rows.push_back(row_index);
    index.stable_global_storage_index_rows.sort([&](std::uint32_t left, std::uint32_t right) {
        return model.global_storage_identities.view(left).stable_anchor <
               model.global_storage_identities.view(right).stable_anchor;
    });
    for (std::uint32_t group_index = 0; group_index < model.object_groups.size(); ++group_index)
        for (const auto root : model.object_groups[group_index].root_occurrences)
            index.object_groups_by_root.push_back(SemanticOccurrencePosting{root, group_index});

    for (std::uint32_t relation_index = 0; relation_index < model.relations.size(); ++relation_index) {
        const auto relation = model.relations.view(relation_index);
        if (relation.context_id < model.contexts.size() &&
            (relation.kind == SemanticRelationKind::call_argument ||
             relation.kind == SemanticRelationKind::call_return))
            index.call_bindings_by_context.push_back(
                SemanticContextRelationPosting{relation.context_id, relation_index});
        std::array<std::uint32_t, 3U> occurrences{
            relation.source_occurrence, relation.destination_occurrence,
            relation.boundary_occurrence.value_or(std::numeric_limits<std::uint32_t>::max())};
        std::ranges::sort(occurrences);
        const auto unique_end = std::ranges::unique(occurrences).begin();
        for (auto current = occurrences.begin(); current != unique_end; ++current)
            if (*current != std::numeric_limits<std::uint32_t>::max())
                index.relations_by_occurrence.push_back(SemanticOccurrencePosting{*current, relation_index});
    }
    for (std::uint32_t field_index = 0; field_index < model.fields.size(); ++field_index) {
        const auto& field = model.fields[field_index];
        index.fields_by_owner_group.push_back(SemanticGroupPosting{field.owner_group, field_index});
        std::array<std::uint32_t, 2U> occurrences{
            field.operation_occurrence,
            field.content_occurrence.value_or(std::numeric_limits<std::uint32_t>::max())};
        std::ranges::sort(occurrences);
        const auto unique_end = std::ranges::unique(occurrences).begin();
        for (auto current = occurrences.begin(); current != unique_end; ++current)
            if (*current != std::numeric_limits<std::uint32_t>::max())
                index.fields_by_occurrence.push_back(SemanticOccurrencePosting{*current, field_index});
    }
    for (std::uint32_t state_index = 0; state_index < model.memory_state_facts.size(); ++state_index) {
        const auto& fact = model.memory_state_facts[state_index];
        std::set<std::uint32_t> occurrences{fact.access_operation_occurrence};
        for (const auto& alternative : fact.alternatives) {
            for (const auto& source : alternative.sources) {
                occurrences.insert(source.source_operation_occurrence);
                occurrences.insert(source.value_occurrence);
            }
        }
        for (const auto occurrence : occurrences)
            index.memory_state_facts_by_occurrence.push_back(
                SemanticOccurrencePosting{occurrence, state_index});
    }
    for (std::uint32_t points_to_index = 0; points_to_index < model.points_to_facts.size(); ++points_to_index) {
        const auto fact_result = model.points_to_facts.read(points_to_index);
        if (!fact_result)
            throw std::runtime_error{"Cannot rebuild semantic postings from points-to row: " +
                                     fact_result.error().message};
        const auto& fact = *fact_result;
        std::set<std::uint32_t> occurrences{fact.pointer_occurrence};
        const auto supports = semantic_points_to_supports(model, fact);
        occurrences.insert(supports.begin(), supports.end());
        for (const auto occurrence : occurrences)
            index.points_to_facts_by_occurrence.push_back(
                SemanticOccurrencePosting{occurrence, points_to_index});
    }
    for (std::uint32_t escape_index = 0; escape_index < model.escape_facts.size(); ++escape_index) {
        const auto fact_result = model.escape_facts.read(escape_index);
        if (!fact_result)
            throw std::runtime_error{"Cannot rebuild semantic postings from escape row: " +
                                     fact_result.error().message};
        const auto& fact = *fact_result;
        std::set<std::uint32_t> occurrences{fact.pointer_occurrence};
        if (fact.boundary_occurrence)
            occurrences.insert(*fact.boundary_occurrence);
        for (const auto occurrence : occurrences)
            index.escape_facts_by_occurrence.push_back(SemanticOccurrencePosting{occurrence, escape_index});
    }
    for (std::uint32_t type_index = 0; type_index < model.type_evidence.size(); ++type_index) {
        const auto evidence_result = model.type_evidence.read(type_index);
        if (!evidence_result)
            throw std::runtime_error{"Cannot rebuild semantic postings from type-evidence row: " +
                                     evidence_result.error().message};
        index.type_evidence_by_occurrence.push_back(
            SemanticOccurrencePosting{evidence_result->subject_occurrence, type_index});
    }
    for (std::uint32_t frontier_index = 0; frontier_index < model.frontiers.size(); ++frontier_index)
        if (const auto occurrence = model.frontiers.occurrence_at(frontier_index))
            index.frontiers_by_occurrence.push_back(
                SemanticOccurrencePosting{*occurrence, frontier_index});
    for (std::uint32_t read_index = 0; read_index < model.machine_data_reads.size(); ++read_index)
        index.machine_data_reads_by_occurrence.push_back(
            SemanticOccurrencePosting{model.machine_data_reads.load_occurrence_at(read_index), read_index});
    for (std::uint32_t target_index = 0; target_index < model.indirect_call_targets.size(); ++target_index)
        index.indirect_call_targets_by_occurrence.push_back(
            SemanticOccurrencePosting{model.indirect_call_targets.call_occurrence_at(target_index), target_index});
    for (std::uint32_t metadata_index = 0; metadata_index < model.virtual_table_metadata.size(); ++metadata_index)
        for (const auto call_occurrence : model.virtual_table_metadata[metadata_index].call_occurrences)
            index.virtual_table_metadata_by_occurrence.push_back(
                SemanticOccurrencePosting{call_occurrence, metadata_index});

    /// Orders every posting vector so a query can binary-search a compact occurrence interval.
    /// @param postings Rows for one fact category.
    /// @return No value; establishes occurrence then fact-row ordering.
    const auto order_postings = [](SemanticRowTable<SemanticOccurrencePosting>& postings) {
        postings.sort([](const SemanticOccurrencePosting& left,
                         const SemanticOccurrencePosting& right) {
            return std::tie(left.occurrence, left.row_index) < std::tie(right.occurrence, right.row_index);
        });
    };
    order_postings(index.relations_by_occurrence);
    index.call_bindings_by_context.sort([](const SemanticContextRelationPosting& left,
                                           const SemanticContextRelationPosting& right) {
        return std::tie(left.context_id, left.relation_index) <
               std::tie(right.context_id, right.relation_index);
    });
    order_postings(index.fields_by_occurrence);
    order_postings(index.memory_state_facts_by_occurrence);
    order_postings(index.points_to_facts_by_occurrence);
    order_postings(index.escape_facts_by_occurrence);
    order_postings(index.type_evidence_by_occurrence);
    for (std::uint32_t use_index = 0; use_index < model.use_observations.size(); ++use_index) {
        const auto use_result = model.use_observations.read(use_index);
        if (!use_result)
            throw std::runtime_error{"Cannot rebuild semantic postings from use-observation row: " +
                                     use_result.error().message};
        const auto& use = *use_result;
        std::set<std::uint32_t> occurrences{use.subject_occurrence, use.provenance_occurrence};
        if (use.related_occurrence)
            occurrences.insert(*use.related_occurrence);
        for (const auto occurrence : occurrences)
            index.use_observations_by_occurrence.push_back(
                SemanticOccurrencePosting{occurrence, use_index});
    }
    order_postings(index.use_observations_by_occurrence);
    order_postings(index.frontiers_by_occurrence);
    order_postings(index.object_groups_by_root);
    order_postings(index.machine_data_reads_by_occurrence);
    order_postings(index.indirect_call_targets_by_occurrence);
    order_postings(index.virtual_table_metadata_by_occurrence);
    index.fields_by_owner_group.sort([](const SemanticGroupPosting& left,
                                        const SemanticGroupPosting& right) {
        return std::tie(left.group_id, left.row_index) < std::tie(right.group_id, right.row_index);
    });
    model.query_index = std::move(index);
}

/// Resolves a durable node reference through the generation-qualified identity directory.
/// @param model Model whose function manifest and node indexes own the referenced identity.
/// @param node Stable reference produced for an earlier or current model generation.
/// @return Matching node-index view, or no value for stale, absent, or unanchored identities.
[[nodiscard]] inline std::optional<SemanticNodeIndexEntryView> find_semantic_node_identity(
    const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node) {
    if (node.function_anchor.empty() || node.function_content_id.empty())
        return std::nullopt;
    const auto function = std::ranges::find(model.functions, node.function_anchor,
                                            &SemanticFunctionManifest::function_anchor);
    if (function == model.functions.end() || function->function_content_id != node.function_content_id)
        return std::nullopt;
    const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
    if (!node.node_anchor.empty() && !model.query_index.stable_node_index_rows.empty()) {
        const auto key = std::tuple{function->function_anchor, node.node_anchor, node.kind};
        const auto& stable_node_rows = model.query_index.stable_node_index_rows;
        std::size_t begin{};
        std::size_t end = stable_node_rows.size();
        while (begin < end) {
            const auto middle = begin + (end - begin) / 2U;
            const auto row_index = stable_node_rows.read(middle);
            if (!row_index)
                throw std::runtime_error{"A stable-node search posting could not be read: " +
                                         row_index.error().message};
            const auto row = model.occurrences.view(*row_index);
            if (std::tuple{model.functions[row.function_index].function_anchor,
                           row.stable_anchor, row.kind} < key)
                begin = middle + 1U;
            else
                end = middle;
        }
        if (begin >= stable_node_rows.size())
            return std::nullopt;
        const auto found_row_index = stable_node_rows.read(begin);
        if (!found_row_index)
            throw std::runtime_error{"A stable-node search result could not be read: " +
                                     found_row_index.error().message};
        const auto row = model.occurrences.view(*found_row_index);
        if (std::tuple{model.functions[row.function_index].function_anchor, row.stable_anchor, row.kind} != key ||
            row.function_index != function_index)
            return std::nullopt;
        return row;
    }

    // Legacy references without a node digest remain resolvable only by their content-qualified local ID.
    const auto local_key = std::tuple{function_index, node.kind, node.local_id};
    std::size_t begin{};
    std::size_t end = model.occurrences.size();
    while (begin < end) {
        const auto middle = begin + (end - begin) / 2U;
        const auto row = model.occurrences.view(middle);
        if (std::tuple{row.function_index, row.kind, row.local_id} < local_key)
            begin = middle + 1U;
        else
            end = middle;
    }
    if (begin >= model.occurrences.size())
        return std::nullopt;
    const auto row = model.occurrences.view(begin);
    if (std::tuple{row.function_index, row.kind, row.local_id} != local_key ||
        (!node.node_anchor.empty() && row.stable_anchor != node.node_anchor))
        return std::nullopt;
    return row;
}

/// Builds the stable source reference represented by one model occurrence.
/// @param model Model whose function manifest and occurrence table own the requested row.
/// @param occurrence_index Dense row in ProgramSemanticModel::occurrences.
/// @return Content-qualified node reference that does not contain process-local graph revisions.
/// @errors Returns invalid_argument when occurrence_index or its function manifest reference is out of range.
[[nodiscard]] inline Result<StableGlobalDfgNodeRef> stable_node_reference(
    const ProgramSemanticModel& model, std::uint32_t occurrence_index) {
    if (occurrence_index >= model.occurrences.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic occurrence index is outside the model"));
    const auto& occurrence = model.occurrences[occurrence_index];
    if (occurrence.function_index >= model.functions.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic occurrence references a missing function manifest"));
    const auto& function = model.functions[occurrence.function_index];
    const auto key = std::tuple{occurrence.function_index, occurrence.kind, occurrence.local_id};
    std::size_t begin{};
    std::size_t end = model.occurrences.size();
    while (begin < end) {
        const auto middle = begin + (end - begin) / 2U;
        const auto row = model.occurrences.view(middle);
        if (std::tuple{row.function_index, row.kind, row.local_id} < key)
            begin = middle + 1U;
        else
            end = middle;
    }
    if (begin >= model.occurrences.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic occurrence has no canonical node-index row"));
    const auto row = model.occurrences.view(begin);
    if (std::tuple{row.function_index, row.kind, row.local_id} != key || row.occurrence_index != occurrence_index)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic occurrence has no canonical node-index row"));
    return StableGlobalDfgNodeRef{function.function_anchor, function.function_content_id,
                                  occurrence.kind, occurrence.local_id, std::nullopt,
                                  std::string{row.stable_anchor}};
}

/// Builds a content-qualified reference for one persisted CFG edge identity.
/// @param model Model owning the edge identity and its function manifest.
/// @param edge_index Dense row in ProgramSemanticModel::cfg_edge_identities.
/// @return Stable edge reference or invalid_argument if the directory row is inconsistent.
[[nodiscard]] inline Result<StableGlobalDfgEdgeRef> stable_cfg_edge_reference(
    const ProgramSemanticModel& model, std::uint32_t edge_index) {
    if (edge_index >= model.cfg_edge_identities.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic CFG edge index is outside the model"));
    const auto edge = model.cfg_edge_identities.view(edge_index);
    if (edge.function_index >= model.functions.size() || edge.stable_anchor.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic CFG edge identity is incomplete"));
    const auto& function = model.functions[edge.function_index];
    return StableGlobalDfgEdgeRef{function.function_anchor, function.function_content_id,
                                  std::string{edge.stable_anchor}, edge.local_id};
}

/// Resolves a durable CFG edge reference to its current function-local edge ID.
/// @param model Model generation that owns the edge directory and current content manifests.
/// @param edge Stable edge reference produced for an earlier or current model generation.
/// @return Current local edge ID when owner content and canonical edge identity still match; otherwise no value.
[[nodiscard]] inline std::optional<GlobalDfgId> resolve_stable_cfg_edge(
    const ProgramSemanticModel& model, const StableGlobalDfgEdgeRef& edge) {
    if (edge.function_anchor.empty() || edge.function_content_id.empty())
        return std::nullopt;
    const auto function = std::ranges::find(model.functions, edge.function_anchor,
                                            &SemanticFunctionManifest::function_anchor);
    if (function == model.functions.end() || function->function_content_id != edge.function_content_id)
        return std::nullopt;
    const auto key = std::tuple{function->function_anchor, edge.edge_anchor};
    if (!edge.edge_anchor.empty() && !model.query_index.stable_cfg_edge_index_rows.empty()) {
        const auto found = std::ranges::lower_bound(
            model.query_index.stable_cfg_edge_index_rows, key, {}, [&](std::uint32_t row_index) {
                const auto row = model.cfg_edge_identities.view(row_index);
                return std::tuple{model.functions[row.function_index].function_anchor, row.stable_anchor};
            });
        if (found == model.query_index.stable_cfg_edge_index_rows.end())
            return std::nullopt;
        const auto row = model.cfg_edge_identities.view(*found);
        if (std::tuple{model.functions[row.function_index].function_anchor, row.stable_anchor} != key ||
            row.function_index != static_cast<std::uint32_t>(function - model.functions.begin()))
            return std::nullopt;
        return row.local_id;
    }

    const auto function_index = static_cast<std::uint32_t>(function - model.functions.begin());
    for (std::uint32_t row_index = 0U; row_index < model.cfg_edge_identities.size(); ++row_index) {
        const auto row = model.cfg_edge_identities.view(row_index);
        if (row.function_index == function_index && row.local_id == edge.local_id &&
            (edge.edge_anchor.empty() || row.stable_anchor == edge.edge_anchor))
            return row.local_id;
    }
    return std::nullopt;
}

/// Creates a durable reference for one interned global-storage identity.
/// @param model Model owning the canonical global-storage directory.
/// @param storage_index Dense row in ProgramSemanticModel::global_storage_identities.
/// @return Stable content-addressed range reference or invalid_argument for an absent/invalid row.
[[nodiscard]] inline Result<StableGlobalStorageRef> stable_global_storage_reference(
    const ProgramSemanticModel& model, std::uint32_t storage_index) {
    if (storage_index >= model.global_storage_identities.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic global-storage index is outside the model"));
    const auto storage = model.global_storage_identities.view(storage_index);
    if (storage.stable_anchor.empty() || storage.canonical_identity.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Semantic global-storage identity is incomplete"));
    return StableGlobalStorageRef{std::string{storage.stable_anchor},
                                  std::string{storage.canonical_identity}, storage.stability};
}

/// Resolves one global-storage reference after snapshot reload or image relocation.
/// @param model Model whose current range directory is queried.
/// @param storage Stable range reference containing both its digest and collision-verification material.
/// @return Current directory row when both canonical identity components match; otherwise no value.
[[nodiscard]] inline std::optional<std::uint32_t> resolve_stable_global_storage(
    const ProgramSemanticModel& model, const StableGlobalStorageRef& storage) {
    const auto& rows = model.query_index.stable_global_storage_index_rows;
    const auto found = std::ranges::lower_bound(rows, storage.storage_anchor, {}, [&](std::uint32_t row_index) {
        return model.global_storage_identities.view(row_index).stable_anchor;
    });
    if (found == rows.end())
        return std::nullopt;
    const auto row = model.global_storage_identities.view(*found);
    if (row.stable_anchor != storage.storage_anchor || row.canonical_identity != storage.canonical_identity ||
        row.stability != storage.stability)
        return std::nullopt;
    return *found;
}

/// Bounds whole-program model construction and controls whether recoverable frontiers may be published.
struct ClassRecoveryBuildPolicy final {
    /// Maximum number of function graphs accepted in one build.
    std::uint64_t maximum_functions{200000U};
    /// Maximum total operations and values admitted as whole-function projections and retained by the staging model.
    /// The builder checks this before detaching each graph; partial mode keeps the preceding function prefix and
    /// records an occurrence-budget frontier instead of copying a body it cannot index.
    std::uint64_t maximum_occurrences{100000000U};
    /// Maximum tracked byte payload retained by detached Global DFG projections during graph handoff.
    /// The estimate covers fixed rows, nested vector elements, and copied string contents but excludes allocator
    /// slack and shared typed-guard payloads; the default is a 4 GiB guardrail, zero disables this individual cap,
    /// and partial mode preserves the complete-function prefix at the limit.
    std::uint64_t maximum_estimated_graph_projection_bytes{4ULL * 1024ULL * 1024ULL * 1024ULL};
    /// Maximum memory accesses retained as field observations.
    std::uint64_t maximum_field_observations{10000000U};
    /// Maximum number of bounded Global DFG value-flow, memory-state, and slice queries used by semantic recovery.
    std::uint64_t maximum_value_flow_queries{1000000U};
    /// Maximum number of semantic worklist steps before the result is marked partial.
    std::uint64_t maximum_work_items{100000000U};
    /// Maximum productive overlay epochs used to discover indirect targets exposed by earlier callees.
    std::uint32_t maximum_static_dispatch_feedback_rounds{8U};
    /// Optional query-local target facts that seed one fresh semantic build without mutating Global DFG's registry.
    /// Rows must name installed indirect-call boundaries; this supports deterministic overlays and external analysis
    /// producers while preserving the Global DFG graph revision. Automatic discovery can add candidates afterward.
    std::vector<GlobalDfgAnalysisCallTargetFact> initial_analysis_call_targets;
    /// Maximum number of logical fields followed through nested pointer loads.
    std::uint32_t maximum_pointer_depth{32U};
    /// Maximum transfer-graph hops for propagating pointer and type-use interpretations across exact value/call relations.
    /// This separate bound keeps long call relays from consuming the nested pointer-field depth budget.
    std::uint32_t maximum_pointer_transfer_depth{100000U};
    /// Maximum SSA definition steps used to normalize one address expression, independent of pointer dereferences.
    std::uint32_t maximum_address_expression_depth{64U};
    /// Base interprocedural query budgets; build pins coherent graph and target revisions on every query.
    GlobalDfgQueryPolicy query;
    /// Complete lifetime-effect summaries for exact external code addresses; other external effects remain unknown.
    std::vector<SemanticExternalLifetimeEffectContract> external_lifetime_effect_contracts;
    /// Exact external code targets proven to perform no memory writes; other effects remain unknown.
    std::vector<SemanticExternalMemoryNoWriteContract> external_memory_no_write_contracts;
    /// Explicit, per-registration relations for callbacks invoked later by opaque external dispatchers.
    std::vector<SemanticExternalCallbackRelationContract> external_callback_relation_contracts;
    /// True to return a partial model with explicit frontiers when a work budget is reached.
    bool allow_partial_results{true};
    /// Optional cancellation check invoked between graph and fixed-point stages.
    std::function<bool()> is_cancelled;
};

/// Caps iterative static target discovery independently from the general semantic work-item budget.
inline constexpr std::uint32_t semantic_static_dispatch_feedback_round_limit{64U};

/// Records one exact or explicitly incomplete sequence of argument bindings from callers to a queried callee.
struct SemanticInvocationContextRoute final {
    /// Call-argument relation rows ordered from the outermost represented caller toward the queried function.
    std::vector<std::uint32_t> call_binding_relation_indexes;
    /// Exact caller-local COPY and recognized constant address-adjustment relations followed between call
    /// boundaries, ordered from caller-local roots toward the corresponding call actual. A route may terminate at an
    /// indexed caller object root whose producer is a computed address; its arithmetic dependencies remain in the
    /// canonical relation graph but are not treated as additional call-argument aliases. Address calculations
    /// preserve coordinate provenance and never assert ExactBits or SameObject.
    std::vector<std::uint32_t> local_value_relation_indexes;
    /// Guard contexts aligned with the binding rows; UINT32_MAX denotes a binding with no known guard context.
    std::vector<std::uint32_t> context_ids;
    /// Weakest evidence among the represented argument bindings.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True only when every hop preserves one complete bit range and no cycle, unmapped value, or budget cut occurred.
    /// The strength field separately retains whether this exact route is must, may, or weaker evidence.
    bool exact_complete{};
    /// Stable bounded reason when the route cannot safely project every caller predicate to the queried object.
    std::string incomplete_reason;
};

/// Returns every contextual interpretation associated with one stable source node.
struct SemanticNodeViews final {
    /// Stable source identity that was queried.
    StableGlobalDfgNodeRef node;
    /// Exact-value group when the source node has proven full-width identity.
    std::optional<std::uint32_t> exact_value_group;
    /// Semantic quantity group when a supported propagation rule connected the source node.
    std::optional<std::uint32_t> semantic_domain;
    /// Object/type views associated with this value occurrence.
    std::vector<std::uint32_t> object_groups;
    /// Context facts that qualify this view; separate vector rows returned by the query are alternatives.
    /// Exact invocation routes include their ordered caller contexts plus local field contexts, while route strength
    /// retains whether this alternative is must or may.
    std::vector<std::uint32_t> contexts;
    /// One alternative caller-to-callee route, when this object view is reached through argument boundaries.
    /// Fully mapped routes may jointly apply their ordered contexts; incomplete routes are provenance only and their
    /// outer predicates must not be projected onto this node. The route strength is never upgraded by projection.
    std::optional<SemanticInvocationContextRoute> invocation_route;
    /// True when every discovered invocation-route alternative fit within the query's bounded route search.
    bool invocation_route_alternatives_complete{true};
    /// Bounded reason explaining why additional invocation alternatives may have been omitted.
    std::string invocation_route_incomplete_reason;
    /// Relation-table rows whose endpoint or boundary is this source occurrence.
    std::vector<std::uint32_t> relation_indexes;
    /// Field-table rows whose operation or contents endpoint is this source occurrence.
    std::vector<std::uint32_t> field_indexes;
    /// Current memory-state rows whose access point, reaching STORE, or value is this occurrence.
    std::vector<std::uint32_t> memory_state_fact_indexes;
    /// Points-to constraints touching this node as a pointer or supporting route.
    std::vector<std::uint32_t> points_to_fact_indexes;
    /// Escape constraints naming this node as a pointer or publishing boundary.
    std::vector<std::uint32_t> escape_fact_indexes;
    /// Type-use evidence rows directly constraining this source occurrence.
    std::vector<std::uint32_t> type_evidence_indexes;
    /// Explicit machine-use role rows whose subject or provenance is this source occurrence.
    std::vector<std::uint32_t> use_observation_indexes;
    /// Frontier rows that explain unresolved interpretations affecting this occurrence.
    std::vector<std::uint32_t> frontier_indexes;
    /// True when no specific interpretation was discovered but the source occurrence is indexed.
    bool explicitly_unknown{};
};

/// Describes one offset-based page for model queries with checked client-controlled limits.
struct SemanticQueryPage final {
    /// Zero-based row offset into a deterministic query result.
    std::uint64_t offset{};
    /// Maximum number of rows returned by one call.
    std::uint32_t limit{256U};
};

/// Returns one deterministic page of copied model facts and its complete matching-row count.
/// @tparam Fact Compact public fact type owned by the immutable model generation.
template <typename Fact>
struct SemanticFactPage final {
    /// Requested page offset after filtering and canonical ordering.
    std::uint64_t offset{};
    /// Total number of rows matching the query before pagination.
    std::uint64_t total_count{};
    /// Rows copied from the model for this page only.
    std::vector<Fact> rows;
};

/// Summarizes accessed byte coordinates without claiming that observed accesses reveal an object's full extent.
struct SemanticObservedAccessEnvelope final {
    /// Lowest signed owner-relative byte offset among the included physical memory accesses, when any exist.
    std::optional<std::int64_t> lowest_observed_offset;
    /// Highest exclusive end among the included static access bases; dynamic index terms can reach farther.
    std::optional<std::int64_t> highest_observed_access_end_exclusive;
    /// True when at least one contributing field has a runtime-dependent array/index term.
    bool has_dynamic_index_terms{};
    /// True when the static base/end envelope is representable; dynamic indexed reach is separately flagged and unbounded.
    bool summary_complete{};
    /// Exact allocation/object extent is absent unless independent machine evidence proves it; largest access alone
    /// is never promoted to a complete source layout size.
    std::optional<std::uint64_t> exact_object_extent_bytes;
};

/// Groups the self-contained parts of one candidate object view into page-bounded query results.
struct SemanticObjectGroupView final {
    /// Dense object-group identity selected by the caller.
    std::uint32_t id{};
    /// Root machine values that support this object interpretation.
    std::vector<std::uint32_t> root_occurrences;
    /// Related contextual object views; these do not imply type equality.
    std::vector<std::uint32_t> related_object_groups;
    /// Whether the view retains unresolved owner, field, or context dependencies.
    bool incomplete{};
    /// True when a recursive call component can reuse this abstract stack frame across dynamic activations.
    bool stack_activation_ambiguous{};
    /// Observed layout-shape candidate, if the view has at least one machine field observation.
    std::optional<std::uint32_t> observed_layout_shape;
    /// Machine-supported storage origin; absent when the root region or lifetime is not established.
    std::optional<SemanticObjectOrigin> origin;
    /// Interned region containing this object view, if the builder has machine-supported address evidence.
    std::optional<std::uint32_t> abstract_region;
    /// Compact access envelope computed over every owned field row, independent of the requested page.
    SemanticObservedAccessEnvelope observed_access_envelope;
    /// Page of actual field observations owned by this view.
    SemanticFactPage<SemanticFieldObservation> fields;
    /// Page of current memory-state facts applying at this object's field-access points.
    SemanticFactPage<SemanticMemoryStateFact> memory_state_facts;
    /// Points-to memberships introduced by this group's roots and pointer-valued fields.
    SemanticFactPage<SemanticPointsToFact> points_to_facts;
    /// Escape routes that publish or return pointers into this group's region.
    SemanticFactPage<SemanticEscapeFact> escape_facts;
    /// Page of relations touching this view's roots or fields.
    SemanticFactPage<SemanticRelationFact> relations;
    /// Page of type-use constraints attached to this view's roots or fields.
    SemanticFactPage<SemanticTypeEvidence> type_evidence;
    /// Page of unresolved dependencies attached to this view.
    SemanticFactPage<SemanticFrontier> frontiers;
};

/// Selects the root and hard work bounds for a finite recursive type-shape graph query.
struct SemanticRegularTypeGraphQuery final {
    /// Candidate object view whose field slots start the graph expansion.
    std::uint32_t root_group{};
    /// Optional caller or guard context; UINT32_MAX means include every compatible alternative.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Maximum contextual object-view states returned by this query.
    std::uint32_t maximum_nodes{256U};
    /// Maximum field-to-content/pointee transitions returned by this query.
    std::uint32_t maximum_edges{1024U};
    /// Maximum context-compatible machine type-use references attached to returned field routes.
    std::uint32_t maximum_type_evidence{4096U};
    /// Maximum pointer-variance alternatives examined and returned by this query.
    std::uint32_t maximum_type_constraints{1024U};
};

/// Identifies one contextual object-view state in a finite regular type-shape graph.
struct SemanticRegularTypeGraphNode final {
    /// Candidate object group represented by this graph node; this is not a nominal type identity.
    std::uint32_t object_group_id{};
    /// Contextual route represented by this state, or UINT32_MAX when alternatives are unconstrained.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Strength of the route used to reach this node from the selected root.
    SemanticEvidenceStrength path_strength{SemanticEvidenceStrength::must};
    /// Strongly connected component ID when this candidate shape participates in a recursive cycle.
    std::optional<std::uint32_t> recursive_component;
    /// Strongly connected component ID when pointee-shape constraints on this node form a recursive knot.
    std::optional<std::uint32_t> recursive_type_constraint_component;
};

/// States which evidence justifies one field-content route in a regular type-shape graph.
enum class SemanticRegularTypeGraphEdgeKind : std::uint8_t {
    /// A field observation exposes a contents value, but no candidate pointee view was recovered.
    field_contents,
    /// A points-to inclusion fact connects field contents to one possible target view or region.
    points_to_target,
    /// The exact field contents occurrence is also the root value of the containing object view.
    same_root_value,
};

/// Describes one field-content and optional points-to transition without equating the source and target views.
struct SemanticRegularTypeGraphEdge final {
    /// Index of the containing object-view state in the query-local node vector.
    std::uint32_t source_node_index{};
    /// Evidence class that justifies the contents, points-to, or exact root-value reference.
    SemanticRegularTypeGraphEdgeKind kind{SemanticRegularTypeGraphEdgeKind::field_contents};
    /// Index of the target object-view state, absent when no target group was recovered or the node cap was reached.
    std::optional<std::uint32_t> target_node_index;
    /// Target candidate group retained even when its contextual node could not be added within the node budget.
    std::optional<std::uint32_t> target_object_group;
    /// Source-model field observation that establishes this offset and access width.
    std::uint32_t field_index{};
    /// Value occurrence supplying the field contents, absent for address-only observations.
    std::optional<std::uint32_t> content_occurrence;
    /// Points-to row supporting the target, absent when the field has no known pointer target.
    std::optional<std::uint32_t> points_to_fact_index;
    /// Abstract target region when points-to analysis found one, even if it has no object-view node.
    std::optional<std::uint32_t> target_region_id;
    /// Context qualifying this field/target route, or UINT32_MAX when no context was recovered.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Local context of the original machine field reached through the projection chain. It stays separate from
    /// context_id because caller and source guards belong to different functions and are not one conjunction.
    std::optional<std::uint32_t> projection_source_context_id;
    /// Conservative route certainty after combining field and points-to evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True when the points-to target set can include unrepresented regions.
    bool target_set_open{true};
    /// Model-local indexes of compatible type-use facts about the field-content value on this route.
    std::vector<std::uint32_t> type_evidence_indexes;
};

/// States which structural variance rule applies to a represented pointer-target constraint.
enum class SemanticRegularTypeGraphVarianceKind : std::uint8_t {
    /// A read-only pointee use constrains the stored target to provide the loaded target's readable shape.
    read_covariant,
    /// A write-only pointee use reverses the requirement so the stored target can accept the loaded target's writes.
    write_contravariant,
};

/// Describes a contextual pointee-shape constraint without asserting value flow or nominal type identity.
struct SemanticRegularTypeGraphTypeConstraint final {
    /// Query-local node for the source pointee candidate; direction follows the selected variance rule.
    std::uint32_t source_node_index{};
    /// Query-local node for the destination pointee candidate; direction follows the selected variance rule.
    std::uint32_t destination_node_index{};
    /// Root type-assignability relation supporting this constraint and its nested field decomposition.
    std::uint32_t relation_index{};
    /// Points-to fact for the stored pointer value at this constraint level.
    std::uint32_t stored_points_to_fact_index{};
    /// Points-to fact for the loaded pointer value at this constraint level.
    std::uint32_t loaded_points_to_fact_index{};
    /// Upper-requirement use fact that establishes pointee read or write capability at this level.
    std::uint32_t capability_evidence_index{};
    /// Context in which the relation and both pointee candidates are compatible.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Variance rule selected from the loaded pointer's pointee capability.
    SemanticRegularTypeGraphVarianceKind variance{SemanticRegularTypeGraphVarianceKind::read_covariant};
    /// Weakest certainty of the relation, pointer targets, use requirement, and graph routes.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
    /// True when the stored pointer may have target alternatives outside this graph.
    bool stored_target_set_open{true};
    /// True when the loaded pointer may have target alternatives outside this graph.
    bool loaded_target_set_open{true};
    /// Points-to fact whose target is the normalized source node.
    std::uint32_t source_points_to_fact_index{};
    /// Points-to fact whose target is the normalized destination node.
    std::uint32_t destination_points_to_fact_index{};
    /// Parent constraint whose exact common field slot justifies this recursive decomposition; absent at the root.
    std::optional<std::uint32_t> parent_constraint_index;
    /// Source-side field observation supporting this nested constraint, absent at the root.
    std::optional<std::uint32_t> source_field_index;
    /// Destination-side field observation supporting this nested constraint, absent at the root.
    std::optional<std::uint32_t> destination_field_index;
    /// Source-side logical field value whose points-to target is constrained.
    std::optional<std::uint32_t> source_content_occurrence;
    /// Destination-side logical field value whose capability selected the nested variance.
    std::optional<std::uint32_t> destination_content_occurrence;
    /// Recursive-equation component when nested field constraints form a cycle through their parent links.
    std::optional<std::uint32_t> recursive_equation_component;
};

/// Records how one justified matching field slot decomposes a parent regular-type constraint.
struct SemanticRegularTypeGraphConstraintDependency final {
    /// Parent regular-type constraint whose corresponding field slots were compared.
    std::uint32_t source_constraint_index{};
    /// Existing or newly created child constraint for the pointer values in those fields.
    std::uint32_t destination_constraint_index{};
    /// Exact source-side field row establishing the common physical/logical field coordinates.
    std::uint32_t source_field_index{};
    /// Exact destination-side field row establishing the common physical/logical field coordinates.
    std::uint32_t destination_field_index{};
    /// Points-to membership for the pointer value in the normalized source field.
    std::uint32_t source_points_to_fact_index{};
    /// Points-to membership for the pointer value in the normalized destination field.
    std::uint32_t destination_points_to_fact_index{};
    /// Destination pointer use that selected the nested read or write variance.
    std::uint32_t capability_evidence_index{};
    /// Logical source field value whose pointee constraint is represented by this dependency.
    std::uint32_t source_content_occurrence{};
    /// Logical destination field value whose capability evidence supports this dependency.
    std::uint32_t destination_content_occurrence{};
    /// Context shared by the parent and both matching field routes.
    std::uint32_t context_id{std::numeric_limits<std::uint32_t>::max()};
    /// Weakest strength among the parent, both field routes, points-to targets, and capability evidence.
    SemanticEvidenceStrength strength{SemanticEvidenceStrength::unknown};
};

/// Returns a bounded finite graph of candidate object layouts and pointer-field targets.
struct SemanticRegularTypeGraph final {
    /// Semantic-model generation that owns every group, field, occurrence, and points-to handle below.
    std::string model_id;
    /// Query-local node index for the requested root object group.
    std::uint32_t root_node_index{};
    /// Contextual object-view states; recursive references point to existing indexes instead of expanding trees.
    std::vector<SemanticRegularTypeGraphNode> nodes;
    /// Field-to-content and field-to-pointee transitions with exact source fact indexes.
    std::vector<SemanticRegularTypeGraphEdge> edges;
    /// Directional pointee-shape requirements induced by pointer-valued field-slot assignability.
    std::vector<SemanticRegularTypeGraphTypeConstraint> type_constraints;
    /// Parent-to-child constraint dependencies produced by bounded recursive common-field decomposition.
    std::vector<SemanticRegularTypeGraphConstraintDependency> constraint_dependencies;
    /// Number of recursive strongly connected components in the returned graph.
    std::uint32_t recursive_component_count{};
    /// Number of recursive strongly connected components in the directed pointee-shape constraint graph.
    std::uint32_t recursive_type_constraint_component_count{};
    /// Number of recursive SCCs in the parent-to-child regular constraint equation graph.
    std::uint32_t recursive_constraint_equation_component_count{};
    /// Number of contextual group states dequeued during expansion.
    std::uint64_t traversed_group_states{};
    /// Number of compatible type-use fact references retained on field routes.
    std::uint32_t attached_type_evidence_count{};
    /// Number of contextual pointer-slot variance constraints retained by this query.
    std::uint32_t type_constraint_count{};
    /// Number of common-field candidate pairs examined while recursively decomposing constraints.
    std::uint64_t recursive_type_constraint_work_count{};
    /// Number of packed mapping rows retained temporarily to compare exact recursive field coordinates.
    std::uint32_t recursive_type_constraint_mapping_row_count{};
    /// False when the model or query work bounds leave part of the graph unresolved.
    bool complete{};
    /// Stable reason such as node_budget, edge_budget, or source_model_partial; empty when complete.
    std::string truncation_reason;
};

/// Returns the bounded descriptor and provenance pages for one structural layout candidate.
struct SemanticObservedLayoutShapeView final {
    /// Dense candidate identity in the owning ProgramSemanticModel generation.
    std::uint32_t id{};
    /// Whether every member object view is free of a known unresolved path or field frontier.
    bool all_member_groups_complete{};
    /// Byte-coordinate envelope across the canonical physical slots; this does not prove source allocation size.
    SemanticObservedAccessEnvelope observed_access_envelope;
    /// Canonical byte/bit slots with machine-use summaries.
    SemanticFactPage<SemanticObservedLayoutField> fields;
    /// Distinct object views that share this observed signature; membership does not imply SameType.
    SemanticFactPage<std::uint32_t> object_groups;
    /// Source field rows that support the signature, suitable for provenance expansion.
    SemanticFactPage<std::uint32_t> support_field_indexes;
};

/// Returns the bounded evidence needed to explain one stable source node to a client.
struct SemanticExplanation final {
    /// Durable source identity requested by the client.
    StableGlobalDfgNodeRef node;
    /// True when the stable reference resolves in this model generation; false means it is absent or stale.
    bool source_present{};
    /// Context-separated semantic views retained for the source node.
    std::vector<SemanticNodeViews> views;
    /// Relations directly involving the node or one of its field observations.
    SemanticFactPage<SemanticRelationFact> relations;
    /// Static-image reads directly requested by a LOAD node or referenced by this node's CALLIND target facts.
    SemanticFactPage<SemanticMachineDataReadFact> machine_data_reads;
    /// Indirect-call target alternatives directly owned by this CALLIND operation.
    SemanticFactPage<SemanticIndirectCallTargetFact> indirect_call_targets;
    /// Optional table[-1] metadata evidence associated with this CALLIND, if any address-point probe applied.
    SemanticFactPage<SemanticVirtualTableMetadataFact> virtual_table_metadata;
    /// Memory observations whose operation or payload is the requested node.
    SemanticFactPage<SemanticFieldObservation> fields;
    /// Current memory-state facts whose access, source STORE, or value references the requested node.
    SemanticFactPage<SemanticMemoryStateFact> memory_state_facts;
    /// Type-use constraints directly attached to the node.
    SemanticFactPage<SemanticTypeEvidence> type_evidence;
    /// Machine operand and boundary roles directly attached to the node.
    SemanticFactPage<SemanticUseObservation> use_observations;
    /// Unresolved dependencies directly attached to the node.
    SemanticFactPage<SemanticFrontier> frontiers;
};

/// Identifies one immutable semantic model that was durably published by the Class Recovery service.
/// The locator addresses the exact encoded bytes; model identity and counts let clients report the result without
/// keeping the full model resident after publication.
struct SemanticSnapshotPublication final {
    /// Stable semantic model identity computed from the canonical model content.
    std::string model_id;
    /// Content-addressed locator returned by the injected snapshot store.
    std::string locator;
    /// Number of bytes in the compact encoded generation committed by the store.
    std::uint64_t encoded_byte_count{};
    /// Number of source functions represented by this generation.
    std::uint64_t function_count{};
    /// Number of canonical source operation/value occurrences retained in this generation.
    std::uint64_t occurrence_count{};
    /// Whether the model contains no known analysis frontier under its recorded policy.
    bool complete{};
};

/// Stores immutable encoded PSM generations independently of Global DFG graph-body residency.
class ISemanticSnapshotStore;

/// Provides automatic whole-program semantic indexing over the existing isolated Global DFG service.
class IClassRecoveryService {
public:
    /// Releases a service implementation through the backend-independent contract.
    virtual ~IClassRecoveryService() = default;

    /// Builds one deterministic semantic model without caller-selected roots or family labels.
    /// @param global_dfg Coherent function-graph service used as the authoritative machine graph.
    /// @param program_identity Stable caller-supplied identity for the image or function corpus.
    /// @param policy Function, occurrence, access, work and cancellation limits for the staging generation.
    /// @param source_manifest Optional provider-established architecture and module mappings; absent mappings remain
    ///        unknown and never get guessed from function names or graph contents.
    /// @return Immutable value-only model whose references remain valid after graph bodies are released.
    /// @errors Returns invalid_argument for malformed policy/identity, resource_unavailable for a changing graph
    /// inventory, cancelled for explicit cancellation, and resource_unavailable when a hard work limit is reached.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> build(
        IGlobalDataFlowService& global_dfg, std::string_view program_identity,
        const ClassRecoveryBuildPolicy& policy = {},
        const SemanticProgramSourceManifest& source_manifest = {}) = 0;

    /// Builds, compactly encodes, and atomically publishes one whole-program model in the injected snapshot store.
    /// @param global_dfg Coherent Global DFG service used as the authoritative machine graph.
    /// @param program_identity Stable image or corpus identity included in the generated model ID.
    /// @param snapshot_store Artifact capability that owns durable byte limits and atomic generation visibility.
    /// @param policy Function, occurrence, work, and cancellation limits applied to build, encoding, and publication.
    /// @param source_manifest Provider-established architecture and module mappings; absent facts stay unknown.
    /// @return Compact publication metadata; the large model and encoded buffer are released before the result returns.
    /// @errors Propagates build/codec/store diagnostics; cancellation or failures before atomic store publication leave
    ///         existing generations untouched and do not return a locator for a partial generation.
    /// @sideeffects May commit one immutable content-addressed snapshot; it never changes Global DFG source revisions.
    [[nodiscard]] virtual Result<SemanticSnapshotPublication> build_and_publish_snapshot(
        IGlobalDataFlowService& global_dfg, std::string_view program_identity,
        ISemanticSnapshotStore& snapshot_store, const ClassRecoveryBuildPolicy& policy = {},
        const SemanticProgramSourceManifest& source_manifest = {}) = 0;

    /// Continues the value-only pointer dependency worklist of a partial generation without reacquiring graph bodies.
    /// @param partial_model Immutable generation returned by build or an earlier resume call.
    /// @param additional_work_items Maximum number of queued dependency rows to process in this delta pass.
    /// @return A new immutable generation with newly derived points-to and escape facts and any remaining work.
    /// @errors Returns invalid_argument for a stale/malformed generation, zero budget, or invalid pending dependency;
    ///         the input model is never modified and other unresolved analysis limits remain explicit in frontiers.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> resume_pending_dependencies(
        const ProgramSemanticModel& partial_model, std::uint64_t additional_work_items) = 0;

    /// Reprojects a machine-derived model with a complete replacement set of reversible client hypotheses.
    /// @param machine_model Immutable model whose machine observations and graph identities remain authoritative.
    /// @param hypotheses Full active hypothesis set for the derived generation; an empty span removes all client input.
    /// @return New immutable model containing separately marked hypothesis rows and rebuilt query postings.
    /// @errors Returns invalid_argument for stale source references, conflicting hypothesis shapes, duplicate IDs,
    ///         invalid field ranges, or a malformed source model; the input model is never modified.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> apply_user_hypotheses(
        const ProgramSemanticModel& machine_model,
        std::span<const SemanticUserHypothesis> hypotheses) = 0;

    /// Resolves one durable node reference to all supported contexts and semantic views.
    /// @param model Immutable model generation that owns the requested result.
    /// @param node Stable identity previously issued for this program input.
    /// @return Context-separated views with exact caller-to-callee route provenance, or an empty vector when the
    ///         body/content anchor is not in this model. Incomplete routes remain provenance and do not project
    ///         outer caller contexts onto the queried object.
    /// @errors Returns invalid_argument for malformed digests and resource_exhausted for an invalid page limit.
    [[nodiscard]] virtual Result<std::vector<SemanticNodeViews>> find_node_views(
        const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node,
        SemanticQueryPage page = {}) const = 0;

    /// Resolves a persisted function-local node reference back to the exact current Global DFG graph revision.
    /// The implementation acquires one scoped graph lease, verifies the complete content digest against the model,
    /// and returns only a graph-qualified reference; no graph-body handle escapes this call.
    /// @param model Immutable semantic generation that issued the content-qualified node identity.
    /// @param node Durable function-local operation or value reference previously returned for this generation.
    /// @param global_dfg Source service from which the exact function body is reloaded.
    /// @return Current graph-version-qualified reference suitable for a subsequent bounded Global DFG query.
    /// @errors Returns invalid_argument when the reference is malformed or absent from the model, conflict when the
    ///         reloaded body no longer matches the model's content identity, and forwards lease/storage failures.
    [[nodiscard]] virtual Result<GlobalDfgNodeRef> resolve_source_node(
        const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node,
        const IGlobalDataFlowService& global_dfg) const = 0;

    /// Resolves one object-group identity to its fields, type-use constraints, relations, and frontiers.
    /// @param model Immutable model generation owning the requested group and all provenance handles.
    /// @param group_id Dense object-group identity from this model.
    /// @param page Common offset and maximum result size applied independently to each fact category.
    /// @return Group header plus bounded evidence pages, or invalid_argument when group_id is absent.
    /// @errors Returns invalid_argument for an invalid page or out-of-range group identity.
    [[nodiscard]] virtual Result<SemanticObjectGroupView> get_group(
        const ProgramSemanticModel& model, std::uint32_t group_id,
        SemanticQueryPage page = {}) const = 0;

    /// Expands candidate object views into a bounded finite graph of field contents and possible pointee views.
    /// @param model Immutable semantic generation owning all referenced facts.
    /// @param query Root group, optional context, and strict graph node/edge/type-use budgets.
    /// @return Context-qualified graph whose recursive references point to existing nodes; its edges retain field
    /// and points-to provenance plus references to compatible field-content type-use facts; no edge implies SameType
    /// or SameObject.
    /// @errors Returns invalid_argument for a stale model index, invalid root/context, or a zero/oversized budget.
    [[nodiscard]] virtual Result<SemanticRegularTypeGraph> query_regular_type_graph(
        const ProgramSemanticModel& model, SemanticRegularTypeGraphQuery query) const = 0;

    /// Resolves an observed-layout shape into bounded descriptors, members, and supporting machine field rows.
    /// @param model Immutable semantic generation owning the selected shape and all returned handles.
    /// @param shape_id Dense layout-shape identity from this model generation.
    /// @param page Common offset and limit applied independently to descriptors, object groups, and support rows.
    /// @return Shape summary plus deterministic evidence pages, or invalid_argument for a missing shape/page.
    /// @errors Returns invalid_argument for invalid page, shape identity, or stale/malformed model query indexes.
    [[nodiscard]] virtual Result<SemanticObservedLayoutShapeView> get_observed_layout_shape(
        const ProgramSemanticModel& model, std::uint32_t shape_id,
        SemanticQueryPage page = {}) const = 0;

    /// Queries field observations across the model or narrows them to one group and/or node occurrence.
    /// @param model Immutable model generation whose compact field table is queried.
    /// @param group_id Optional owner group filter.
    /// @param occurrence Optional operation or content occurrence filter.
    /// @param page Offset and maximum result size for the deterministic filtered sequence.
    /// @return Matching field observations and their pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or filter handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticFieldObservation>> query_fields(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> group_id = std::nullopt,
        std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries machine-use roles across the model or for one subject, operation, or boundary occurrence.
    /// @param model Immutable semantic generation whose explicit use-role table is queried.
    /// @param occurrence Optional subject/provenance/related value occurrence restriction.
    /// @param page Offset and maximum row count for the deterministic filtered sequence.
    /// @return Matching role observations and their pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or occurrence handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticUseObservation>> query_use_observations(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries current memory-state facts globally or by owner group/access/source/value occurrence.
    /// @param model Immutable semantic generation whose state facts are queried.
    /// @param group_id Optional candidate owner group restriction.
    /// @param occurrence Optional access, reaching STORE, or stored-value occurrence restriction.
    /// @param page Offset and maximum result size for the deterministic filtered sequence.
    /// @return Matching state facts and the complete pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page, group, or occurrence handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticMemoryStateFact>> query_memory_state_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> group_id = std::nullopt,
        std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Classifies overlap between two field observations without inferring source-language type compatibility.
    /// @param model Immutable semantic generation that owns the field and abstract-region handles.
    /// @param left_field_index First physical memory access in the generation's field table.
    /// @param right_field_index Second physical memory access in the generation's field table.
    /// @return Exact, partial, possible, disjoint, or unresolved byte-range alias evidence with bit mappings.
    /// @errors Returns invalid_argument for a stale model index or either field handle.
    [[nodiscard]] virtual Result<SemanticMemoryAliasResult> query_memory_alias(
        const ProgramSemanticModel& model, std::uint32_t left_field_index,
        std::uint32_t right_field_index) const = 0;

    /// Materializes a session-local Global DFG overlay from exact process-global/TLS fields, bounded local-frame
    /// fields, and trusted no-write facts.
    /// @param model Immutable semantic generation supplying stable region identities and field coordinates.
    /// @param global_dfg Current graph service whose matching body revisions will own the returned access handles.
    /// @param session_identity Nonempty analysis-session identifier used to isolate query caches and telemetry.
    /// @return Immutable overlay bound to the model's target snapshot. Ambiguous, dynamic, cross-function, or open
    ///         stack-field bindings are omitted. An exact stack field, including one in a recursive function, is
    ///         scoped to its owning function and root query; Global DFG refuses to carry it into another activation
    ///         without an exact pointer-argument rebasing. Stack bindings are capped and omitted rows are counted.
    ///         Exact external memory no-write contracts are included as direct-call facts. TLS coordinates name a
    ///         per-thread template, not one runtime thread.
    /// @errors Returns invalid_argument for a stale/malformed model or empty session identity, conflict when the
    ///         model and graph service revisions differ, and propagates graph-lease acquisition failures.
    [[nodiscard]] virtual Result<std::shared_ptr<const GlobalDfgQueryAnalysisMemoryOverlay>>
    create_memory_region_overlay(const ProgramSemanticModel& model, IGlobalDataFlowService& global_dfg,
                                 std::string_view session_identity) const = 0;

    /// Queries possible pointer targets globally or for a particular pointer occurrence.
    /// @param model Immutable semantic generation whose inclusion facts are queried.
    /// @param occurrence Optional pointer or provenance occurrence restriction.
    /// @param page Offset and maximum row count for the deterministic filtered sequence.
    /// @return Matching points-to rows with a complete pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page, occurrence, or stale query index.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticPointsToFact>> query_points_to_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries possible region escapes globally or by region, pointer value, or boundary occurrence.
    /// @param model Immutable semantic generation whose escape facts are queried.
    /// @param region_id Optional abstract region restriction.
    /// @param occurrence Optional pointer or publishing boundary occurrence restriction.
    /// @param page Offset and maximum row count for the deterministic filtered sequence.
    /// @return Matching escape rows with a complete pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or filter handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticEscapeFact>> query_escape_facts(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> region_id = std::nullopt,
        std::optional<std::uint32_t> occurrence = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries semantic relations touching one occurrence, optionally narrowed to a relation category.
    /// @param model Immutable model generation whose relation table is queried.
    /// @param occurrence Optional source, destination, or boundary occurrence filter.
    /// @param kind Optional typed relation filter.
    /// @param page Offset and maximum result size for the deterministic filtered sequence.
    /// @return Matching relation facts and their pre-pagination count.
    /// @errors Returns invalid_argument for an invalid page or occurrence handle.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticRelationFact>> query_relations(
        const ProgramSemanticModel& model, std::optional<std::uint32_t> occurrence = std::nullopt,
        std::optional<SemanticRelationKind> kind = std::nullopt,
        SemanticQueryPage page = {}) const = 0;

    /// Queries the exact call argument and return substitutions qualified by one imported caller context.
    /// @param model Immutable semantic generation owning the context, relation rows, and compact query postings.
    /// @param context_id Dense typed guard/invocation context used by the binding relation rows.
    /// @param page Offset and maximum result count for the deterministic context-local binding sequence.
    /// @return Bounded primary call-binding relations and their complete matching-row count.
    /// @errors Returns invalid_argument for an invalid page, context handle, or stale model query index.
    [[nodiscard]] virtual Result<SemanticFactPage<SemanticRelationFact>> query_context_call_bindings(
        const ProgramSemanticModel& model, std::uint32_t context_id,
        SemanticQueryPage page = {}) const = 0;

    /// Produces a bounded explanation of one durable node, including positive facts and unresolved frontiers.
    /// @param model Immutable model generation with the source node and evidence.
    /// @param node Stable source reference to explain.
    /// @param page Common offset and limit used for each explanation fact category.
    /// @return Context-separated views and bounded evidence rows for this node.
    /// @errors Returns invalid_argument for malformed query inputs and resource_exhausted for an invalid page.
    [[nodiscard]] virtual Result<SemanticExplanation> explain(
        const ProgramSemanticModel& model, const StableGlobalDfgNodeRef& node,
        SemanticQueryPage page = {}) const = 0;

    /// Propagates explicit semantic labels through only the relation categories approved by the caller.
    /// @param model Immutable machine-derived generation used to resolve the seed and proof relations.
    /// @param seeds Nonempty client-owned labels attached to valid source occurrences and optional contexts.
    /// @param policy Exact/domain/object/type propagation switches; false switches never infer a relation.
    /// @return Deterministic overlay whose bindings retain the originating seed and propagation relation.
    /// @errors Returns invalid_argument for stale model IDs, empty labels, or out-of-range occurrence/context IDs.
    [[nodiscard]] virtual Result<SemanticTagOverlay> build_tag_overlay(
        const ProgramSemanticModel& model, std::span<const SemanticTagSeed> seeds,
        const SemanticTagPropagationPolicy& policy = {}) const = 0;

    /// Encodes one model in the human-readable JSON diagnostic representation.
    /// @param model Complete or partial immutable semantic model to serialize.
    /// @param is_cancelled Optional nonblocking probe checked before validation, at bounded table rows, and during JSON
    ///                     output. It must not block or reenter the service.
    /// @return Deterministic versioned JSON bytes, without source graph pointers or machine payloads.
    /// @errors Returns cancelled when the probe requests a stop, invalid_argument for noncanonical handles or a
    ///         throwing probe, and resource_unavailable for oversized data.
    [[nodiscard]] virtual Result<std::string> encode_snapshot(
        const ProgramSemanticModel& model, const std::function<bool()>& is_cancelled = {}) const = 0;

    /// Encodes one model as the compact binary table format intended for durable snapshot publication.
    /// @param model Complete or partial immutable semantic model to serialize.
    /// @param is_cancelled Optional nonblocking probe checked before validation, between bounded table rows, and during
    ///                     binary output. It must not block or reenter the service.
    /// @return Versioned CBOR table-container bytes with a checksummed offset directory and no graph payloads.
    /// @errors Returns cancelled, invalid_argument for invalid model facts/text, and resource_unavailable for limits.
    [[nodiscard]] virtual Result<std::string> encode_compact_snapshot(
        const ProgramSemanticModel& model, const std::function<bool()>& is_cancelled = {}) const = 0;

    /// Decodes and validates one durable semantic model snapshot.
    /// @param encoded_snapshot Versioned JSON diagnostic or compact binary bytes returned by this service.
    /// @param is_cancelled Optional nonblocking probe checked before parsing, during JSON/CBOR parser events, and at
    ///                     bounded reconstructed-table rows. It must not block or reenter the service.
    /// @return Immutable validated model generation.
    /// @errors Returns cancelled when the probe requests a stop, invalid_argument for malformed, stale, unsupported
    ///         schema/container data or a throwing probe, and resource_unavailable when the snapshot exceeds the byte
    ///         limit.
    [[nodiscard]] virtual Result<std::shared_ptr<const ProgramSemanticModel>> decode_snapshot(
        std::string_view encoded_snapshot, const std::function<bool()>& is_cancelled = {}) const = 0;
};

/// Bounds one durable artifact repository without coupling the contract to a filesystem implementation.
struct SemanticSnapshotStoreLimits final {
    /// Maximum encoded snapshot size accepted by one publication or load operation.
    std::size_t maximum_snapshot_bytes{256U * 1024U * 1024U};
    /// Maximum aggregate snapshot payload bytes plus preexisting untracked payload bytes in a file-backed repository.
    std::uint64_t maximum_store_bytes{4ULL * 1024ULL * 1024ULL * 1024ULL};
};

/// Writes one snapshot sequentially while permitting bounded rewrites of already-emitted format headers.
/// Implementations must reject patches that extend beyond the current output length and must enforce their byte cap.
class ISemanticSnapshotOutput {
public:
    /// Releases the sink through its store-owned implementation.
    virtual ~ISemanticSnapshotOutput() = default;

    /// Appends exact encoded bytes without text interpretation or normalization.
    /// @param bytes Next contiguous bytes in the snapshot's canonical byte order.
    /// @return Success after the bytes have been accepted by the bounded sink.
    /// @errors Returns resource_unavailable when the output limit or backing storage rejects the write.
    [[nodiscard]] virtual Result<void> append(std::string_view bytes) = 0;

    /// Rewrites a range that was already appended, for fixed metadata finalized after the payload.
    /// @param offset Zero-based byte offset of the first byte to replace.
    /// @param bytes Replacement bytes; the range must end at or before bytes_written().
    /// @return Success when the complete range was overwritten.
    /// @errors Returns invalid_argument for an out-of-range patch and resource_unavailable for I/O failures.
    [[nodiscard]] virtual Result<void> patch(std::uint64_t offset, std::string_view bytes) = 0;

    /// Reports the append-only high-water mark, excluding rewrites of existing bytes.
    /// @return Number of exact snapshot bytes accepted so far.
    [[nodiscard]] virtual std::uint64_t bytes_written() const noexcept = 0;
};

/// Stores immutable encoded PSM generations independently of Global DFG graph-body residency.
/// Implementations return content-addressed locators, validate bytes against the locator on reload, and make each
/// complete generation visible atomically. Semantic schema validation remains the responsibility of the codec.
class ISemanticSnapshotStore {
public:
    /// Destroys the capability through the owning storage implementation.
    virtual ~ISemanticSnapshotStore() = default;

    /// Publishes one bounded encoded snapshot as an immutable generation.
    /// @param encoded_snapshot Versioned JSON diagnostic or compact binary bytes returned by IClassRecoveryService.
    /// @param is_cancelled Optional nonblocking cancellation probe; it may be called before storage work, while waiting
    ///                     for cross-process repository access, during one-time legacy quota migration, and immediately before
    ///                     atomic publication. It must not reenter this store.
    /// @return Stable content-addressed locator that can be used in a later load or erase operation.
    /// @errors Returns invalid_argument for an empty payload, invalid limits, or a throwing cancellation probe;
    ///         cancelled for requested cancellation, resource_unavailable for a byte budget or I/O failure, and
    ///         conflict only if a content-address collision is detected.
    [[nodiscard]] virtual Result<std::string> publish_snapshot(
        std::string_view encoded_snapshot, const std::function<bool()>& is_cancelled = {}) = 0;

    /// Publishes bytes produced directly into bounded store-owned staging rather than a caller-owned whole-snapshot buffer.
    /// @param produce Synchronous producer that appends canonical bytes and may patch only an already-emitted header.
    ///                 The callback is invoked once and must not reenter this store.
    /// @param is_cancelled Optional nonblocking cancellation probe forwarded while waiting and before commit; the
    ///                     producer remains responsible for polling it at bounded serialization intervals.
    /// @return Stable content-addressed locator for the exact produced byte sequence.
    /// @errors Returns invalid_argument for an empty producer or invalid limits, cancelled for requested cancellation,
    ///         resource_unavailable for size/quota/I/O failures, and conflict for an existing locator mismatch.
    /// @sideeffects Writes a bounded transient staging file and atomically publishes at most one immutable generation;
    ///              any pre-commit failure removes unpublished staging and releases its quota reservation.
    [[nodiscard]] virtual Result<std::string> publish_snapshot_stream(
        const std::function<Result<void>(ISemanticSnapshotOutput&)>& produce,
        const std::function<bool()>& is_cancelled = {}) = 0;

    /// Loads and verifies one previously published immutable generation.
    /// @param locator Stable content-addressed locator previously returned by publish_snapshot.
    /// @return Encoded bytes whose SHA-256 digest matches the locator; callers decode the semantic schema separately.
    /// @errors Returns invalid_argument for a malformed locator or oversized stored bytes, resource_unavailable for a
    ///         missing artifact or I/O failure, and parse_failure when stored bytes no longer match their locator.
    [[nodiscard]] virtual Result<std::string> load_snapshot(std::string_view locator) const = 0;

    /// Removes one immutable generation so its occupied bytes become available to later publications.
    /// @param locator Stable content-addressed locator previously returned by publish_snapshot.
    /// @return Success when the generation has been removed; removing a missing generation is idempotent.
    /// @errors Returns invalid_argument for a malformed locator and resource_unavailable for an I/O failure.
    [[nodiscard]] virtual Result<void> erase_snapshot(std::string_view locator) = 0;
};

} // namespace recode::core::contracts
