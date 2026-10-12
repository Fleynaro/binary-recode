// Module purpose: This module declares the revision-stamped, read-only project query surface, including candidate
// support, selection holes, and per-resource semantic authority. It keeps shared callers independent of runtime
// infrastructure so implementations can be composed or replaced without changing the core interface.
export module recode.core.contracts.project_query;

import std;
import recode.core.address;
import recode.core.address_range;
import recode.core.data_object;
import recode.core.function;
import recode.core.identifiers;
import recode.core.instruction;
import recode.core.memory_region;
import recode.core.reference;
import recode.core.symbol;
import recode.core.data_type;
import recode.core.hypothesis;
import recode.core.function_candidates;
import recode.core.high_pcode_graph;
import recode.core.abi_call_endpoints;
import recode.core.type_relations;
import recode.core.struct_field;

export namespace recode::core::contracts {

/// Selects one exact canonical row or scoped query family that an analyzer can observe in the project model.
enum class ProjectModelPartitionKind : std::uint8_t {
    /// One function as returned by `IProjectQuery::function_at` for its exact entry address.
    function_entry,
    /// One instruction as returned by `IProjectQuery::instruction_at` for its exact address.
    instruction_address,
    /// Every instruction returned by `IProjectQuery::instructions_in` for one normalized range set.
    instruction_range,
    /// Every reference returned by `IProjectQuery::references_from` for one exact source address.
    references_from
};

/// Names one exact project-model row or bounded logical query for currentness checks.
struct ProjectModelPartition final {
    /// Row family whose canonical query result is read.
    ProjectModelPartitionKind kind{ProjectModelPartitionKind::function_entry};
    /// Exact function entry, instruction address, or reference source selected by `kind`.
    Address address;
    /// Normalized inclusive ranges selected by `instruction_range`; empty for all other kinds.
    std::vector<AddressRange> ranges;

    /// Supports stable equality checks for decoded and constructed partition scopes.
    friend bool operator==(const ProjectModelPartition&, const ProjectModelPartition&) = default;
};

/// Selects one complete project-model collection whose membership and rows affect an analyzer result.
enum class ProjectModelEnumerationKind : std::uint8_t {
    /// Every function returned by the pinned project query.
    functions,
    /// Every instruction returned by the pinned project query.
    instructions,
    /// Every data object returned by the pinned project query.
    data_objects,
    /// Every symbol returned by the pinned project query.
    symbols,
    /// Every mapped memory region returned by the pinned project query.
    memory_regions,
    /// Every data-type descriptor returned by the pinned project query.
    data_types,
    /// Every generated type-file binding returned by the pinned project query.
    data_type_files
};

/// Names one whole-project collection read without tying it to a global revision number.
struct ProjectModelEnumeration final {
    /// Collection family whose full membership and row contents were read.
    ProjectModelEnumerationKind kind{ProjectModelEnumerationKind::functions};

