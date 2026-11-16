// Module purpose: Maps Ghidra source categories into compact, deterministic generated-file groups.
export module recode.services.migrators.ghidra.gzf.source_file_grouping;

import std;

export namespace recode::services::migrators::ghidra::gzf {

/// Describes one imported Ghidra entity's generated-source file assignment.
struct GzfSourceFileGroup final {
    /// Stable identity used by the migration snapshot and generic file membership.
    std::string key;
    /// Category path used to form the output directory; saved source header paths stop at their header category.
    std::string category_path;
    /// Safe-name input for the output file stem, before filesystem normalization.
    std::string file_stem;
};

/// Groups imported datatypes by their complete namespace while bounding very large namespace headers.
class GzfSourceFileGrouping final {
public:
    /// Keeps generated category files small enough for incremental source lookup and rendering.
    static constexpr std::uint64_t maximum_members_per_file{512U};

    /// Identifies source datatype tables that contain independent named declarations for prefix-frequency evidence.
    /// Built-ins and pointer/array wrappers are still retained as type-graph dependencies, but are not separate
    /// declarations in materialized headers and must not let a field-heavy aggregate manufacture a namespace.
    [[nodiscard]] static bool is_namespace_inference_type_table(std::string_view table_name) noexcept {
        return table_name == "Typedefs" || table_name == "Composite Data Types" ||
               table_name == "Function Definitions" || table_name == "Enumeration Data Types";
    }

    /// Restricts symbol evidence to namespaces, functions, and globals rather than labels or scope scaffolding.
    /// @param symbol_type Ghidra SymbolType numeric ID.
    /// @return Whether the row represents an eligible project entity for namespace inference.
    [[nodiscard]] static bool is_namespace_inference_symbol(std::uint64_t symbol_type) noexcept {
        return symbol_type == 3U || symbol_type == 5U || symbol_type == 8U;
    }

    /// Follows Ghidra wrapper datatypes when a field uses a pointer, array, or typedef to a function definition.
    /// @param referenced_type_id Numeric identity of the type referenced by a field.
    /// @param function_type_ids Numeric identities of imported function-definition types.
    /// @param wrapper_targets Underlying type identity for each pointer, array, or typedef type.
    /// @return The function-definition identity reached within the depth bound, or empty for other/cyclic types.
    [[nodiscard]] static std::optional<std::uint64_t> resolve_function_signature_type(
        std::uint64_t referenced_type_id, const std::unordered_set<std::uint64_t>& function_type_ids,
        const std::unordered_map<std::uint64_t, std::uint64_t>& wrapper_targets) noexcept {
        constexpr std::size_t maximum_wrapper_depth{32U};
        std::array<std::uint64_t, maximum_wrapper_depth> visited{};
        std::size_t visited_count{};
        auto current = referenced_type_id;
        for (std::size_t depth{}; depth <= maximum_wrapper_depth; ++depth) {
            if (function_type_ids.contains(current))
                return current;
            if (depth == maximum_wrapper_depth)
                return std::nullopt;
            if (std::ranges::find(std::span{visited}.first(visited_count), current) !=
                std::span{visited}.first(visited_count).end())
                return std::nullopt;
            visited[visited_count++] = current;
            const auto target = wrapper_targets.find(current);
            if (target == wrapper_targets.end())
                return std::nullopt;
            current = target->second;
        }
        return std::nullopt;
    }

    /// Uses the complete namespace as the stable owner so related type declarations share a readable header.
    /// @param category_path Normalized Ghidra namespace/category path; empty paths use the source manager family.
    /// @param source_table Retained for caller context; global-scope rows share the `_global` namespace group.
    /// @return Stable namespace group shared by the prepass and each emitted member.
    [[nodiscard]] static std::string root_key(std::string_view category_path, std::string_view source_table) {
        static_cast<void>(source_table);
        if (category_path.empty())
            return "namespace:_global";
        return "namespace:" + std::string{category_path};
    }

