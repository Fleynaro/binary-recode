// Module purpose: Keep exact durable node-anchor duplicate checking bounded to one compact occurrence ordinal per
// indexed graph node instead of retaining another pair of owning identity strings for every node.
export module recode.service.class_recovery.node_identity_collision_index;

export import recode.core.contracts.class_recovery;

import std;

export namespace recode::services::class_recovery::detail {

/// Summarizes the compact lexical-key work performed before exact anchor-collision validation.
struct SemanticNodeAnchorSortSummary final {
    /// Number of graph-node anchors whose lexical prefix was captured while the owning text was resident.
    std::uint64_t captured_anchor_prefix_count{};
    /// Number of sort comparisons that required exact string comparison after a shared prefix key.
    std::uint64_t exact_anchor_prefix_tie_comparison_count{};
    /// Peak vector-capacity bytes used by the temporary occurrence-indexed lexical-prefix array.
    std::uint64_t prefix_scratch_capacity_bytes{};
};

/// Stages only occurrence handles while checking the model's durable node anchors for exact duplicates.
/// The canonical identity strings remain in the authoritative node table; no digest or equality decision is weakened.
class SemanticNodeIdentityCollisionIndex final {
private:
    /// Selects a key scheme that preserves full bytewise order for every anchor in one collision audit.
    enum class AnchorKeyMode : std::uint8_t { unset, node_digest_prefix, generic_lexical_prefix, mixed_formats };

public:
    /// Reserves one 32-bit occurrence handle and one 32-bit lexical key per expected graph-node identity.
    /// @param occurrence_count Number of graph-backed node identities expected before synthetic entry ports.
    /// @effects Replaces capacity only when the current allocation cannot hold the expected rows.
    void reserve(std::size_t occurrence_count) {
        occurrence_indices_.reserve(occurrence_count);
        anchor_prefix_by_occurrence_.reserve(occurrence_count);
    }

    /// Adds one dense semantic occurrence and captures a compact lexical key while its anchor text is resident.
    /// @param occurrence_index Stable dense handle into `SemanticNodeIndexTable::operator[]`.
    /// @param stable_anchor Durable digest label owned by the identity currently being appended.
    /// @param prefix_override Optional test hook that forces key ties while exact comparisons remain authoritative.
    /// @effects Appends one 32-bit handle; the durable anchor text stays owned by the semantic model.
    void add(std::uint32_t occurrence_index, std::string_view stable_anchor,
             std::optional<std::uint32_t> prefix_override = std::nullopt) {
        if (occurrence_index != anchor_prefix_by_occurrence_.size())
            throw std::logic_error{"Node identity collision handles must be staged in dense occurrence order"};
        const auto digest_prefix = node_digest_prefix_key(stable_anchor);
        const auto incoming_mode = digest_prefix ? AnchorKeyMode::node_digest_prefix
                                                 : AnchorKeyMode::generic_lexical_prefix;
        if (anchor_key_mode_ == AnchorKeyMode::unset)
            anchor_key_mode_ = incoming_mode;
        else if (anchor_key_mode_ != incoming_mode)
            anchor_key_mode_ = AnchorKeyMode::mixed_formats;
        occurrence_indices_.push_back(occurrence_index);
        const auto default_key = digest_prefix.value_or(pack_lexical_prefix(stable_anchor));
        anchor_prefix_by_occurrence_.push_back(prefix_override.value_or(default_key));
    }