    /// Supports exact equality between a declared read and its decoded canonical key.
    friend bool operator==(const ProjectModelEnumeration&, const ProjectModelEnumeration&) = default;
};

/// Maximum number of owned project rows a provider may return in one enumeration page.
inline constexpr std::size_t maximum_project_model_enumeration_page_size{64U};

/// Maximum row count a whole-collection currentness fingerprint may normalize.
inline constexpr std::size_t maximum_project_model_enumeration_rows{4096U};

/// Maximum rows a scoped instruction/reference fingerprint may traverse.
inline constexpr std::size_t maximum_project_model_partition_rows{4096U};

/// Holds one bounded page from an exact range or source-address project-model query.
struct ProjectModelPartitionPage final {
    /// Scoped query family whose rows are returned by this page.
    ProjectModelPartitionKind kind{ProjectModelPartitionKind::instruction_range};
    /// Zero-based position of the first row in the complete scoped query result.
    std::size_t offset{};
    /// Total matching rows in the pinned query revision.
    std::size_t total_count{};
    /// Owned rows selected by the scoped query family.
    std::variant<std::vector<Instruction>, std::vector<Reference>> rows{std::vector<Instruction>{}};
};

/// Validates exact page identity, family, total, and complete coverage for a scoped project-model read.
/// @param page Provider result whose identity, offset, and row count are checked.
/// @param expected_kind Scoped query family requested by the analyzer.
/// @param expected_offset Zero-based page offset requested from the provider.
/// @param requested_limit Maximum row count passed to the provider.
/// @param expected_total Optional stable total reported by a previous page.
/// @return Success for an exact bounded page, or a diagnostic for malformed identity or shape.
[[nodiscard]] inline Result<void>
validate_project_model_partition_page(const ProjectModelPartitionPage& page, ProjectModelPartitionKind expected_kind,
                                      std::size_t expected_offset, std::size_t requested_limit,
                                      std::optional<std::size_t> expected_total = std::nullopt) {
    if (requested_limit == 0U || requested_limit > maximum_project_model_enumeration_page_size)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A scoped project-model page limit must be from 1 through 64"));
    if ((expected_kind != ProjectModelPartitionKind::instruction_range &&
         expected_kind != ProjectModelPartitionKind::references_from) ||
        page.kind != expected_kind || page.offset != expected_offset ||
        (expected_total && page.total_count != *expected_total) || page.offset > page.total_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Scoped project-model page identity or total is inconsistent"));
    const auto row_count = std::visit(
        [&](const auto& values) -> std::optional<std::size_t> {
            using Rows = std::remove_cvref_t<decltype(values)>;
            const bool matches = expected_kind == ProjectModelPartitionKind::instruction_range
                                     ? std::is_same_v<Rows, std::vector<Instruction>>
                                     : std::is_same_v<Rows, std::vector<Reference>>;
            return matches ? std::optional<std::size_t>{values.size()} : std::nullopt;
        },
        page.rows);
    if (!row_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Scoped project-model page returned the wrong row family"));
    const auto expected_count = std::min(requested_limit, page.total_count - page.offset);
    if (*row_count != expected_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Scoped project-model page is incomplete or exceeds its limit"));
    return {};
}

/// Holds one bounded, identity-ordered page from a complete project-model enumeration.
struct ProjectModelEnumerationPage final {
    /// Collection family whose rows are returned by this page.
    ProjectModelEnumerationKind kind{ProjectModelEnumerationKind::functions};
    /// Zero-based position of the first row in the complete stable collection.
    std::size_t offset{};
    /// Total rows reported for the pinned collection; every page must agree on this value.
    std::size_t total_count{};
    /// Owned rows for exactly one collection family, selected by `kind`.
    std::variant<std::vector<FunctionSnapshot>, std::vector<Instruction>, std::vector<DataObject>, std::vector<Symbol>,
                 std::vector<MemoryRegion>, std::vector<DataTypeDescriptor>, std::vector<DataTypeFileBinding>>
        rows{std::vector<FunctionSnapshot>{}};
};

/// Validates the shape and exact coverage of one project-model enumeration page.
/// @param page Provider result whose identity, offset, and row count are checked.
/// @param expected_kind Collection family requested by the caller.
/// @param expected_offset Zero-based position requested by the caller.
/// @param requested_limit Maximum row count passed to the provider.
/// @param expected_total Optional total returned by an earlier page from the same pinned snapshot.
/// @return Success for a correctly shaped complete page, or a corruption/argument diagnostic.
[[nodiscard]] inline Result<void> validate_project_model_enumeration_page(
    const ProjectModelEnumerationPage& page, ProjectModelEnumerationKind expected_kind, std::size_t expected_offset,
    std::size_t requested_limit, std::optional<std::size_t> expected_total = std::nullopt) {
    if (requested_limit == 0U || requested_limit > maximum_project_model_enumeration_page_size)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "A project-model enumeration page limit must be from 1 through 64"));
    if (page.kind != expected_kind || page.offset != expected_offset ||
        (expected_total && page.total_count != *expected_total) || page.offset > page.total_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model enumeration page identity or total is inconsistent"));

    const auto row_count = std::visit(
        [&](const auto& values) -> std::optional<std::size_t> {
            using Rows = std::remove_cvref_t<decltype(values)>;
            bool matches{};
            switch (expected_kind) {
                case ProjectModelEnumerationKind::functions:
                    matches = std::is_same_v<Rows, std::vector<FunctionSnapshot>>;
                    break;
                case ProjectModelEnumerationKind::instructions:
                    matches = std::is_same_v<Rows, std::vector<Instruction>>;
                    break;
                case ProjectModelEnumerationKind::data_objects:
                    matches = std::is_same_v<Rows, std::vector<DataObject>>;
                    break;
                case ProjectModelEnumerationKind::symbols:
                    matches = std::is_same_v<Rows, std::vector<Symbol>>;
                    break;
                case ProjectModelEnumerationKind::memory_regions:
                    matches = std::is_same_v<Rows, std::vector<MemoryRegion>>;
                    break;
                case ProjectModelEnumerationKind::data_types:
                    matches = std::is_same_v<Rows, std::vector<DataTypeDescriptor>>;
                    break;
                case ProjectModelEnumerationKind::data_type_files:
                    matches = std::is_same_v<Rows, std::vector<DataTypeFileBinding>>;
                    break;
                default:
                    break;
            }
            return matches ? std::optional<std::size_t>{values.size()} : std::nullopt;
        },
        page.rows);
    if (!row_count)
        return std::unexpected(
            Error::make(DiagnosticCode::event_corrupt, "Project-model enumeration page returned the wrong row family"));

    const auto expected_count = std::min(requested_limit, page.total_count - page.offset);
    if (*row_count != expected_count)
        return std::unexpected(Error::make(DiagnosticCode::event_corrupt,
                                           "Project-model enumeration page is incomplete or exceeds its limit"));
    return {};
}

/// Encodes one project-model collection as a stable, versioned analyzer partition key.
/// @param enumeration Collection whose complete contents the analyzer observed.
/// @return Canonical key, or an error for an unknown collection family.
[[nodiscard]] inline Result<std::string>
encode_project_model_enumeration_key(const ProjectModelEnumeration& enumeration) {
    std::string_view collection;
    switch (enumeration.kind) {
        case ProjectModelEnumerationKind::functions:
            collection = "functions";
            break;
        case ProjectModelEnumerationKind::instructions:
            collection = "instructions";
            break;
        case ProjectModelEnumerationKind::data_objects:
            collection = "data-objects";
            break;
        case ProjectModelEnumerationKind::symbols:
            collection = "symbols";
            break;
        case ProjectModelEnumerationKind::memory_regions:
            collection = "memory-regions";
            break;
        case ProjectModelEnumerationKind::data_types:
            collection = "data-types";
            break;
        case ProjectModelEnumerationKind::data_type_files:
            collection = "data-type-files";
            break;
        default:
            return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                               "Project-model enumeration has an unknown collection family"));
    }
    return "project-model-enumeration.v1" + std::to_string(collection.size()) + ":" + std::string{collection};
}

/// Decodes a project-model collection key and rejects aliases or trailing bytes.
/// @param key Versioned stable key supplied by an analyzer read declaration.
/// @return Exact collection family, or a diagnostic for malformed or unsupported keys.
[[nodiscard]] inline Result<ProjectModelEnumeration> decode_project_model_enumeration_key(std::string_view key) {
    constexpr std::string_view prefix{"project-model-enumeration.v1"};
    constexpr std::size_t maximum_key_bytes{128U};
    if (key.size() > maximum_key_bytes || !key.starts_with(prefix))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument,
                        "Project-model enumeration key has an unknown version or exceeds its limit"));
    const std::string original_key{key};
    key.remove_prefix(prefix.size());
    const auto separator = key.find(':');
    if (separator == std::string_view::npos || separator == 0U)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model enumeration key is malformed"));
    const auto length_text = key.substr(0U, separator);
    std::size_t length{};
    const auto [end, error] = std::from_chars(length_text.data(), length_text.data() + length_text.size(), length);
    if (error != std::errc{} || end != length_text.data() + length_text.size() ||
        (length_text.size() > 1U && length_text.front() == '0'))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model enumeration length is not canonical"));
    key.remove_prefix(separator + 1U);
    if (length != key.size())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Project-model enumeration key has trailing or missing bytes"));

    ProjectModelEnumerationKind kind;
    if (key == "functions")
        kind = ProjectModelEnumerationKind::functions;
    else if (key == "instructions")
        kind = ProjectModelEnumerationKind::instructions;
    else if (key == "data-objects")
        kind = ProjectModelEnumerationKind::data_objects;
    else if (key == "symbols")
        kind = ProjectModelEnumerationKind::symbols;
    else if (key == "memory-regions")
        kind = ProjectModelEnumerationKind::memory_regions;
    else if (key == "data-types")
        kind = ProjectModelEnumerationKind::data_types;
    else if (key == "data-type-files")
        kind = ProjectModelEnumerationKind::data_type_files;
    else
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported, "Project-model enumeration collection is not supported"));

    const ProjectModelEnumeration decoded{kind};
    const auto canonical_key = encode_project_model_enumeration_key(decoded);
    if (!canonical_key || *canonical_key != original_key)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model enumeration key is not canonical"));
    return decoded;
}

/// Encodes one exact project-model row or scoped query as a versioned, length-framed stable key.
/// @param partition Exact row, normalized instruction range, or reference source observed by an analyzer.
/// @return Canonical key suitable for `AnalyzerPartitionRead::stable_key`, or an error for an invalid/oversized scope.
[[nodiscard]] inline Result<std::string> encode_project_model_partition_key(const ProjectModelPartition& partition) {
    std::string_view kind;
    switch (partition.kind) {
        case ProjectModelPartitionKind::function_entry:
            kind = "function-entry";
            break;
        case ProjectModelPartitionKind::instruction_address:
            kind = "instruction-address";
            break;
        case ProjectModelPartitionKind::instruction_range:
            kind = "instruction-range";
            break;
        case ProjectModelPartitionKind::references_from:
            kind = "references-from";
            break;
        default:
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Project-model partition has an unknown row family"));
    }
    std::string key{"project-model-partition.v1"};
    const auto append = [&key](std::string_view value) {
        const auto length = std::to_string(value.size());
        if (key.size() > 4096U || length.size() + 1U > 4096U - key.size() ||
            value.size() > 4096U - key.size() - length.size() - 1U)
            return false;
        key += length;
        key.push_back(':');
        key.append(value);
        return true;
    };
    if (!append(kind))
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "Project-model partition key exceeds its size limit"));
    if (partition.kind == ProjectModelPartitionKind::instruction_range) {
        if (!partition.address.space.empty() || partition.address.offset != 0U ||
            partition.ranges.size() > maximum_project_model_partition_rows)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition has an invalid scope"));
        AddressRangeSet normalized;
        for (const auto& range : partition.ranges) {
            if (range.start.space.empty() || range.start.space.name().size() > 4096U ||
                range.start.space != range.end.space || range.start.offset > range.end.offset)
                return std::unexpected(
                    Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition has an invalid range"));
            normalized.add(range);
        }
        if (normalized.ranges() != partition.ranges)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition is not normalized"));
        if (!append(std::to_string(partition.ranges.size())))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Project-model partition key exceeds its size limit"));
        for (const auto& range : partition.ranges) {
            if (!append(range.start.space.name()) || !append(std::to_string(range.start.offset)) ||
                !append(std::to_string(range.end.offset)))
                return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                                   "Project-model partition key exceeds its size limit"));
        }
    } else {
        if (!partition.ranges.empty() || partition.address.space.empty() ||
            partition.address.space.name().size() > 4096U)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Project-model partition requires one exact address"));
        if (!append(partition.address.space.name()) || !append(std::to_string(partition.address.offset)))
            return std::unexpected(Error::make(DiagnosticCode::resource_unavailable,
                                               "Project-model partition key exceeds its size limit"));
    }
    if (key.size() > 4096U)
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "Project-model partition key exceeds its size limit"));
    return key;
}

