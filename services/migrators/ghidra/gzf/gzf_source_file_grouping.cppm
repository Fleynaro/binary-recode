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

/// Groups imported entities without losing saved source-header families or producing one file per PDB class category.
class GzfSourceFileGrouping final {
public:
    /// Keeps generated category files small enough for incremental source lookup and rendering.
    static constexpr std::uint64_t maximum_members_per_file{512U};

    /// Recognizes the nearest saved C header category, including descendants such as `winnt.h/functions`.
    /// @param category_path Normalized `::`-separated Ghidra category path.
    /// @return The path through the first `.h` component, or no value for non-header categories.
    [[nodiscard]] static std::optional<std::string> source_header_category_path(std::string_view category_path) {
        std::size_t begin{};
        while (begin < category_path.size()) {
            const auto separator = category_path.find("::", begin);
            const auto end = separator == std::string_view::npos ? category_path.size() : separator;
            auto component = category_path.substr(begin, end - begin);
            if (component.size() >= 2U && component[component.size() - 2U] == '.' &&
                (component.back() == 'h' || component.back() == 'H'))
                return std::string{category_path.substr(0U, end)};
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return std::nullopt;
    }

    /// Assigns nested, non-header category trees to their top-level family instead of making a file per child folder.
    /// @param category_path Normalized Ghidra category path; empty paths use the source manager family.
    /// @param source_table Ghidra datatype manager table used when no category was saved.
    /// @return Stable source-file group shared by the prepass and each emitted member.
    [[nodiscard]] static std::string root_key(std::string_view category_path, std::string_view source_table) {
        if (const auto header_path = source_header_category_path(category_path))
            return "source-header:" + *header_path;
        if (category_path.empty())
            return "root:" + std::string{source_table};
        const auto separator = category_path.find("::");
        return "category:" + std::string{category_path.substr(0U, separator)};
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

    /// Selects one deterministic output file within a top-level category or source-table family.
    /// @param category_path Normalized Ghidra category path.
    /// @param source_table Source manager family.
    /// @param source_key Stable Ghidra entity record key.
    /// @param shard_count Number of non-header shards computed by the bounded catalog prepass.
    /// @param shard_member_counts Mutable occupancy counters, shared in source-row order for sharded groups.
    /// @return Stable group identity, output category directory, and file stem.
    [[nodiscard]] static GzfSourceFileGroup assign(std::string_view category_path, std::string_view source_table,
                                                    std::string_view source_key, std::uint32_t shard_count,
                                                    std::span<std::uint16_t> shard_member_counts = {}) {
        if (const auto header_path = source_header_category_path(category_path)) {
            const auto separator = header_path->find_last_of(':');
            const auto leaf_begin = separator == std::string::npos ? 0U : separator + 1U;
            auto stem = header_path->substr(leaf_begin);
            if (stem.size() >= 2U)
                stem.resize(stem.size() - 2U);
            return {"source-header:" + *header_path, *header_path, std::move(stem)};
        }

        const auto root = root_key(category_path, source_table);
        const auto category_separator = category_path.find("::");
        const auto output_category = category_path.empty()
                                         ? std::string{}
                                         : std::string{category_path.substr(0U, category_separator)};
        if (shard_count == 0U)
            throw std::invalid_argument{"GZF source-file grouping received an empty shard plan"};
        if (shard_count > 1U) {
            const auto shard = allocate_shard(stable_hash(source_key), shard_count, shard_member_counts);
            auto label = std::to_string(shard);
            if (label.size() < 3U)
                label.insert(0U, 3U - label.size(), '0');
            return {root + ":shard:" + label, output_category, "source_" + label};
        }
        const auto stem = category_path.empty() ? std::string{source_table} : output_category;
        return {root, output_category, stem};
    }
};

} // namespace recode::services::migrators::ghidra::gzf