    /// Sorts by a compact lexical prefix and exact anchor bytes when the prefix is shared.
    /// @param nodes Complete node identity table with a rebuilt occurrence-to-row permutation.
    /// @return Captured-prefix count, exact tie-comparison count, and bounded prefix-array capacity.
    /// @effects Reorders only the temporary 32-bit handle vector; equal prefix keys use full string ordering.
    template <typename NodeIndexTable>
    [[nodiscard]] SemanticNodeAnchorSortSummary sort_by_anchor(const NodeIndexTable& nodes) {
        validate_handles(nodes);
        SemanticNodeAnchorSortSummary summary;
        summary.captured_anchor_prefix_count = anchor_prefix_by_occurrence_.size();
        const auto prefix_capacity = anchor_prefix_by_occurrence_.capacity();
        summary.prefix_scratch_capacity_bytes = prefix_capacity >
                std::numeric_limits<std::uint64_t>::max() / sizeof(std::uint32_t)
            ? std::numeric_limits<std::uint64_t>::max()
            : static_cast<std::uint64_t>(prefix_capacity * sizeof(std::uint32_t));
        std::ranges::sort(occurrence_indices_, [&](std::uint32_t left, std::uint32_t right) {
            if (anchor_key_mode_ == AnchorKeyMode::mixed_formats) {
                const auto left_anchor = nodes[left].stable_anchor;
                const auto right_anchor = nodes[right].stable_anchor;
                if (left_anchor != right_anchor)
                    return left_anchor < right_anchor;
                return left < right;
            }
            const auto left_prefix = anchor_prefix_by_occurrence_[left];
            const auto right_prefix = anchor_prefix_by_occurrence_[right];
            if (left_prefix != right_prefix)
                return left_prefix < right_prefix;
            ++summary.exact_anchor_prefix_tie_comparison_count;
            const auto left_anchor = nodes[left].stable_anchor;
            const auto right_anchor = nodes[right].stable_anchor;
            if (left_anchor != right_anchor)
                return left_anchor < right_anchor;
            return left < right;
        });
        return summary;
    }

    /// Returns the first pair of graph-backed node rows with byte-identical stable anchors.
    /// @param nodes Complete node identity table with a rebuilt occurrence-to-row permutation.
    /// @return Duplicate occurrence handles in ascending handle order, or no value when anchors are unique.
    /// @pre `sort_by_anchor` has been called for the current occurrence set and prefix scratch remains resident.
    template <typename NodeIndexTable>
    [[nodiscard]] std::optional<std::pair<std::uint32_t, std::uint32_t>> first_duplicate(
        const NodeIndexTable& nodes) const {
        if (anchor_prefix_by_occurrence_.size() != occurrence_indices_.size())
            throw std::logic_error{"Node identity prefix scratch was released before duplicate validation"};
        validate_handles(nodes);
        for (std::size_t position = 1U; position < occurrence_indices_.size(); ++position) {
            const auto previous = occurrence_indices_[position - 1U];
            const auto current = occurrence_indices_[position];
            if (anchor_key_mode_ != AnchorKeyMode::mixed_formats &&
                anchor_prefix_by_occurrence_[previous] != anchor_prefix_by_occurrence_[current])
                continue;
            if (nodes[previous].stable_anchor == nodes[current].stable_anchor)
                return std::pair{previous, current};
        }
        return std::nullopt;
    }

    /// Releases lexical-prefix keys after duplicate validation while preserving anchor-sorted occurrence handles.
    /// @effects Returns the per-occurrence prefix allocation immediately; the compact handle order remains usable
    ///          for the later graph-to-entry-port merge.
    void release_anchor_prefix_scratch() noexcept {
        std::vector<std::uint32_t>{}.swap(anchor_prefix_by_occurrence_);
    }

    /// Exposes the sorted graph-backed handles for an exact merge with later synthetic-port anchors.
    /// @return A non-owning handle range, valid until the next mutation or release.
    [[nodiscard]] std::span<const std::uint32_t> occurrence_indices() const noexcept {
        return occurrence_indices_;
    }