/// Decodes and validates one canonical project-model partition key without accepting alternate spellings.
/// @param key Versioned stable key supplied by an analyzer read declaration.
/// @return Exact project-model row scope, or an error for malformed, non-canonical, or unsupported keys.
[[nodiscard]] inline Result<ProjectModelPartition> decode_project_model_partition_key(std::string_view key) {
    constexpr std::string_view prefix{"project-model-partition.v1"};
    constexpr std::size_t maximum_address_space_bytes{4096U};
    const std::string original_key{key};
    if (key.size() > 4096U || !key.starts_with(prefix))
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model partition key has an unknown version"));
    key.remove_prefix(prefix.size());
    // Length framing lets adjacent components be parsed without delimiter escaping, while a hard bound limits work.
    const auto read_component = [&key](std::size_t maximum_bytes) -> std::optional<std::string_view> {
        const auto separator = key.find(':');
        if (separator == std::string_view::npos || separator == 0U)
            return std::nullopt;
        const auto digits = key.substr(0U, separator);
        std::size_t length{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), length);
        if (error != std::errc{} || end != digits.data() + digits.size() ||
            (digits.size() > 1U && digits.front() == '0') || length > maximum_bytes)
            return std::nullopt;
        key.remove_prefix(separator + 1U);
        if (length > key.size())
            return std::nullopt;
        const auto component = key.substr(0U, length);
        key.remove_prefix(length);
        return component;
    };
    const auto kind = read_component(64U);
    if (!kind)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model partition key is malformed"));
    ProjectModelPartitionKind partition_kind;
    if (*kind == "function-entry")
        partition_kind = ProjectModelPartitionKind::function_entry;
    else if (*kind == "instruction-address")
        partition_kind = ProjectModelPartitionKind::instruction_address;
    else if (*kind == "instruction-range")
        partition_kind = ProjectModelPartitionKind::instruction_range;
    else if (*kind == "references-from")
        partition_kind = ProjectModelPartitionKind::references_from;
    else
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported, "Project-model partition row family is not supported"));
    // Reject alternate decimal spellings so decoded scopes always re-encode to the same durable key.
    const auto parse_offset = [](std::string_view text) -> std::optional<std::uint64_t> {
        std::uint64_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (text.empty() || error != std::errc{} || end != text.data() + text.size() ||
            (text.size() > 1U && text.front() == '0'))
            return std::nullopt;
        return value;
    };
    ProjectModelPartition decoded{partition_kind, Address{}, {}};
    if (partition_kind == ProjectModelPartitionKind::instruction_range) {
        const auto count_text = read_component(10U);
        std::size_t count{};
        if (!count_text || count_text->empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition is malformed"));
        const auto [count_end, count_error] =
            std::from_chars(count_text->data(), count_text->data() + count_text->size(), count);
        if (count_error != std::errc{} || count_end != count_text->data() + count_text->size() ||
            count > maximum_project_model_partition_rows || (count_text->size() > 1U && count_text->front() == '0'))
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition count is invalid"));
        decoded.ranges.reserve(count);
        for (std::size_t index = 0U; index < count; ++index) {
            const auto space = read_component(maximum_address_space_bytes);
            const auto start_text = read_component(20U);
            const auto end_text = read_component(20U);
            const auto start = start_text ? parse_offset(*start_text) : std::nullopt;
            const auto end = end_text ? parse_offset(*end_text) : std::nullopt;
            if (!space || space->empty() || !start || !end || *start > *end)
                return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                                   "Instruction-range partition contains an invalid range"));
            const AddressRange range{Address{AddressSpaceId{std::string{*space}}, *start},
                                     Address{AddressSpaceId{std::string{*space}}, *end}};
            decoded.ranges.push_back(range);
        }
        if (!key.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Instruction-range partition has trailing bytes"));
    } else {
        const auto space = read_component(maximum_address_space_bytes);
        const auto offset_text = read_component(20U);
        const auto offset = offset_text ? parse_offset(*offset_text) : std::nullopt;
        if (!space || space->empty() || !offset || !key.empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "Project-model partition address is malformed"));
        decoded.address = Address{AddressSpaceId{std::string{*space}}, *offset};
    }
    const auto canonical = encode_project_model_partition_key(decoded);
    if (!canonical || *canonical != original_key)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Project-model partition key is not canonical"));
    return decoded;
}

/// Names one logical StructField query whose membership or evidence may be an analyzer dependency.
/// Page offset and page size are intentionally excluded from identity because both provider fingerprints describe
/// the complete logical query independent of pagination.
struct StructFieldQueryPartition final {
    /// Exact stable type occurrence, ABI endpoint, or graph-local value that roots the field lookup.
    StructFieldQueryTarget target;
    /// Applicability filters and bounded traversal behavior used to produce a complete query result.
    StructFieldQueryOptions options;
};