    /// Computes a deterministic FNV-1a hash for stable shard assignment across runs and platforms.
    /// @param value Stable source entity identity.
    /// @return 64-bit hash value.
    [[nodiscard]] static std::uint64_t stable_hash(std::string_view value) noexcept {
        std::uint64_t hash{14695981039346656037ULL};
        for (const unsigned char character : value) {
            hash ^= character;
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// Selects enough shards to keep a non-header group within its member budget.
    /// @param member_count Number of source entity records in the group.
    /// @return Zero for an empty group, otherwise the ceiling of count divided by the file budget.
    [[nodiscard]] static std::uint32_t shard_count_for(std::uint64_t member_count) noexcept {
        if (member_count == 0U)
            return 0U;
        const auto shards = member_count / maximum_members_per_file +
                            (member_count % maximum_members_per_file == 0U ? 0U : 1U);
        return static_cast<std::uint32_t>(std::min<std::uint64_t>(shards, 256U));
    }

    /// Allocates the next bounded stable bucket, probing forward when the initial hash bucket is full.
    /// @param hash Stable hash of the Ghidra source entity key.
    /// @param shard_count Number of buckets computed by `shard_count_for`.
    /// @param shard_member_counts Mutable occupancy counters in source-record order.
    /// @return A bucket whose count was incremented and is still at most the per-file member budget.
    [[nodiscard]] static std::uint32_t allocate_shard(std::uint64_t hash, std::uint32_t shard_count,
                                                       std::span<std::uint16_t> shard_member_counts) {
        if (shard_count == 0U || shard_member_counts.size() < shard_count)
            throw std::invalid_argument{"GZF source-file grouping received an invalid shard allocation plan"};
        const auto first_bucket = static_cast<std::uint32_t>(hash % shard_count);
        for (std::uint32_t probe{}; probe < shard_count; ++probe) {
            const auto bucket = static_cast<std::uint32_t>((first_bucket + probe) % shard_count);
            if (shard_member_counts[bucket] >= maximum_members_per_file)
                continue;
            ++shard_member_counts[bucket];
            return bucket;
        }
        throw std::length_error{"GZF source-file grouping exhausted its planned shards"};
    }

    /// Selects one deterministic output file within a complete namespace or source-table family.
    /// @param category_path Normalized Ghidra category path.
    /// @param source_table Source manager family.
    /// @param source_key Stable Ghidra entity record key.
    /// @param shard_count Number of non-header shards computed by the bounded catalog prepass.
    /// @param shard_member_counts Mutable occupancy counters, shared in source-row order for sharded groups.
    /// @return Stable group identity, full output namespace directory, and matching header stem.
    [[nodiscard]] static GzfSourceFileGroup assign(std::string_view category_path, std::string_view source_table,
                                                    std::string_view source_key, std::uint32_t shard_count,
                                                    std::span<std::uint16_t> shard_member_counts = {}) {
        const auto root = root_key(category_path, source_table);
        const auto output_category = std::string{category_path};
        const auto namespace_separator = category_path.find_last_of(':');
        const auto leaf_begin = namespace_separator == std::string_view::npos ? 0U : namespace_separator + 1U;
        auto stem = category_path.empty() ? std::string{"_global"} : std::string{category_path.substr(leaf_begin)};
        if (stem.size() >= 2U && stem.ends_with(".h"))
            stem.resize(stem.size() - 2U);
        if (stem.empty())
            stem = std::string{source_table};
        if (shard_count == 0U)
            throw std::invalid_argument{"GZF source-file grouping received an empty shard plan"};
        if (shard_count > 1U) {
            const auto shard = allocate_shard(stable_hash(source_key), shard_count, shard_member_counts);
            auto label = std::to_string(shard);
            if (label.size() < 3U)
                label.insert(0U, 3U - label.size(), '0');
            return {root + ":shard:" + label, output_category, "part_" + label};
        }
        return {root, output_category, stem};
    }
};

} // namespace recode::services::migrators::ghidra::gzf