    /// Reports the vector payload capacity used by the collision audit, including compact lexical keys.
    /// @return Capacity bytes, excluding allocator metadata.
    [[nodiscard]] std::uint64_t capacity_bytes() const noexcept {
        if (occurrence_indices_.capacity() > std::numeric_limits<std::uint64_t>::max() /
                                                 sizeof(std::uint32_t))
            return std::numeric_limits<std::uint64_t>::max();
        const auto handle_bytes = occurrence_indices_.capacity() * sizeof(std::uint32_t);
        if (anchor_prefix_by_occurrence_.capacity() > std::numeric_limits<std::uint64_t>::max() /
                                                           sizeof(std::uint32_t))
            return std::numeric_limits<std::uint64_t>::max();
        const auto prefix_bytes = anchor_prefix_by_occurrence_.capacity() * sizeof(std::uint32_t);
        if (prefix_bytes > std::numeric_limits<std::uint64_t>::max() - handle_bytes)
            return std::numeric_limits<std::uint64_t>::max();
        return static_cast<std::uint64_t>(handle_bytes + prefix_bytes);
    }

    /// Releases the temporary sorted-handle vector after cross-table uniqueness validation.
    /// @effects Sets size and capacity to zero without touching authoritative model rows.
    void release() noexcept {
        std::vector<std::uint32_t>{}.swap(occurrence_indices_);
        std::vector<std::uint32_t>{}.swap(anchor_prefix_by_occurrence_);
        anchor_key_mode_ = AnchorKeyMode::unset;
    }

private:
    /// Decodes the first 32 digest bits when the current durable node-anchor scheme is in use.
    /// @param anchor Stable digest label captured before the directory can use page-backed storage.
    /// @return Prefix key whose numeric order matches the bytewise order of the corresponding prefixes.
    [[nodiscard]] static std::optional<std::uint32_t> node_digest_prefix_key(std::string_view anchor) noexcept {
        constexpr std::string_view node_anchor_prefix{"psm-node-sha256-v1-"};
        if (!anchor.starts_with(node_anchor_prefix) || anchor.size() < node_anchor_prefix.size() + 8U)
            return std::nullopt;
        std::uint32_t digest_prefix{};
        for (const auto hex_character : anchor.substr(node_anchor_prefix.size(), 8U)) {
            std::uint32_t nibble{};
            if (hex_character >= '0' && hex_character <= '9')
                nibble = static_cast<std::uint32_t>(hex_character - '0');
            else if (hex_character >= 'a' && hex_character <= 'f')
                nibble = 10U + static_cast<std::uint32_t>(hex_character - 'a');
            else
                return std::nullopt;
            digest_prefix = (digest_prefix << 4U) | nibble;
        }
        return digest_prefix;
    }

    /// Packs the first four bytes for non-node-digest keys and future anchor formats.
    /// @param anchor Arbitrary stable anchor text.
    /// @return Numeric prefix key preserving bytewise prefix order.
    [[nodiscard]] static std::uint32_t pack_lexical_prefix(std::string_view anchor) noexcept {
        std::uint32_t key{};
        const auto prefix_size = std::min(anchor.size(), sizeof(key));
        for (std::size_t index = 0U; index < prefix_size; ++index)
            key = (key << 8U) | static_cast<unsigned char>(anchor[index]);
        key <<= (sizeof(key) - prefix_size) * 8U;
        return key;
    }

    /// Rejects stale or malformed occurrence handles before a sort or comparison can dereference them.
    /// @param nodes Identity table that must contain every staged occurrence handle.
    /// @throws `std::logic_error` when a handle does not resolve in the supplied table generation.
    template <typename NodeIndexTable>
    void validate_handles(const NodeIndexTable& nodes) const {
        if (std::ranges::any_of(occurrence_indices_, [&](std::uint32_t occurrence) {
                return occurrence >= nodes.size();
            }))
            throw std::logic_error{"Node identity collision index contains an invalid occurrence handle"};
    }

    /// Dense occurrence handles sorted by the durable anchor stored in the canonical model table.
    std::vector<std::uint32_t> occurrence_indices_;
    /// Lexical prefix key indexed by the corresponding dense occurrence handle.
    std::vector<std::uint32_t> anchor_prefix_by_occurrence_;
    /// A mixed identity format falls back to exact full-anchor sorting to preserve cross-format lexical order.
    AnchorKeyMode anchor_key_mode_{AnchorKeyMode::unset};
};

} // namespace recode::services::class_recovery::detail