/// Encodes one logical field query as a bounded, versioned, length-framed partition key.
/// @param partition Exact target, scope, context, and traversal budgets observed by an analyzer.
/// @return Canonical key independent of page offset/size, or a diagnostic for invalid targets/bounds.
[[nodiscard]] inline Result<std::string>
encode_struct_field_query_partition_key(const StructFieldQueryPartition& partition) {
    constexpr std::size_t maximum_key_bytes{4096U};
    const auto& options = partition.options;
    if (options.limit == 0U || options.limit > 256U || options.maximum_type_states == 0U ||
        options.maximum_type_states > same_type_query_max_states || options.maximum_routes_per_type == 0U ||
        options.maximum_routes_per_type > same_type_query_max_routes_per_target ||
        options.maximum_context_roots == 0U || options.maximum_context_roots > maximum_struct_field_query_context_roots)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "StructField partition has invalid page or traversal bounds"));

    const auto target_is_valid = std::visit(
        [](const auto& target) {
            using Target = std::remove_cvref_t<decltype(target)>;
            if constexpr (std::is_same_v<Target, TypeOccurrenceRef>)
                return !target.subject.empty() && type_interpretation_level_name(target.level) != "invalid";
            else if constexpr (std::is_same_v<Target, HypothesisId>)
                return !target.empty();
            else
                return !target.data_flow_id.empty();
        },
        partition.target);
    if (!target_is_valid)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "StructField partition target is invalid"));

    std::string key{"struct-field-query-partition.v1"};
    const auto append_component = [&key](std::string_view value) {
        const auto digits = std::to_string(value.size());
        // Prior successful appends keep key bounded, so subtraction cannot wrap the fixed byte budget.
        const auto remaining = maximum_key_bytes - key.size();
        if (digits.size() + 1U > remaining || value.size() > remaining - digits.size() - 1U)
            return false;
        key += digits;
        key.push_back(':');
        key.append(value);
        return true;
    };
    const auto target_encoded = std::visit(
        [&](const auto& target) {
            using Target = std::remove_cvref_t<decltype(target)>;
            if constexpr (std::is_same_v<Target, TypeOccurrenceRef>) {
                return append_component("type-occurrence") && append_component(target.subject.value()) &&
                       append_component(type_interpretation_level_name(target.level));
            } else if constexpr (std::is_same_v<Target, HypothesisId>) {
                return append_component("abi-endpoint") && append_component(target.value());
            } else {
                return append_component("dfg-node") && append_component(target.data_flow_id.value()) &&
                       append_component(std::to_string(target.value_id));
            }
        },
        partition.target);
    if (!target_encoded || !append_component(options.scope.value()) ||
        !append_component(options.condition_context.value()) ||
        !append_component(std::to_string(options.maximum_type_states)) ||
        !append_component(std::to_string(options.maximum_routes_per_type)) ||
        !append_component(std::to_string(options.maximum_context_roots)) ||
        !append_component(options.allow_context_composition ? "true" : "false"))
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "StructField partition key exceeds the 4096-byte limit"));
    return key;
}

/// Decodes a canonical field-query partition key and normalizes it to the first small page.
/// @param key Versioned stable key supplied by an analyzer read declaration.
/// @return Exact query identity, or a diagnostic for malformed, non-canonical, or unsupported keys.
[[nodiscard]] inline Result<StructFieldQueryPartition> decode_struct_field_query_partition_key(std::string_view key) {
    constexpr std::string_view prefix{"struct-field-query-partition.v1"};
    constexpr std::size_t maximum_key_bytes{4096U};
    const std::string original_key{key};
    if (key.size() > maximum_key_bytes || !key.starts_with(prefix))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "StructField partition key has an unknown version or exceeds its limit"));
    key.remove_prefix(prefix.size());
    // Length framing allows delimiter characters inside identifiers while one canonical decimal size prevents aliases.
    const auto read_component = [&key]() -> std::optional<std::string_view> {
        const auto separator = key.find(':');
        if (separator == std::string_view::npos || separator == 0U)
            return std::nullopt;
        const auto digits = key.substr(0U, separator);
        std::size_t length{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), length);
        if (error != std::errc{} || end != digits.data() + digits.size() ||
            (digits.size() > 1U && digits.front() == '0'))
            return std::nullopt;
        key.remove_prefix(separator + 1U);
        if (length > key.size())
            return std::nullopt;
        const auto value = key.substr(0U, length);
        key.remove_prefix(length);
        return value;
    };
    // Numeric fields must be decimal, bounded, and free of alternate leading-zero spellings.
    const auto parse_number = [](std::string_view text, std::size_t maximum) -> std::optional<std::size_t> {
        std::size_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (text.empty() || error != std::errc{} || end != text.data() + text.size() ||
            (text.size() > 1U && text.front() == '0') || value > maximum)
            return std::nullopt;
        return value;
    };

    // Explicit tags keep endpoint IDs distinct from graph IDs and type subjects even when their bytes look alike.
    const auto target_kind = read_component();
    if (!target_kind)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "StructField partition target is malformed"));
    StructFieldQueryTarget target;
    if (*target_kind == "type-occurrence") {
        const auto subject = read_component();
        const auto level_name = read_component();
        if (!subject || subject->empty() || !level_name)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "StructField type-occurrence target is malformed"));
        TypeInterpretationLevel level;
        if (*level_name == "value")
            level = TypeInterpretationLevel::value;
        else if (*level_name == "pointer")
            level = TypeInterpretationLevel::pointer;
        else if (*level_name == "pointee")
            level = TypeInterpretationLevel::pointee;
        else if (*level_name == "qualified_storage")
            level = TypeInterpretationLevel::qualified_storage;
        else
            return std::unexpected(Error::make(DiagnosticCode::unsupported,
                                               "StructField target uses an unsupported type interpretation level"));
        target = TypeOccurrenceRef{SubjectRef{std::string{*subject}}, level};
    } else if (*target_kind == "abi-endpoint") {
        const auto endpoint = read_component();
        if (!endpoint || endpoint->empty())
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "StructField ABI endpoint target is malformed"));
        target = HypothesisId{std::string{*endpoint}};
    } else if (*target_kind == "dfg-node") {
        const auto graph_id = read_component();
        const auto value_text = read_component();
        if (!graph_id || graph_id->empty() || !value_text)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "StructField DFG-node target is malformed"));
        const auto value_id = parse_number(*value_text, std::numeric_limits<std::uint32_t>::max());
        if (!value_id)
            return std::unexpected(
                Error::make(DiagnosticCode::invalid_argument, "StructField DFG-node value identity is not canonical"));
        target = NodeRef{HypothesisId{std::string{*graph_id}}, static_cast<std::uint32_t>(*value_id)};
    } else {
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported, "StructField partition target family is not supported"));
    }

    const auto scope = read_component();
    const auto context = read_component();
    const auto maximum_type_states_text = read_component();
    const auto maximum_routes_text = read_component();
    const auto maximum_context_roots_text = read_component();
    const auto composition = read_component();
    if (!scope || !context || !maximum_type_states_text || !maximum_routes_text || !maximum_context_roots_text ||
        !composition || !key.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "StructField partition applicability or budget fields are malformed"));
    const auto maximum_type_states = parse_number(*maximum_type_states_text, same_type_query_max_states);
    const auto maximum_routes = parse_number(*maximum_routes_text, same_type_query_max_routes_per_target);
    const auto maximum_context_roots =
        parse_number(*maximum_context_roots_text, maximum_struct_field_query_context_roots);
    if (!maximum_type_states || *maximum_type_states == 0U || !maximum_routes || *maximum_routes == 0U ||
        !maximum_context_roots || *maximum_context_roots == 0U || (*composition != "true" && *composition != "false"))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "StructField partition contains invalid traversal bounds or flags"));

    StructFieldQueryOptions options;
    options.scope = ScopeRef{std::string{*scope}};
    options.condition_context = ConditionContextRef{std::string{*context}};
    // Query tokens cover every page, so currentness starts from a canonical first-page request.
    options.offset = 0U;
    options.limit = 1U;
    options.maximum_type_states = *maximum_type_states;
    options.maximum_routes_per_type = *maximum_routes;
    options.maximum_context_roots = *maximum_context_roots;
    options.allow_context_composition = *composition == "true";
    StructFieldQueryPartition decoded{std::move(target), std::move(options)};
    const auto canonical_key = encode_struct_field_query_partition_key(decoded);
    if (!canonical_key || *canonical_key != original_key)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "StructField partition key is not canonical"));
    return decoded;
}

/// Names one exact SameType component traversal whose reachable occurrences and proof routes affect analyzer output.
struct SameTypeQueryPartition final {
    /// Stable starting occurrence, including its pointer/value interpretation boundary.
    TypeOccurrenceRef source;
    /// Exact scope, context-composition mode, and traversal limits used by the component query.
    SameTypeQueryOptions options;
};

