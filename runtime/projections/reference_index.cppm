// Module purpose: This module owns the projection's current reference rows and their address indexes. It keeps source
// and destination lookups proportional to the matching references, while preserving deterministic insertion order for
// event replay, analyzer currentness checks, Listing XREFs, and flow-arrow queries.
export module recode.runtime.projections.reference_index;

import std;
import recode.core.address;
import recode.core.reference;

export namespace recode::runtime::projections {

namespace core = recode::core;

/// Owns current reference rows and synchronized source, destination, ID, and provenance indexes.
/// Each insertion receives a monotonic ordinal so returned pages retain event-application order.
class ReferenceIndex final {
public:
    /// Inserts or replaces one reference while maintaining every lookup index.
    /// @param reference Complete typed row to make current in the project projection.
    /// @return No value; duplicate stable IDs replace their existing row without changing its semantic identity.
    void add(core::Reference reference) {
        if (!reference.id.empty())
            if (const auto existing = ordinal_by_id_.find(reference.id.value()); existing != ordinal_by_id_.end())
                remove_ordinal(existing->second);

        const auto ordinal = next_ordinal_++;
        if (!reference.id.empty())
            ordinal_by_id_.emplace(reference.id.value(), ordinal);
        by_source_[reference.source].insert(ordinal);
        if (reference.target)
            by_target_[*reference.target].insert(ordinal);
        if (!reference.provenance.empty())
            by_provenance_[reference.provenance].insert(ordinal);
        references_.emplace(ordinal, std::move(reference));
    }

    /// Removes rows generated from one instruction when its durable listing facts are replaced.
    /// @param source Address owning the instruction whose derived flow rows are stale.
    /// @param id_prefix Stable identity prefix reserved for listing-derived flow references.
    /// @return No value; analyzer and imported rows at the same source remain current.
    void remove_source_id_prefix(const core::Address& source, std::string_view id_prefix) {
        const auto found = by_source_.find(source);
        if (found == by_source_.end())
            return;
        std::vector<std::uint64_t> removals;
        for (const auto ordinal : found->second) {
            const auto row = references_.find(ordinal);
            if (row != references_.end() && row->second.id.value().starts_with(id_prefix))
                removals.push_back(ordinal);
        }
        for (const auto ordinal : removals)
            remove_ordinal(ordinal);
    }

    /// Removes all current rows owned by one complete analyzer scope replacement.
    /// @param provenance Exact producer-and-resource identity recorded on its rows.
    /// @return No value; rows from other scopes and producers are untouched.
    void remove_provenance(std::string_view provenance) {
        const auto found = by_provenance_.find(std::string{provenance});
        if (found == by_provenance_.end())
            return;
        const std::vector<std::uint64_t> removals{found->second.begin(), found->second.end()};
        for (const auto ordinal : removals)
            remove_ordinal(ordinal);
    }

    /// Clears current rows and all lookup metadata before projection replay begins.
    void clear() noexcept {
        references_.clear();
        ordinal_by_id_.clear();
        by_source_.clear();
        by_target_.clear();
        by_provenance_.clear();
        next_ordinal_ = 0;
    }

    /// Returns all outgoing references in their stable projection insertion order.
    /// @param source Exact source address whose outgoing rows are requested.
    /// @return Owned reference copies; the source index prevents scanning unrelated rows.
    [[nodiscard]] std::vector<core::Reference> references_from(const core::Address& source) const {
        return page_from(source, 0U, reference_count_from(source)).references;
    }

    /// Returns all incoming references in their stable projection insertion order.
    /// @param target Exact destination address whose incoming rows are requested.
    /// @return Owned reference copies; the target index prevents scanning unrelated rows.
    [[nodiscard]] std::vector<core::Reference> references_to(const core::Address& target) const {
        return page_to(target, 0U, reference_count_to(target)).references;
    }

    /// Counts active outgoing rows without copying their payloads.
    /// @param source Exact source address whose outgoing row count is requested.
    /// @return Number of references indexed at the source address.
    [[nodiscard]] std::size_t reference_count_from(const core::Address& source) const noexcept {
        const auto found = by_source_.find(source);
        return found == by_source_.end() ? 0U : found->second.size();
    }

    /// Counts active incoming rows without copying their payloads.
    /// @param target Exact destination address whose incoming row count is requested.
    /// @return Number of references indexed at the target address.
    [[nodiscard]] std::size_t reference_count_to(const core::Address& target) const noexcept {
        const auto found = by_target_.find(target);
        return found == by_target_.end() ? 0U : found->second.size();
    }

