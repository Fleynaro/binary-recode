// Module purpose: This module provides a typed, non-owning view over fixed-layout semantic rows stored in a bounded
// page source. Single-row and dense-range reads copy values while short-lived page leases are held, so callers cannot
// retain references into evictable frames and bulk consumers can avoid one pin operation per scalar byte.
export module recode.core.contracts.semantic_paged_row_view;

import std;
import recode.core.contracts.semantic_row_page_store;
import recode.core.diagnostics;

export namespace recode::core::contracts {

/// Provides checked value reads over one fixed-layout row segment in a bounded immutable page store.
/// @tparam Row Trivially copyable fixed-layout fact or arena element stored by the segment.
/// @invariants The source is retained by shared ownership, the row range remains within its exact byte extent, and no
///             reference or span into an evictable page escapes a read operation.
template <typename Row>
class SemanticPagedRowView final {
public:
    /// Creates a checked typed view over a byte-aligned row segment.
    /// @param source Bounded immutable page source containing the segment bytes.
    /// @param byte_offset First source byte belonging to this segment.
    /// @param row_count Number of dense rows in the segment.
    /// @return Typed row view or a diagnostic for a missing source, invalid page geometry, or escaping range.
    /// @errors Returns invalid_argument when source, geometry, or segment bounds are invalid.
    [[nodiscard]] static recode::core::Result<SemanticPagedRowView> create(
        std::shared_ptr<const ISemanticRowPageStore> source, std::size_t byte_offset, std::size_t row_count) {
        if (!source)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument,
                "A semantic paged row view requires a page source"));
        if (source->page_size_bytes() == 0U || source->maximum_resident_pages() == 0U)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument,
                "A semantic page source must configure nonzero page size and resident capacity"));
        if (byte_offset > source->size_bytes() ||
            row_count > (source->size_bytes() - byte_offset) / sizeof(Row))
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument,
                "A semantic paged row segment escapes its backing source"));
        return SemanticPagedRowView{std::move(source), byte_offset, row_count};
    }

    /// Returns the dense row count without reading any page.
    /// @return Number of rows in this segment.
    [[nodiscard]] std::size_t size() const noexcept { return row_count_; }

    /// Returns whether the segment contains no rows.
    /// @return True when the dense row count is zero.
    [[nodiscard]] bool empty() const noexcept { return row_count_ == 0U; }

    /// Returns the exact source byte offset at which this row segment begins.
    /// @return Byte offset supplied during checked construction.
    [[nodiscard]] std::size_t byte_offset() const noexcept { return byte_offset_; }

    /// Tests whether another typed view addresses this exact source segment.
    /// @param other Candidate segment view.
    /// @return True when both descriptors share the same source object and segment coordinates.
    [[nodiscard]] bool same_segment(const SemanticPagedRowView& other) const noexcept {
        return source_.get() == other.source_.get() && byte_offset_ == other.byte_offset_ &&
               row_count_ == other.row_count_;
    }

    /// Reports page residency and cache events from the bounded source that serves this row view.
    /// @return Current source counters, or counters shared with other row segments using the same provider.
    [[nodiscard]] SemanticRowPageStoreStatistics page_statistics() const noexcept {
        return source_->statistics();
    }

    /// Copies one row value while releasing every page lease before returning to the caller.
    /// @param row_index Zero-based dense row ordinal within this segment.
    /// @return Exact row value, or a diagnostic if the ordinal is invalid or the bounded page source cannot serve it.
    /// @errors Returns invalid_argument for an out-of-range row and forwards page-source diagnostics.
    [[nodiscard]] recode::core::Result<Row> read(std::size_t row_index) const {
        if (row_index >= row_count_)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument,
                "A semantic paged row index is out of range"));

        std::array<std::byte, sizeof(Row)> row_bytes{};
        auto absolute_offset = byte_offset_ + row_index * sizeof(Row);
        std::size_t copied_bytes{};
        while (copied_bytes < row_bytes.size()) {
            const auto page_size = source_->page_size_bytes();
            const auto page_index = absolute_offset / page_size;
            const auto offset_in_page = absolute_offset % page_size;
            auto result = source_->pin_page(page_index);
            if (!result)
                return std::unexpected(result.error());
            auto lease = std::move(*result);
            const auto page = lease.bytes();
            const auto page_start = page_index * page_size;
            const auto expected_page_bytes = std::min(page_size, source_->size_bytes() - page_start);
            if (lease.page_index() != page_index || page.size() != expected_page_bytes ||
                offset_in_page >= page.size())
                return std::unexpected(recode::core::Error::make(
                    recode::core::DiagnosticCode::resource_mismatch,
                    "The semantic page source returned an inconsistent page extent or ordinal"));
            const auto available_bytes = page.size() - offset_in_page;
            const auto remaining_bytes = row_bytes.size() - copied_bytes;
            const auto chunk_bytes = std::min(available_bytes, remaining_bytes);
            std::copy_n(page.begin() + static_cast<std::ptrdiff_t>(offset_in_page), chunk_bytes,
                        row_bytes.begin() + static_cast<std::ptrdiff_t>(copied_bytes));
            copied_bytes += chunk_bytes;
            absolute_offset += chunk_bytes;
        }
        return std::bit_cast<Row>(row_bytes);
    }

    /// Copies a checked dense range while releasing each page lease before moving to the next page.
    /// @param first_row Zero-based row ordinal at the start of the requested range.
    /// @param row_count Number of adjacent rows to copy into caller-owned storage.
    /// @return Independent row values, or a diagnostic when the range is invalid or a page cannot be pinned.
    /// @errors Returns invalid_argument for an escaping range and forwards page-source diagnostics.
    /// @sideeffects Temporarily pins at most one page at a time, preserving the configured cache bound.
    [[nodiscard]] recode::core::Result<std::vector<Row>> read_range(std::size_t first_row,
                                                                     std::size_t row_count) const
        requires std::default_initializable<Row> {
        if (first_row > row_count_ || row_count > row_count_ - first_row)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument,
                "A semantic paged row range escapes its dense segment"));
        if (row_count == 0U)
            return std::vector<Row>{};
        if (row_count > std::vector<Row>{}.max_size() ||
            row_count > std::numeric_limits<std::size_t>::max() / sizeof(Row))
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::resource_unavailable,
                "A semantic paged row range exceeds the host addressable size"));

        std::vector<Row> rows(row_count);
        auto output = std::as_writable_bytes(std::span<Row>{rows});
        auto absolute_offset = byte_offset_ + first_row * sizeof(Row);
        std::size_t copied_bytes{};
        while (copied_bytes < output.size()) {
            const auto page_size = source_->page_size_bytes();
            const auto page_index = absolute_offset / page_size;
            const auto offset_in_page = absolute_offset % page_size;
            auto result = source_->pin_page(page_index);
            if (!result)
                return std::unexpected(result.error());
            auto lease = std::move(*result);
            const auto page = lease.bytes();
            const auto page_start = page_index * page_size;
            const auto expected_page_bytes = std::min(page_size, source_->size_bytes() - page_start);
            if (lease.page_index() != page_index || page.size() != expected_page_bytes ||
                offset_in_page >= page.size())
                return std::unexpected(recode::core::Error::make(
                    recode::core::DiagnosticCode::resource_mismatch,
                    "The semantic page source returned an inconsistent page extent or ordinal"));
            const auto chunk_bytes = std::min(page.size() - offset_in_page, output.size() - copied_bytes);
            std::copy_n(page.begin() + static_cast<std::ptrdiff_t>(offset_in_page), chunk_bytes,
                        output.begin() + static_cast<std::ptrdiff_t>(copied_bytes));
            copied_bytes += chunk_bytes;
            absolute_offset += chunk_bytes;
        }
        return rows;
    }

private:
    /// Stores a validated source and dense segment coordinates.
    /// @param source Bounded immutable page source retained for later reads.
    /// @param byte_offset First byte of this segment in source.
    /// @param row_count Number of fixed-size rows in this segment.
    SemanticPagedRowView(std::shared_ptr<const ISemanticRowPageStore> source, std::size_t byte_offset,
                         std::size_t row_count)
        : source_{std::move(source)}, byte_offset_{byte_offset}, row_count_{row_count} {
        static_assert(std::is_trivially_copyable_v<Row>,
                      "Semantic paged rows must have a fixed trivially copyable representation");
    }

    /// Shared bounded source whose page frames must remain alive through each read.
    std::shared_ptr<const ISemanticRowPageStore> source_;
    /// First byte of the segment within source_.
    std::size_t byte_offset_{};
    /// Number of dense fixed-size rows in the segment.
    std::size_t row_count_{};
};

} // namespace recode::core::contracts