/// Encodes a SameType query's full semantic inputs in a bounded canonical partition key.
/// @param partition Exact source occurrence, scope, context, and traversal budgets observed by an analyzer.
/// @return Canonical versioned key, or a diagnostic for an invalid source or unsupported traversal bound.
[[nodiscard]] inline Result<std::string> encode_same_type_query_partition_key(const SameTypeQueryPartition& partition) {
    constexpr std::size_t maximum_key_bytes{4096U};
    const auto& options = partition.options;
    if (partition.source.subject.empty() || !is_valid_type_interpretation_level(partition.source.level) ||
        options.maximum_states == 0U || options.maximum_states > same_type_query_max_states ||
        options.maximum_routes_per_target == 0U ||
        options.maximum_routes_per_target > same_type_query_max_routes_per_target)
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "SameType partition has an invalid source or traversal bound"));

    std::string key{"same-type-query-partition.v1"};
    // Length framing preserves punctuation in stable IDs while enforcing one aggregate key-size budget.
    const auto append_component = [&key](std::string_view value) {
        const auto digits = std::to_string(value.size());
        const auto remaining = maximum_key_bytes - key.size();
        if (digits.size() + 1U > remaining || value.size() > remaining - digits.size() - 1U)
            return false;
        key += digits;
        key.push_back(':');
        key.append(value);
        return true;
    };
    if (!append_component(partition.source.subject.value()) ||
        !append_component(type_interpretation_level_name(partition.source.level)) ||
        !append_component(options.scope.value()) || !append_component(options.condition_context.value()) ||
        !append_component(std::to_string(options.maximum_states)) ||
        !append_component(std::to_string(options.maximum_routes_per_target)) ||
        !append_component(options.allow_context_composition ? "true" : "false"))
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "SameType partition key exceeds the 4096-byte limit"));
    return key;
}

/// Decodes and re-encodes a SameType partition key to reject malformed and alternate spellings.
/// @param key Versioned stable key supplied by an analyzer read declaration.
/// @return Exact query identity, or a diagnostic for malformed, non-canonical, or unsupported keys.
[[nodiscard]] inline Result<SameTypeQueryPartition> decode_same_type_query_partition_key(std::string_view key) {
    constexpr std::string_view prefix{"same-type-query-partition.v1"};
    constexpr std::size_t maximum_key_bytes{4096U};
    const std::string original_key{key};
    if (key.size() > maximum_key_bytes || !key.starts_with(prefix))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "SameType partition key has an unknown version or exceeds its limit"));
    key.remove_prefix(prefix.size());
    // Length framing permits punctuation in stable IDs without ambiguous escaping or separator parsing.
    const auto read_component = [&key]() -> std::optional<std::string_view> {
        const auto separator = key.find(':');
        if (separator == std::string_view::npos || separator == 0U)
            return std::nullopt;
        const auto digits = key.substr(0U, separator);
        std::size_t length{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), length);
        if (error != std::errc{} || end != digits.data() + digits.size() ||
            (digits.size() > 1U && digits.front() == '0'))
            return std::nullopt;
        key.remove_prefix(separator + 1U);
        if (length > key.size())
            return std::nullopt;
        const auto component = key.substr(0U, length);
        key.remove_prefix(length);
        return component;
    };
    // Numeric budget spellings are canonical decimal and cannot exceed the provider's declared hard caps.
    const auto parse_number = [](std::string_view text, std::size_t maximum) -> std::optional<std::size_t> {
        std::size_t value{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (text.empty() || error != std::errc{} || end != text.data() + text.size() ||
            (text.size() > 1U && text.front() == '0') || value > maximum)
            return std::nullopt;
        return value;
    };

    const auto subject = read_component();
    const auto level_name = read_component();
    const auto scope = read_component();
    const auto context = read_component();
    const auto maximum_states_text = read_component();
    const auto maximum_routes_text = read_component();
    const auto composition = read_component();
    if (!subject || subject->empty() || !level_name || !scope || !context || !maximum_states_text ||
        !maximum_routes_text || !composition || !key.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "SameType partition source or query fields are malformed"));
    TypeInterpretationLevel level;
    if (*level_name == "value")
        level = TypeInterpretationLevel::value;
    else if (*level_name == "pointer")
        level = TypeInterpretationLevel::pointer;
    else if (*level_name == "pointee")
        level = TypeInterpretationLevel::pointee;
    else if (*level_name == "qualified_storage")
        level = TypeInterpretationLevel::qualified_storage;
    else
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported, "SameType partition uses an unsupported interpretation level"));

    const auto maximum_states = parse_number(*maximum_states_text, same_type_query_max_states);
    const auto maximum_routes = parse_number(*maximum_routes_text, same_type_query_max_routes_per_target);
    if (!maximum_states || *maximum_states == 0U || !maximum_routes || *maximum_routes == 0U ||
        (*composition != "true" && *composition != "false"))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "SameType partition contains invalid budgets or composition mode"));

    SameTypeQueryOptions options;
    options.scope = ScopeRef{std::string{*scope}};
    options.condition_context = ConditionContextRef{std::string{*context}};
    options.maximum_states = *maximum_states;
    options.maximum_routes_per_target = *maximum_routes;
    options.allow_context_composition = *composition == "true";
    SameTypeQueryPartition decoded{TypeOccurrenceRef{SubjectRef{std::string{*subject}}, level}, std::move(options)};
    const auto canonical_key = encode_same_type_query_partition_key(decoded);
    if (!canonical_key || *canonical_key != original_key)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "SameType partition key is not canonical"));
    return decoded;
}

/// Names every supported or unsupported direct target interpretation for one callsite inside one exact scope.
struct CallTargetQueryPartition final {
    /// Candidate subject shared by target-body alternatives for one exact caller call operation.
    SubjectRef subject;
    /// Applicability scope that must match the callsite, caller graph, and target bodies.
    ScopeRef scope;
};

/// Encodes one call-target candidate-set query as a bounded canonical partition key.
/// @param partition Exact call-target subject and non-empty applicability scope read by an analyzer.
/// @return Canonical versioned key, or a diagnostic for an empty or oversized query identity.
[[nodiscard]] inline Result<std::string>
encode_call_target_query_partition_key(const CallTargetQueryPartition& partition) {
    constexpr std::size_t maximum_key_bytes{4096U};
    if (partition.subject.empty() || partition.scope.empty())
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Call-target partition needs a stable subject and exact non-empty scope"));

    std::string key{"call-target-query-partition.v1"};
    // Length framing permits punctuation in stable IDs while enforcing one aggregate key-size budget.
    const auto append_component = [&key](std::string_view value) {
        const auto digits = std::to_string(value.size());
        const auto remaining = maximum_key_bytes - key.size();
        if (digits.size() + 1U > remaining || value.size() > remaining - digits.size() - 1U)
            return false;
        key += digits;
        key.push_back(':');
        key.append(value);
        return true;
    };
    if (!append_component(partition.subject.value()) || !append_component(partition.scope.value()))
        return std::unexpected(
            Error::make(DiagnosticCode::resource_unavailable, "Call-target partition key exceeds the 4096-byte limit"));
    return key;
}