    /// Copies one bounded page of outgoing rows from the source index.
    /// @param source Exact source address whose outgoing rows are requested.
    /// @param offset Zero-based row offset in stable insertion order.
    /// @param limit Maximum number of row copies to return; zero yields an empty page.
    /// @return Stable total and a bounded page, including an empty page for offsets past the end.
    [[nodiscard]] core::ReferencePage page_from(const core::Address& source, std::size_t offset,
                                                std::size_t limit) const {
        return page(by_source_, source, offset, limit);
    }

    /// Copies one bounded page of incoming rows from the destination index.
    /// @param target Exact destination address whose incoming rows are requested.
    /// @param offset Zero-based row offset in stable insertion order.
    /// @param limit Maximum number of row copies to return; zero yields an empty page.
    /// @return Stable total and a bounded page, including an empty page for offsets past the end.
    [[nodiscard]] core::ReferencePage page_to(const core::Address& target, std::size_t offset,
                                              std::size_t limit) const {
        return page(by_target_, target, offset, limit);
    }

private:
    /// Address-to-ordinal index whose ordered values retain canonical row order.
    using AddressIndex = std::map<core::Address, std::set<std::uint64_t>>;

    /// Copies a page from an address index while holding the projection's external read lock.
    /// @param index Address index that selects the requested row ordinals.
    /// @param address Address used to find one source or destination bucket.
    /// @param offset Zero-based row offset in stable insertion order.
    /// @param limit Maximum number of row copies to return.
    /// @return Stable total and bounded copies of the selected reference rows.
    [[nodiscard]] core::ReferencePage page(const AddressIndex& index, const core::Address& address,
                                           std::size_t offset, std::size_t limit) const {
        const auto found = index.find(address);
        if (found == index.end())
            return core::ReferencePage{offset, 0U, {}};
        core::ReferencePage result{offset, found->second.size(), {}};
        if (offset >= result.total_count || limit == 0U)
            return result;
        const auto first = std::next(found->second.begin(), static_cast<std::ptrdiff_t>(offset));
        const auto end = std::next(first, static_cast<std::ptrdiff_t>(std::min(limit, result.total_count - offset)));
        result.references.reserve(static_cast<std::size_t>(std::distance(first, end)));
        for (auto iterator = first; iterator != end; ++iterator)
            result.references.push_back(references_.at(*iterator));
        return result;
    }

    /// Removes one row and its ordinal from every index, deleting empty buckets to bound stale state.
    /// @param ordinal Monotonic insertion key of the reference being removed.
    void remove_ordinal(std::uint64_t ordinal) {
        const auto found = references_.find(ordinal);
        if (found == references_.end())
            return;
        // Address buckets must lose the row before its payload is erased, or later lookups could resolve a stale ID.
        const auto erase_address = [ordinal](AddressIndex& index, const core::Address& key) {
            auto bucket = index.find(key);
            if (bucket == index.end())
                return;
            bucket->second.erase(ordinal);
            if (bucket->second.empty())
                index.erase(bucket);
        };
        // Analyzer scope replacement uses its own owner bucket, independent from the two address lookup directions.
        const auto erase_provenance = [ordinal](std::map<std::string, std::set<std::uint64_t>>& index,
                                                const std::string& key) {
            auto bucket = index.find(key);
            if (bucket == index.end())
                return;
            bucket->second.erase(ordinal);
            if (bucket->second.empty())
                index.erase(bucket);
        };
        erase_address(by_source_, found->second.source);
        if (found->second.target)
            erase_address(by_target_, *found->second.target);
        if (!found->second.provenance.empty())
            erase_provenance(by_provenance_, found->second.provenance);
        if (!found->second.id.empty())
            ordinal_by_id_.erase(found->second.id.value());
        references_.erase(found);
    }

    /// Current rows keyed by stable projection insertion order.
    std::map<std::uint64_t, core::Reference> references_;
    /// Stable entity identity to insertion-order lookup used for reference upserts.
    std::map<std::string, std::uint64_t> ordinal_by_id_;
    /// Outbound lookup for XREF-independent instruction details and arrow construction.
    AddressIndex by_source_;
    /// Inbound lookup for Listing XREFs and call/reference navigation.
    AddressIndex by_target_;
    /// Analyzer owner lookup used to replace a complete producer/resource set without scanning all references.
    std::map<std::string, std::set<std::uint64_t>> by_provenance_;
    /// Next monotonic row ordinal, reset only when the event projection is rebuilt from history.
    std::uint64_t next_ordinal_{};
};

} // namespace recode::runtime::projections
