// Module purpose: Keep exact durable node-anchor duplicate checking bounded to one compact occurrence ordinal per
// indexed graph node instead of retaining another pair of owning identity strings for every node.
export module recode.service.class_recovery.node_identity_collision_index;

export import recode.core.contracts.class_recovery;

import std;

export namespace recode::services::class_recovery::detail {

/// Stages only occurrence handles while checking the model's durable node anchors for exact duplicates.
/// The canonical identity strings remain in the authoritative node table; no digest or equality decision is weakened.
class SemanticNodeIdentityCollisionIndex final {
public:
    /// Reserves one 32-bit occurrence handle per expected Global DFG operation/value identity.
    /// @param occurrence_count Number of graph-backed node identities expected before synthetic entry ports.
    /// @effects Replaces capacity only when the current allocation cannot hold the expected rows.
    void reserve(std::size_t occurrence_count) { occurrence_indices_.reserve(occurrence_count); }

    /// Adds one dense semantic occurrence to the collision audit.
    /// @param occurrence_index Stable dense handle into `SemanticNodeIndexTable::operator[]`.
    /// @effects Appends one 32-bit handle; the durable anchor text stays owned by the semantic model.
    void add(std::uint32_t occurrence_index) { occurrence_indices_.push_back(occurrence_index); }

    /// Sorts the handles by their exact stable-anchor bytes for a later duplicate scan and cross-table merge.
    /// @param nodes Complete node identity table with a rebuilt occurrence-to-row permutation.
    /// @effects Reorders only the temporary 32-bit handle vector.
    template <typename NodeIndexTable>
    void sort_by_anchor(const NodeIndexTable& nodes) {
        validate_handles(nodes);
        std::ranges::sort(occurrence_indices_, [&](std::uint32_t left, std::uint32_t right) {
            const auto left_anchor = nodes[left].stable_anchor;
            const auto right_anchor = nodes[right].stable_anchor;
            if (left_anchor != right_anchor)
                return left_anchor < right_anchor;
            return left < right;
        });
    }

    /// Returns the first pair of graph-backed node rows with byte-identical stable anchors.
    /// @param nodes Complete node identity table with a rebuilt occurrence-to-row permutation.
    /// @return Duplicate occurrence handles in ascending handle order, or no value when anchors are unique.
    /// @pre `sort_by_anchor` has been called for the current occurrence set.
    template <typename NodeIndexTable>
    [[nodiscard]] std::optional<std::pair<std::uint32_t, std::uint32_t>> first_duplicate(
        const NodeIndexTable& nodes) const {
        validate_handles(nodes);
        for (std::size_t position = 1U; position < occurrence_indices_.size(); ++position) {
            const auto previous = occurrence_indices_[position - 1U];
            const auto current = occurrence_indices_[position];
            if (nodes[previous].stable_anchor == nodes[current].stable_anchor)
                return std::pair{previous, current};
        }
        return std::nullopt;
    }

    /// Exposes the sorted graph-backed handles for an exact merge with later synthetic-port anchors.
    /// @return A non-owning handle range, valid until the next mutation or release.
    [[nodiscard]] std::span<const std::uint32_t> occurrence_indices() const noexcept {
        return occurrence_indices_;
    }

    /// Reports the vector payload capacity used by the collision audit.
    /// @return Capacity bytes, excluding allocator metadata.
    [[nodiscard]] std::uint64_t capacity_bytes() const noexcept {
        if (occurrence_indices_.capacity() > std::numeric_limits<std::uint64_t>::max() /
                                                 sizeof(std::uint32_t))
            return std::numeric_limits<std::uint64_t>::max();
        return static_cast<std::uint64_t>(occurrence_indices_.capacity() * sizeof(std::uint32_t));
    }

    /// Releases the temporary sorted-handle vector after cross-table uniqueness validation.
    /// @effects Sets size and capacity to zero without touching authoritative model rows.
    void release() noexcept { std::vector<std::uint32_t>{}.swap(occurrence_indices_); }

private:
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
};

} // namespace recode::services::class_recovery::detail