/// Decodes and re-encodes a call-target key so non-canonical aliases cannot select a different candidate set.
/// @param key Versioned stable key supplied by an analyzer read declaration.
/// @return Exact subject and scope, or a diagnostic for malformed, non-canonical, or unsupported keys.
[[nodiscard]] inline Result<CallTargetQueryPartition> decode_call_target_query_partition_key(std::string_view key) {
    constexpr std::string_view prefix{"call-target-query-partition.v1"};
    constexpr std::size_t maximum_key_bytes{4096U};
    const std::string original_key{key};
    if (key.size() > maximum_key_bytes || !key.starts_with(prefix))
        return std::unexpected(Error::make(DiagnosticCode::invalid_argument,
                                           "Call-target partition key has an unknown version or exceeds its limit"));
    key.remove_prefix(prefix.size());
    // Length framing permits separator bytes inside either identity without ambiguous string splitting.
    const auto read_component = [&key]() -> std::optional<std::string_view> {
        const auto separator = key.find(':');
        if (separator == std::string_view::npos || separator == 0U)
            return std::nullopt;
        const auto digits = key.substr(0U, separator);
        std::size_t length{};
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), length);
        if (error != std::errc{} || end != digits.data() + digits.size() ||
            (digits.size() > 1U && digits.front() == '0'))
            return std::nullopt;
        key.remove_prefix(separator + 1U);
        if (length > key.size())
            return std::nullopt;
        const auto component = key.substr(0U, length);
        key.remove_prefix(length);
        return component;
    };
    const auto subject = read_component();
    const auto scope = read_component();
    if (!subject || subject->empty() || !scope || scope->empty() || !key.empty())
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Call-target partition subject or scope is malformed"));

    CallTargetQueryPartition decoded{SubjectRef{std::string{*subject}}, ScopeRef{std::string{*scope}}};
    const auto canonical_key = encode_call_target_query_partition_key(decoded);
    if (!canonical_key || *canonical_key != original_key)
        return std::unexpected(
            Error::make(DiagnosticCode::invalid_argument, "Call-target partition key is not canonical"));
    return decoded;
}

/// Names one independently migrated category of recovered program knowledge.
enum class SemanticKind : std::uint8_t {
    /// Function entry, body ranges, decode boundaries, and control-flow membership.
    function_body,
    /// Human-readable function names attached to a stable function subject.
    function_name,
    /// Return, parameter, calling-convention, and effect interpretations.
    function_prototype,
    /// Recovered data-type, field, and layout interpretations.
    data_type
};

/// Identifies which representation is allowed to define the current compatibility value for one semantic kind.
enum class SemanticAuthority : std::uint8_t {
    /// The established legacy state events remain the current compatibility source.
    legacy,
    /// Eligible hypothesis candidates and their selected resolution define the compatibility value.
    hypothesis
};

/// Describes one semantic kind's durable write and read authority for a resource.
/// @param kind Semantic category whose authority is being recorded.
/// @return Stable event-key spelling, or an empty view for an invalid enum value.
[[nodiscard]] inline std::string_view semantic_kind_key(SemanticKind kind) noexcept {
    switch (kind) {
        case SemanticKind::function_body:
            return "function_body";
        case SemanticKind::function_name:
            return "function_name";
        case SemanticKind::function_prototype:
            return "function_prototype";
        case SemanticKind::data_type:
            return "data_type";
    }
    return {};
}

/// Describes the durable user preference for one function-entry candidate partition.
struct FunctionBodySelection final {
    /// Candidate chosen only when exactly one eligible preference exists for this entry.
    std::optional<HypothesisId> selected_candidate;
    /// Distinct eligible candidate IDs retained when incompatible user preferences create a hole.
    std::vector<HypothesisId> conflicting_candidates;
    /// Eligible preference hypotheses that explain either the selection or its conflict.
    std::vector<HypothesisId> preference_hypotheses;

    /// Supports stable comparisons of a pinned preference view and its conflict explanations.
    friend bool operator==(const FunctionBodySelection&, const FunctionBodySelection&) = default;
};

/// Describes one body-owned name proposition visible to a candidate-aware caller.
struct FunctionNameCandidate final {
    /// Durable identity of the immutable name proposition.
    HypothesisId id;
    /// Name value asserted for exactly one body candidate.
    std::string name;
    /// Whether this name proposition has grounded support in the captured revision.
    bool eligible{};
};

/// Describes one immutable body interpretation and only names that require this exact body.
struct FunctionBodyCandidate final {
    /// Durable identity used to decompile, select, or cite this body interpretation.
    HypothesisId id;
    /// Canonical half-open ranges and exact decoder-byte evidence carried by the hypothesis.
    FunctionBodyHypothesisPayload body;
    /// Whether the body proposition has grounded support in the captured revision.
    bool eligible{};
    /// Names whose mandatory owner reference is this candidate, in stable ID order.
    std::vector<FunctionNameCandidate> names;
};

/// Groups all body interpretations with their selection state at one pinned project revision.
struct FunctionBodyCandidateListing final {
    /// Revision captured with this candidate set and its preference state.
    Revision revision;
    /// Durable selected candidate or explicit conflicting preference candidates for the same entry.
    FunctionBodySelection selection;
    /// All immutable candidates, including unsupported history, ordered by hypothesis ID.
    std::vector<FunctionBodyCandidate> candidates;
};

/// Provides a pinned read-only hypothesis and support view from one committed project revision.
class IHypothesisQuery {
public:
    /// Releases a pinned hypothesis view through its contract.
    virtual ~IHypothesisQuery() = default;

    /// Returns the project revision captured by this immutable hypothesis view.
    [[nodiscard]] virtual Revision revision() const = 0;

    /// Returns one immutable proposition by its stable semantic identity.
    /// @param id Stable proposition identity to look up.
    [[nodiscard]] virtual std::optional<HypothesisRecord> hypothesis(const HypothesisId& id) const = 0;

    /// Copies one bounded byte range without copying the complete potentially large hypothesis payload.
    /// @param id Stable proposition identity whose payload is being read.
    /// @param byte_offset First payload byte represented by the returned slice.
    /// @param max_bytes Maximum payload bytes to copy; callers must provide a positive bounded value.
    /// @return Identity metadata and the requested byte range, or no value when the identity/range is unavailable.
    [[nodiscard]] virtual std::optional<HypothesisPayloadSlice>
    hypothesis_payload_slice(const HypothesisId& id, std::size_t byte_offset, std::size_t max_bytes) const = 0;

    /// Decodes one retained native CFG/DFG section into a bounded typed page from this captured revision.
    /// @param id Stable immutable graph hypothesis whose payload is queried.
    /// @param section Graph collection to enumerate; the implementation rejects collections absent from that graph.
    /// @param offset Zero-based item offset in deterministic graph/operand order.
    /// @param limit Positive maximum item count, capped at 256 by the portable graph decoder.
    /// @return Typed graph page or a diagnostic when the ID, section, payload, or bounds are invalid.
    [[nodiscard]] virtual Result<HighPcodeGraphPage> hypothesis_graph_page(const HypothesisId& id,
                                                                           HighPcodeGraphSection section,
                                                                           std::size_t offset,
                                                                           std::size_t limit) const = 0;

    /// Returns one sufficient derivation recipe by its stable identity.
    /// @param id Stable recipe identity to look up.
    [[nodiscard]] virtual std::optional<DerivationRecord> derivation(const DerivationId& id) const = 0;

    /// Returns one bounded page of proof alternatives for a hypothesis in stable identity order.
    /// @param conclusion Proposition whose sufficient alternative recipes are requested.
    /// @param offset Zero-based position in the conclusion's stable derivation index.
    /// @param limit Positive maximum number of recipe identities to copy.
    /// @return Pinned recipe IDs and total count, or a diagnostic for invalid bounds.
    [[nodiscard]] virtual Result<SupportingDerivationPage>
    supporting_derivations(const HypothesisId& conclusion, std::size_t offset, std::size_t limit) const = 0;

    /// Returns one bounded direct owner/evidence dependency page from the captured registry epoch.
    /// @param id Owner, conclusion, or evidence premise whose direct relation is queried.
    /// @param mode Selects owned children, premise recipes for a conclusion, or recipes depending on a premise.
    /// @param offset Zero-based stable position in the selected relation index.
    /// @param limit Maximum references copied; must be between 1 and 64.
    /// @return Typed stable references, or a diagnostic for invalid bounds or a missing indexed dependency.
    [[nodiscard]] virtual Result<HypothesisDependencyPage> hypothesis_dependencies(const HypothesisId& id,
                                                                                   HypothesisDependencyMode mode,
                                                                                   std::size_t offset,
                                                                                   std::size_t limit) const = 0;

    /// Returns one bounded page of proposition alternatives for an exact semantic subject.
    /// @param subject Stable question anchor whose alternatives are requested.
    /// @param kind Optional versioned proposition-kind filter; absent includes every kind at the subject.
    /// @param scope Optional exact applicability-scope filter; absent includes every scope at the subject.
    /// @param offset Zero-based position in the stable filtered hypothesis-ID order.
    /// @param limit Maximum summaries copied; implementations must reject zero and cap the value at 64.
    /// @return Identity/support summaries without payload bytes, or a diagnostic for invalid page bounds.
    [[nodiscard]] virtual Result<HypothesisCandidatePage>
    hypothesis_candidates(const SubjectRef& subject, const std::optional<std::string>& kind,
                          const std::optional<ScopeRef>& scope, std::size_t offset, std::size_t limit) const = 0;

    /// Queries connected, currently supported SameType relations from this exact project revision.
    /// @param source Stable occurrence and interpretation level used as the traversal origin.
    /// @param options Applicability scope, guard context, and bounded route/state limits.
    /// @return Deterministic reachable occurrences and separate proof routes, or a diagnostic for invalid limits or
    /// corrupt relation/index data.
    [[nodiscard]] virtual Result<SameTypeQueryResult> related_types(const TypeOccurrenceRef& source,
                                                                    const SameTypeQueryOptions& options) const = 0;

    /// Queries memory accesses rooted at one supported callee ABI endpoint without inferring a member type.
    /// @param endpoint Stable immutable ABI argument-binding hypothesis to use as the graph-local base value.
    /// @return Exact access-only candidates from its pinned callee DFG, or an error for unsupported/stale ownership.
    [[nodiscard]] virtual Result<AbiCallEndpointFieldAccessPage>
    abi_call_endpoint_field_accesses(const HypothesisId& endpoint, std::size_t offset, std::size_t limit) const = 0;

    /// Queries supported field hypotheses through an exact type subject, ABI endpoint, or graph-local SSA value.
    /// @param target Stable type occurrence, eligible ABI endpoint ID, or exact DFG NodeRef.
    /// @param options Scope/context filters and bounded candidate/route paging options.
    /// @return Typed field propositions with active support recipes and SameType provenance from this pinned revision.
    [[nodiscard]] virtual Result<StructFieldQueryPage> struct_fields(StructFieldQueryTarget target,
                                                                     const StructFieldQueryOptions& options) const = 0;

    /// Returns candidate proposition IDs for one stable subject in deterministic order.
    /// @param subject Stable question anchor whose candidate propositions are requested.
    [[nodiscard]] virtual std::vector<HypothesisId> for_subject(const SubjectRef& subject) const = 0;

    /// Returns every body interpretation asserted at one exact resource entry, including currently unsupported history.
    /// @param resource_identity Stable artifact/resource key used when body subjects were created.
    /// @param entry Space-aware entry address shared by the competing function-body candidates.
    /// @return Candidate IDs in stable order; eligibility is queried separately and no candidate is silently selected.
    [[nodiscard]] virtual std::vector<HypothesisId> function_body_candidates_at(std::string_view resource_identity,
                                                                                const Address& entry) const = 0;

    /// Returns candidate payloads, grounded status, exact body-owned names, and durable selection from one revision.
    /// @param resource_identity Stable artifact/resource key used when candidate subjects were created.
    /// @param entry Space-aware entry whose complete candidate alternatives are requested.
    /// @return Deterministically ordered alternatives, including unsupported history, with one pinned preference view.
    [[nodiscard]] virtual FunctionBodyCandidateListing
    function_body_candidate_listing(std::string_view resource_identity, const Address& entry) const = 0;

    /// Returns every body interpretation whose half-open intervals contain one address in a resource.
    /// @param resource_identity Stable artifact/resource key used when body subjects were created.
    /// @param address Space-aware program address tested against candidate body claims.
    /// @return Candidate IDs in stable order, including unsupported history; callers query eligibility separately.
    [[nodiscard]] virtual std::vector<HypothesisId>
    function_body_candidates_containing(std::string_view resource_identity, const Address& address) const = 0;

    /// Returns every name interpretation asserted at one exact resource entry.
    /// @param resource_identity Stable artifact/resource key used when name subjects were created.
    /// @param entry Space-aware entry address whose alternative names are being inspected.
    /// @return Name-hypothesis IDs in stable order; callers use required references to associate a name with its body.
    [[nodiscard]] virtual std::vector<HypothesisId> function_name_candidates_at(std::string_view resource_identity,
                                                                                const Address& entry) const = 0;

    /// Returns the currently supported user body choice or an explicit conflict for one function entry.
    /// @param resource_identity Stable resource key used by the body's canonical subject.
    /// @param entry Space-aware function entry whose durable selection is requested.
    /// @return One selected candidate, no preference, or the distinct conflicting candidates with their preference IDs.
    [[nodiscard]] virtual FunctionBodySelection function_body_selection_at(std::string_view resource_identity,
                                                                           const Address& entry) const = 0;

    /// Returns propositions that have active grounded support and eligible mandatory owners.
    [[nodiscard]] virtual std::vector<HypothesisId> eligible_hypotheses() const = 0;

    /// Returns active sufficient recipes whose evidence and mandatory owners are all eligible.
    [[nodiscard]] virtual std::vector<DerivationId> eligible_derivations() const = 0;

    /// Returns live assertion tags for one recipe within this pinned revision.
    /// @param id Stable recipe identity whose active support tags are requested.
    [[nodiscard]] virtual std::vector<SupportActivationId> active_activations_of(const DerivationId& id) const = 0;

    /// Returns live output tags in the last completed publication for one producer and exact scope.
    /// @param producer_id Stable producer namespace recorded by the completed publication event.
    /// @param scope Exact resource partition whose prior output is being reconciled.
    /// @return Active derivation/tag pairs in deterministic derivation order; withdrawn historical tags are excluded.
    [[nodiscard]] virtual std::vector<std::pair<DerivationId, SupportActivationId>>
    producer_publication_activations(std::string_view producer_id, const ScopeRef& scope) const = 0;

    /// Resolves one observed assertion tag to the immutable recipe it activates.
    /// @param id Durable support tag named by an activation or withdrawal event.
    /// @return The recipe that owns the tag, or no value when the tag is unknown in this snapshot.
    [[nodiscard]] virtual std::optional<DerivationRecord>
    derivation_for_activation(const SupportActivationId& id) const = 0;
};

/// Provides a revision-stamped read-only view over the current projection.
class IProjectQuery {
public:
    /// Releases a query provider through its contract.
    virtual ~IProjectQuery() = default;

    /// Returns the revision represented by this query view.
    [[nodiscard]] virtual Revision current_revision() const = 0;

    /// Captures an immutable query view whose project rows and hypothesis registry share one revision.
    /// @return Shared query snapshot that remains unchanged after later projection commits.
    [[nodiscard]] virtual std::shared_ptr<const IProjectQuery> pinned_snapshot() const = 0;

    /// Captures one immutable hypothesis query at the current project revision.
    /// @return Shared snapshot that remains stable after later commits publish new project state.
    [[nodiscard]] virtual std::shared_ptr<const IHypothesisQuery> hypothesis_query() const = 0;

    /// Recomputes one exact row or complete scoped project-model token, including stable empty-query tokens.
    /// @param partition Exact function/instruction row, normalized instruction range, or reference source read.
    /// @return Versioned content token, or an unsupported/resource diagnostic when currentness cannot be proven.
    [[nodiscard]] virtual Result<std::string>
    project_model_partition_fingerprint(const ProjectModelPartition& partition) const {
        static_cast<void>(partition);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot recompute exact project-model partition currentness",
            "Keep the project mutation lock held and add a bounded provider-backed row fingerprint before publishing "
            "the analyzer output."));
    }

    /// Returns one bounded page from an exact instruction-range or reference-source query.
    /// @param partition Exact normalized range or source address read by the analyzer.
    /// @param offset Zero-based result position requested from the provider.
    /// @param limit Maximum number of rows to copy; must not exceed the shared 64-row page limit.
    /// @return Stable total and at most `limit` query rows, or an unsupported/resource diagnostic.
    [[nodiscard]] virtual Result<ProjectModelPartitionPage>
    project_model_partition_page(const ProjectModelPartition& partition, std::size_t offset, std::size_t limit) const {
        static_cast<void>(partition);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported,
                        "This project query provider cannot return bounded pages for scoped project-model reads",
                        "Implement provider-backed paging before using range or reference currentness."));
    }

    /// Recomputes the bounded content token for a complete project-model collection.
    /// @param enumeration Exact whole-project collection read by the analyzer.
    /// @return Versioned token for complete membership and row contents, or an unsupported/resource diagnostic.
    [[nodiscard]] virtual Result<std::string>
    project_model_enumeration_fingerprint(const ProjectModelEnumeration& enumeration) const {
        static_cast<void>(enumeration);
        return std::unexpected(Error::make(
            DiagnosticCode::unsupported,
            "This project query provider cannot recompute project-model enumeration currentness",
            "Keep the project mutation lock held and add a bounded provider-backed collection fingerprint before "
            "publishing analyzer output."));
    }

    /// Returns one bounded, identity-ordered page from a complete pinned project-model collection.
    /// @param enumeration Collection family whose rows are being paged.
    /// @param offset Zero-based row offset in the complete stable collection.
    /// @param limit Maximum number of rows to copy; must not exceed the shared page-size cap.
    /// @return Page identity, stable total, and at most `limit` owned rows, or an unsupported/resource diagnostic.
    [[nodiscard]] virtual Result<ProjectModelEnumerationPage>
    project_model_enumeration_page(const ProjectModelEnumeration& enumeration, std::size_t offset,
                                   std::size_t limit) const {
        static_cast<void>(enumeration);
        static_cast<void>(offset);
        static_cast<void>(limit);
        return std::unexpected(
            Error::make(DiagnosticCode::unsupported,
                        "This project query provider cannot return bounded project-model enumeration pages",
                        "Implement stable provider-backed paging before using whole-collection currentness."));
    }

    /// Returns which representation owns one semantic kind for a stable resource identity.
    /// @param resource_identity Stable artifact identity used by the relevant hypothesis subjects.
    /// @param kind Semantic kind whose current migration authority is requested.
    /// @return The recorded authority, defaulting to legacy before that kind is explicitly switched.
    [[nodiscard]] virtual SemanticAuthority semantic_authority(std::string_view resource_identity,
                                                               SemanticKind kind) const {
        static_cast<void>(resource_identity);
        static_cast<void>(kind);
        return SemanticAuthority::legacy;
    }

    /// Returns the latest persisted event timestamp for an entity, in Unix milliseconds.
    /// @param entity_id Stable identity of the project entity to inspect or update.
    [[nodiscard]] virtual std::optional<std::uint64_t> last_modified_at(std::string_view entity_id) const = 0;

    /// Returns one instruction at an exact address.
    /// @param address Exact address of the instruction to retrieve.
    [[nodiscard]] virtual std::optional<Instruction> instruction_at(Address address) const = 0;

    /// Returns one function at an entry address.
    /// @param address Entry address of the function to retrieve.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_at(Address address) const = 0;

    /// Returns stored function identity metadata without selecting a derived body overlay.
    /// This supports exact symbol recovery when multiple semantic resources make a current body ambiguous; callers
    /// must use `function_at` before relying on the returned snapshot's body or ABI.
    /// @param address Exact function entry whose durable name and namespace are requested.
    /// @return Raw function identity from the project row, or no value when the exact entry has no function row.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> legacy_function_at(Address address) const = 0;

    /// Returns the function containing an address, if known.
    /// @param address Address to locate inside a function body.
    [[nodiscard]] virtual std::optional<FunctionSnapshot> function_containing(Address address) const = 0;

    /// Returns all current functions in deterministic entry order.
    [[nodiscard]] virtual std::vector<FunctionSnapshot> functions() const = 0;

    /// Returns all current instructions in deterministic address order.
    [[nodiscard]] virtual std::vector<Instruction> instructions() const = 0;

    /// Returns matching instructions in address order without copying unrelated project instructions.
    /// It returns one copied instruction per projected address contained by the normalized ranges.
    /// @param ranges Address ranges that bound the operation.
    [[nodiscard]] virtual std::vector<Instruction> instructions_in(const AddressRangeSet& ranges) const = 0;

    /// Returns all current data objects.
    [[nodiscard]] virtual std::vector<DataObject> data_objects() const = 0;

    /// Returns references originating at an address.
    /// @param address Source address whose outgoing references are requested.
    [[nodiscard]] virtual std::vector<Reference> references_from(Address address) const = 0;

    /// Returns current symbols.
    [[nodiscard]] virtual std::vector<Symbol> symbols() const = 0;

    /// Returns current mapped memory regions.
    [[nodiscard]] virtual std::vector<MemoryRegion> memory_regions() const = 0;

    /// Returns all current canonical data-type descriptors in stable ID order.
    [[nodiscard]] virtual std::vector<DataTypeDescriptor> data_types() const = 0;

    /// Returns one canonical data type by stable identity, if it exists.
    /// @param id Stable identity of the item to look up or change.
    [[nodiscard]] virtual std::optional<DataTypeDescriptor> data_type(std::string_view id) const = 0;

    /// Returns all generated type-file bindings in deterministic path order.
    [[nodiscard]] virtual std::vector<DataTypeFileBinding> data_type_files() const = 0;
};

} // namespace recode::core::contracts
