// Module purpose: This module defines a vector-like owner for semantic index rows that can transition from mutable
// construction storage to immutable contiguous or bounded page-backed storage. It keeps dense row identity and
// copy-on-write mutation while making page-backed reads return values instead of references into evictable frames.
export module recode.core.contracts.semantic_table;

import std;
import recode.core.contracts.semantic_paged_row_view;
import recode.core.contracts.semantic_row_page_store;
import recode.core.diagnostics;

/// Keeps a selected row range valid without pinning an evictable source page or copying the entire range.
/// Contiguous tables use a borrowed span; page-backed tables retain only the shared source descriptor and copy the
/// currently dereferenced row into the iterator.
/// @tparam Row Fixed-layout semantic row type.
/// @invariants A nonempty view always names exactly size() readable rows, and its iterators never refer to an
///             evictable page frame. Both the view and iterators retain the paged source after the table/view dies.
export template <typename Row>
class SemanticRowRangeView final : public std::ranges::view_interface<SemanticRowRangeView<Row>> {
public:
    /// Iterator that owns the range descriptor, borrows contiguous rows, or copies one paged row at a time.
    class const_iterator final {
    public:
        /// Fixed-layout row type returned by this iterator.
        using value_type = Row;
        /// Signed difference type used by standard range algorithms.
        using difference_type = std::ptrdiff_t;
        /// Reference retained until this iterator advances or is dereferenced again.
        using reference = const Row&;
        /// Pointer associated with the current reference.
        using pointer = const Row*;
        /// Multipass category for immutable row-range traversal.
        using iterator_category = std::forward_iterator_tag;
        /// Ranges iterator concept for immutable row traversal.
        using iterator_concept = std::forward_iterator_tag;

        /// Creates a singular iterator.
        const_iterator() = default;

        /// Returns the current row while keeping at most one paged-row copy in this iterator.
        /// @return Immutable reference valid until the iterator advances or dereferences again.
        /// @errors Throws std::out_of_range for an invalid position and std::runtime_error on page read failure.
        [[nodiscard]] reference operator*() const {
            if (index_ >= row_count_)
                throw std::out_of_range{"Semantic row-range iterator is not dereferenceable"};
            if (!paged_rows_)
                return borrowed_rows_[index_];
            auto row = paged_rows_->read(first_row_ + index_);
            if (!row)
                throw std::runtime_error{"A paged semantic row-range iterator could not read its row: " +
                                         row.error().message};
            cached_row_ = std::move(*row);
            return *cached_row_;
        }

        /// Returns the address of the current row through the iterator's reference lifetime.
        /// @return Pointer to the borrowed row or iterator-owned paged copy.
        [[nodiscard]] pointer operator->() const { return std::addressof(operator*()); }

        /// Advances and releases the previous iterator-owned row copy.
        /// @return This iterator at its next row.
        const_iterator& operator++() {
            if (index_ >= row_count_)
                throw std::out_of_range{"Semantic row-range iterator cannot advance past the final row"};
            ++index_;
            cached_row_.reset();
            return *this;
        }

        /// Advances while returning the prior position with its independent row copy.
        /// @return Iterator at the previous position.
        const_iterator operator++(int) {
            auto previous = *this;
            ++(*this);
            return previous;
        }

        /// Compares the source segment, selection, and dense ordinal.
        /// @return True when both iterators describe the same range position.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.same_range(right) && left.index_ == right.index_;
        }

    private:
        /// Creates a self-contained iterator over one selected range descriptor.
        /// @param view Range whose source metadata is copied into this iterator.
        /// @param index Dense ordinal within that view.
        const_iterator(const SemanticRowRangeView& view, std::size_t index)
            : borrowed_rows_{view.borrowed_rows_}, paged_rows_{view.paged_rows_}, first_row_{view.first_row_},
              row_count_{view.row_count_}, index_{index} {}

        /// Compares stable range descriptors without depending on the parent view's lifetime.
        [[nodiscard]] bool same_range(const const_iterator& other) const noexcept {
            if (paged_rows_.has_value() != other.paged_rows_.has_value() || first_row_ != other.first_row_ ||
                row_count_ != other.row_count_)
                return false;
            if (paged_rows_)
                return paged_rows_->same_segment(*other.paged_rows_);
            return borrowed_rows_.data() == other.borrowed_rows_.data() &&
                   borrowed_rows_.size() == other.borrowed_rows_.size();
        }

        /// Stable contiguous rows; their storage owner must outlive this iterator.
        std::span<const Row> borrowed_rows_;
        /// Shared paged source descriptor; it keeps the source alive but pins no page frame.
        std::optional<recode::core::contracts::SemanticPagedRowView<Row>> paged_rows_;
        /// First row selected within the page-backed segment.
        std::size_t first_row_{};
        /// Number of selected rows.
        std::size_t row_count_{};
        /// Dense position within the selected range.
        std::size_t index_{};
        /// One copied page-backed row, valid only until this iterator advances or is dereferenced again.
        mutable std::optional<Row> cached_row_;

        friend class SemanticRowRangeView;
    };

    /// Creates an empty view.
    SemanticRowRangeView() = default;

    /// Creates a zero-copy view over rows whose owner outlives this view.
    /// @param rows Stable contiguous rows owned by a model or a mapped generation.
    /// @return Borrowed range view over the supplied rows.
    [[nodiscard]] static SemanticRowRangeView borrowed(std::span<const Row> rows) noexcept {
        SemanticRowRangeView view;
        view.borrowed_rows_ = rows;
        view.row_count_ = rows.size();
        return view;
    }

    /// Creates a lazy view over a page-backed segment without materializing its full row range.
    /// @param rows Shared paged segment descriptor; it retains the source but pins no page frame.
    /// @param first_row First row in the paged segment.
    /// @param row_count Number of rows selected from the segment.
    /// @return Lazy range view that copies only the row currently dereferenced by an iterator.
    [[nodiscard]] static SemanticRowRangeView paged(recode::core::contracts::SemanticPagedRowView<Row> rows,
                                                     std::size_t first_row, std::size_t row_count) {
        SemanticRowRangeView view;
        if (first_row > rows.size() || row_count > rows.size() - first_row)
            throw std::out_of_range{"Semantic paged row-range view escapes its source segment"};
        view.paged_rows_ = std::move(rows);
        view.first_row_ = first_row;
        view.row_count_ = row_count;
        return view;
    }

    /// Returns the selected row count.
    /// @return Number of readable rows.
    [[nodiscard]] std::size_t size() const noexcept { return row_count_; }

    /// Reports whether the selection is empty.
    /// @return True when no rows were selected.
    [[nodiscard]] bool empty() const noexcept { return row_count_ == 0U; }

    /// Returns a contiguous pointer only when the selected range is resident or contiguous-backed.
    /// @return Pointer to contiguous rows, or null when the rows must be paged one at a time.
    [[nodiscard]] const Row* data() const noexcept { return paged_rows_ ? nullptr : borrowed_rows_.data(); }

    /// Begins traversing the selected rows.
    /// @return Iterator over the first selected row.
    [[nodiscard]] const_iterator begin() const noexcept { return const_iterator{*this, 0U}; }

    /// Returns the one-past-end iterator.
    /// @return Iterator after the selected rows.
    [[nodiscard]] const_iterator end() const noexcept { return const_iterator{*this, row_count_}; }

    /// Returns one row by value without exposing a reference into a page or iterator cache.
    /// @param index Zero-based ordinal within this selected range.
    /// @return Independent copy of the requested fixed-layout row.
    /// @errors Throws std::out_of_range when the ordinal is outside this range and std::runtime_error on page failure.
    [[nodiscard]] Row operator[](std::size_t index) const {
        if (index >= row_count_)
            throw std::out_of_range{"Semantic row-range index is out of bounds"};
        if (!paged_rows_)
            return borrowed_rows_[index];
        auto row = paged_rows_->read(first_row_ + index);
        if (!row)
            throw std::runtime_error{"A paged semantic row range could not read its row: " + row.error().message};
        return std::move(*row);
    }

    /// Returns the first selected row by value, including when the range is page-backed.
    /// @return First row in the selected range.
    /// @errors Throws std::out_of_range when the selection is empty and std::runtime_error on page read failure.
    [[nodiscard]] Row front() const {
        if (empty())
            throw std::out_of_range{"The first row of an empty semantic range was requested"};
        return (*this)[0U];
    }

    /// Returns the final selected row by value, including when the range is page-backed.
    /// @return Last row in the selected range.
    /// @errors Throws std::out_of_range when the selection is empty and std::runtime_error on page read failure.
    [[nodiscard]] Row back() const {
        if (empty())
            throw std::out_of_range{"The final row of an empty semantic range was requested"};
        return (*this)[row_count_ - 1U];
    }

    /// Selects a checked subrange without materializing page-backed rows.
    /// @param first_row First selected row relative to this view.
    /// @param row_count Number of selected rows.
    /// @return A zero-copy borrowed selection or a lazy selection retaining the same paged source.
    /// @errors Throws std::out_of_range when the requested selection escapes this view.
    [[nodiscard]] SemanticRowRangeView subrange(std::size_t first_row, std::size_t row_count) const {
        if (first_row > row_count_ || row_count > row_count_ - first_row)
            throw std::out_of_range{"Semantic row-range subrange is out of bounds"};
        if (row_count == 0U)
            return {};
        if (paged_rows_)
            return paged(*paged_rows_, first_row_ + first_row, row_count);
        return borrowed(borrowed_rows_.subspan(first_row, row_count));
    }

private:
    /// Stable zero-copy rows for resident or contiguous-backed tables.
    std::span<const Row> borrowed_rows_;
    /// Paged source and its generation owner; it holds no cached page lease between row reads.
    std::optional<recode::core::contracts::SemanticPagedRowView<Row>> paged_rows_;
    /// First selected row when the view refers to page-backed storage.
    std::size_t first_row_{};
    /// Number of rows in either representation.
    std::size_t row_count_{};
};

/// Row-range iterators retain their own source descriptor and therefore do not depend on the view object's lifetime.
export namespace std::ranges {
template <typename Row>
inline constexpr bool enable_borrowed_range<::SemanticRowRangeView<Row>> = true;
}

/// Owns one semantic row table during construction and can later bind it to immutable external row storage.
/// Contiguous backing supports legacy stable references; page backing supports copy-out reads through a bounded
/// provider. Storage ownership remains type-erased from any file-system or service implementation.
/// @tparam Row Fixed-layout row type whose backing representation is supplied by a service implementation.
/// @invariants Backed row counts remain stable until detach; paged backing never exposes a borrowed row reference,
///             and mutation materializes an independent resident copy before changing row contents.
export template <typename Row>
class SemanticRowTable final {
public:
    /// Row type stored by this table.
    using value_type = Row;

    /// Forward iterator whose dereference preserves contiguous references or copies one page-backed row.
    class const_iterator final {
    public:
        /// Row type returned by dereference.
        using value_type = Row;
        /// Signed ordinal difference supported by the input-iterator contract.
        using difference_type = std::ptrdiff_t;
        /// Reference type valid until this iterator advances or is dereferenced again.
        using reference = const Row&;
        /// Pointer type returned by operator->.
        using pointer = const Row*;
        /// Category advertised to legacy multipass range algorithms.
        using iterator_category = std::forward_iterator_tag;
        /// C++20 iterator concept advertised to ranges algorithms.
        using iterator_concept = std::forward_iterator_tag;

        /// Creates a singular iterator for default-initializable input-iterator algorithms.
        const_iterator() = default;

        /// Reads the current row while keeping a page-backed copy inside this iterator when needed.
        /// @return Reference to the row, valid until this iterator advances or is dereferenced again.
        /// @errors Throws std::out_of_range when the iterator is singular or past the final row and
        ///         std::runtime_error when a bounded page provider cannot read the row.
        [[nodiscard]] reference operator*() const {
            if (!table_ || index_ >= table_->size())
                throw std::out_of_range{"Semantic row-table iterator is not dereferenceable"};
            if (!table_->paged_backing_)
                return table_->data()[index_];
            auto row = table_->read(index_);
            if (!row)
                throw std::runtime_error{"A paged semantic row iterator could not read its row: " +
                                         row.error().message};
            cached_row_ = std::move(*row);
            return *cached_row_;
        }

        /// Returns the address of the current row through the same lifetime contract as dereference.
        /// @return Pointer to the current row or to this iterator's page-backed copy.
        [[nodiscard]] pointer operator->() const { return std::addressof(operator*()); }

        /// Advances to the next dense row and releases this iterator's previous copied row.
        /// @return This iterator at the next row.
        const_iterator& operator++() {
            if (!table_ || index_ >= table_->size())
                throw std::out_of_range{"Semantic row-table iterator cannot advance past the final row"};
            ++index_;
            cached_row_.reset();
            return *this;
        }

        /// Advances to the next dense row while preserving the previous independent iterator position.
        /// @return A copy of this iterator before advancement.
        const_iterator operator++(int) {
            auto previous = *this;
            ++(*this);
            return previous;
        }

        /// Compares row-table identity and dense ordinal for single-pass range termination.
        /// @param left First iterator to compare.
        /// @param right Second iterator to compare.
        /// @return True when both iterators identify the same table position.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.table_ == right.table_ && left.index_ == right.index_;
        }

    private:
        /// Creates an iterator over one dense row-table position.
        /// @param table Source table whose immutable rows are visited.
        /// @param index Zero-based row ordinal, including the one-past-end position.
        const_iterator(const SemanticRowTable* table, std::size_t index) : table_{table}, index_{index} {}

        /// Table whose resident, contiguous, or paged rows are visited.
        const SemanticRowTable* table_{};
        /// Current dense row ordinal.
        std::size_t index_{};
        /// Iterator-owned copy keeping a paged row reference valid through the current loop iteration.
        mutable std::optional<Row> cached_row_;

        friend class SemanticRowTable;
    };

    /// Creates an empty table ready to receive builder rows.
    SemanticRowTable() = default;

    /// Copies resident rows or shares an immutable contiguous/page-backed owner.
    /// @param other Existing table whose row sequence is copied exactly.
    /// @post Mutating the copy materializes independent rows and cannot alter the source table.
    SemanticRowTable(const SemanticRowTable& other)
        : rows_{other.rows_}, backing_owner_{other.backing_owner_}, backing_rows_{other.backing_rows_},
          backing_size_{other.backing_size_}, paged_backing_{other.paged_backing_} {}

    /// Copies resident rows or shares an immutable contiguous/page-backed owner.
    /// @param other Existing table whose row sequence replaces this table.
    /// @return This table after replacement.
    /// @post Mutating this table cannot alter another table that shares its previous backing owner.
    SemanticRowTable& operator=(const SemanticRowTable& other) {
        if (this == &other)
            return *this;
        if (other.is_backed())
            std::vector<Row>{}.swap(rows_);
        else
            rows_ = other.rows_;
        backing_owner_ = other.backing_owner_;
        backing_rows_ = other.backing_rows_;
        backing_size_ = other.backing_size_;
        paged_backing_ = other.paged_backing_;
        return *this;
    }

    /// Transfers resident rows or a pinned immutable span without copying row payloads.
    /// @param other Table whose storage is transferred.
    /// @return This table after transfer.
    SemanticRowTable(SemanticRowTable&& other) noexcept = default;

    /// Transfers resident rows or a pinned immutable span without copying row payloads.
    /// @param other Table whose storage replaces this table.
    /// @return This table after transfer.
    SemanticRowTable& operator=(SemanticRowTable&& other) noexcept = default;

    /// Replaces the current rows with a resident vector produced by a builder pass.
    /// @param rows Fully constructed rows that become this table's mutable resident staging data.
    /// @return This table after replacement.
    /// @post Any previous external mapping is released and the vector's capacity is retained.
    SemanticRowTable& operator=(std::vector<Row>&& rows) {
        backing_owner_.reset();
        backing_rows_ = nullptr;
        backing_size_ = 0U;
        paged_backing_.reset();
        rows_ = std::move(rows);
        return *this;
    }

    /// Returns the number of rows in resident, contiguous, or paged storage.
    /// @return Stable row count; backed tables cannot be resized without materialization.
    [[nodiscard]] std::size_t size() const noexcept {
        if (paged_backing_)
            return paged_backing_->size();
        return backing_owner_ ? backing_size_ : rows_.size();
    }

    /// Returns whether this table contains no rows.
    /// @return True when the current row count is zero.
    [[nodiscard]] bool empty() const noexcept { return size() == 0U; }

    /// Reports resident vector capacity without counting external mapped bytes as heap capacity.
    /// @return Number of rows currently allocated in the ordinary vector.
    [[nodiscard]] std::size_t capacity() const noexcept { return rows_.capacity(); }

    /// Reports whether rows are held by immutable external backing.
    /// @return True for contiguous backing or a bounded page-backed view.
    [[nodiscard]] bool is_backed() const noexcept {
        return static_cast<bool>(backing_owner_) || paged_backing_.has_value();
    }

    /// Reports whether rows are served by an evictable bounded page source.
    /// @return True when this table uses a typed SemanticPagedRowView backing.
    [[nodiscard]] bool is_paged_backed() const noexcept { return paged_backing_.has_value(); }

    /// Reports the bounded page-cache counters when this table uses page-backed storage.
    /// @return Source counters, or no value for resident and contiguous-backed tables.
    [[nodiscard]] std::optional<recode::core::contracts::SemanticRowPageStoreStatistics>
    page_store_statistics() const noexcept {
        if (!paged_backing_)
            return std::nullopt;
        return paged_backing_->page_statistics();
    }

    /// Reports the row payload bytes supplied by any external backing storage.
    /// @return Fixed row bytes, excluding file headers, alignment, and allocator metadata.
    [[nodiscard]] std::size_t backed_bytes() const noexcept {
        if (!is_backed() || size() > std::numeric_limits<std::size_t>::max() / sizeof(Row))
            return 0U;
        return size() * sizeof(Row);
    }

    /// Returns a checked forward iterator over resident, contiguous-backed, or page-backed rows.
    /// @return Iterator at dense row zero, including the one-past-end position for an empty table.
    [[nodiscard]] const_iterator begin() const { return const_iterator{this, 0U}; }

    /// Returns the one-past-end checked input iterator.
    /// @return Iterator after the final dense row.
    [[nodiscard]] const_iterator end() const { return const_iterator{this, size()}; }

    /// Returns a checked forward iterator over resident, contiguous-backed, or page-backed rows.
    /// @return Iterator at dense row zero, including the one-past-end position for an empty table.
    [[nodiscard]] const_iterator begin() { return const_iterator{this, 0U}; }

    /// Returns the one-past-end checked input iterator.
    /// @return Iterator after the final dense row.
    [[nodiscard]] const_iterator end() { return const_iterator{this, size()}; }

    /// Returns the first checked row iterator through the const naming convention used by range algorithms.
    /// @return Iterator at dense row zero.
    [[nodiscard]] const_iterator cbegin() const { return begin(); }

    /// Returns the one-past-end checked row iterator through the const naming convention used by range algorithms.
    /// @return Iterator after the final dense row.
    [[nodiscard]] const_iterator cend() const { return end(); }

    /// Returns a pointer to resident or contiguous-backed rows.
    /// @return Pointer to the first row, or null for an empty table.
    /// @errors Throws std::logic_error when rows use paged backing because no stable contiguous pointer exists.
    [[nodiscard]] const Row* data() const {
        if (paged_backing_)
            throw std::logic_error{"A paged semantic row table has no stable contiguous data pointer; use read()"};
        if (backing_owner_)
            return backing_rows_;
        return rows_.data();
    }

    /// Returns one row by value while the provider pins its source pages.
    /// @param index Zero-based dense row ordinal within this table.
    /// @return A copy of the requested row, or a diagnostic for invalid indexes or page-source failures.
    /// @errors Returns invalid_argument for an out-of-range index and forwards page-source errors.
    [[nodiscard]] recode::core::Result<Row> read(std::size_t index) const {
        if (index >= size())
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument,
                "Semantic row-table index is out of range"));
        if (paged_backing_)
            return paged_backing_->read(index);
        if (backing_owner_)
            return backing_rows_[index];
        return rows_[index];
    }

    /// Copies a checked dense range without exposing references into an evictable page frame.
    /// @param first_row Zero-based row ordinal at the start of the requested range.
    /// @param row_count Number of adjacent rows to copy.
    /// @return Independent rows, or a diagnostic when the range is invalid or a page read fails.
    /// @errors Returns invalid_argument for an escaping range and forwards page-source diagnostics.
    [[nodiscard]] recode::core::Result<std::vector<Row>> read_range(std::size_t first_row,
                                                                     std::size_t row_count) const
        requires std::default_initializable<Row> {
        if (first_row > size() || row_count > size() - first_row)
            return std::unexpected(recode::core::Error::make(
                recode::core::DiagnosticCode::invalid_argument,
                "Semantic row-table range is out of bounds"));
        if (paged_backing_)
            return paged_backing_->read_range(first_row, row_count);
        if (row_count == 0U)
            return std::vector<Row>{};
        const auto* source = backing_owner_ ? backing_rows_ : rows_.data();
        return std::vector<Row>(source + first_row, source + first_row + row_count);
    }

    /// Returns a lifetime-safe view over a selected range of rows.
    /// Contiguous tables remain zero-copy; paged views retain the shared source and copy one row per iterator position.
    /// @param first_row Zero-based dense row ordinal at the beginning of the range.
    /// @param row_count Number of adjacent rows to expose.
    /// @return Borrowed contiguous or lazy page-backed range with stable row identity.
    /// @errors Throws std::out_of_range for an escaping range; row iterator dereference may throw on page I/O failure.
    /// @sideeffects A paged view retains only the shared source descriptor and one iterator's current row copy.
    [[nodiscard]] SemanticRowRangeView<Row> read_range_view(std::size_t first_row, std::size_t row_count) const
        requires std::default_initializable<Row> {
        if (first_row > size() || row_count > size() - first_row)
            throw std::out_of_range{"Semantic row-table view range is out of bounds"};
        if (row_count == 0U)
            return {};
        if (paged_backing_)
            return SemanticRowRangeView<Row>::paged(*paged_backing_, first_row, row_count);
        const auto* source = backing_owner_ ? backing_rows_ : rows_.data();
        return SemanticRowRangeView<Row>::borrowed(std::span<const Row>{source + first_row, row_count});
    }

    /// Returns a checked read-only row by dense index.
    /// @param index Zero-based row index within this table.
    /// @return Reference to the requested row.
    /// @errors Throws std::out_of_range when index is not within size().
    [[nodiscard]] const Row& operator[](std::size_t index) const {
        if (index >= size())
            throw std::out_of_range{"Semantic row-table index is out of range"};
        if (paged_backing_)
            throw std::logic_error{"A paged semantic row table requires value access through read()"};
        return data()[index];
    }

    /// Returns the first immutable row from resident or contiguous-backed storage.
    /// @return Reference to row zero.
    /// @errors Throws std::out_of_range when empty or std::logic_error when rows use paged backing.
    [[nodiscard]] const Row& front() const {
        if (empty())
            throw std::out_of_range{"The first row of an empty semantic row table was requested"};
        if (paged_backing_)
            throw std::logic_error{"A paged semantic row table requires value access through read()"};
        return data()[0U];
    }

    /// Returns the final immutable row from resident or contiguous-backed storage.
    /// @return Reference to the final row.
    /// @errors Throws std::out_of_range when empty or std::logic_error when rows use paged backing.
    [[nodiscard]] const Row& back() const {
        if (empty())
            throw std::out_of_range{"The final row of an empty semantic row table was requested"};
        if (paged_backing_)
            throw std::logic_error{"A paged semantic row table requires value access through read()"};
        return data()[size() - 1U];
    }

    /// Reserves resident construction capacity.
    /// @param requested_rows Minimum row capacity required by the builder.
    /// @return No value; an externally backed table is detached into independent resident rows first.
    void reserve(std::size_t requested_rows) {
        materialize();
        rows_.reserve(requested_rows);
    }

    /// Changes the dense row count while detaching an immutable mapping before any edit.
    /// @param requested_rows New row count; appended rows are value-initialized by the row type.
    /// @return No value; existing prefix rows retain their dense indexes.
    /// @errors Propagates allocation failure or a row type's default-construction error when growing.
    /// @sideeffects A backed table becomes an independent resident table before resizing.
    void resize(std::size_t requested_rows) {
        materialize();
        rows_.resize(requested_rows);
    }

    /// Reserves enough resident capacity for an append batch while preserving geometric vector growth.
    /// @param additional_rows Number of rows that the caller is about to append.
    /// @return No value; a mapped table is detached before the requested rows are appended.
    /// @errors Throws std::length_error when the requested row count exceeds the vector's addressable range.
    /// @sideeffects Capacity grows by at least the requested amount and typically doubles to avoid per-row reallocations.
    void reserve_for_append(std::size_t additional_rows) {
        if (additional_rows == 0U)
            return;
        materialize();
        const auto maximum = rows_.max_size();
        if (additional_rows > maximum - rows_.size())
            throw std::length_error{"Semantic row-table append exceeds the host addressable range"};
        const auto required = rows_.size() + additional_rows;
        if (required <= rows_.capacity())
            return;
        const auto grown_capacity = rows_.capacity() == 0U ? std::size_t{1U}
            : rows_.capacity() > maximum / 2U ? maximum : rows_.capacity() * 2U;
        rows_.reserve(std::max(required, grown_capacity));
    }

    /// Appends one copied construction row.
    /// @param row Row value to append to this table.
    /// @return No value; backed tables first detach into independent resident storage.
    void push_back(const Row& row) {
        materialize();
        rows_.push_back(row);
    }

    /// Appends one moved construction row.
    /// @param row Row value whose storage is transferred into this table.
    /// @return No value; backed tables first detach into independent resident storage.
    void push_back(Row&& row) {
        materialize();
        rows_.push_back(std::move(row));
    }

    /// Replaces one dense row after detaching immutable backing for a local edit.
    /// @param index Existing row ordinal to replace.
    /// @param row Fully validated replacement value.
    /// @return No value; all other row ordinals remain stable.
    /// @errors Throws std::out_of_range when index is outside the table and propagates allocation/copy errors.
    void replace_at(std::size_t index, Row row) {
        if (index >= size())
            throw std::out_of_range{"Semantic row-table replacement index is out of range"};
        materialize();
        rows_[index] = std::move(row);
    }

    /// Replaces one resident row after detaching an immutable external span when necessary.
    /// @param index Dense row index to replace.
    /// @param row New row value assigned at that index.
    /// @return No value; row count and every other row's identity stay unchanged.
    /// @errors Throws std::out_of_range when index is not present and may propagate allocation errors while detaching.
    void replace(std::size_t index, Row row) {
        materialize();
        rows_.at(index) = std::move(row);
    }

    /// Applies one bounded in-place update after detaching a shared immutable mapping when needed.
    /// @tparam Updater Callable that mutates one row without retaining its reference beyond the call.
    /// @param index Dense row index to update.
    /// @param updater Function that applies a local field update to the selected resident row.
    /// @return No value; table row identity and order remain unchanged.
    /// @errors Throws std::out_of_range for an invalid index and may propagate allocation failure while detaching.
    /// @sideeffects Materializes this table if its current rows are externally backed.
    template <typename Updater>
    void modify(std::size_t index, Updater&& updater) {
        if (index >= size())
            throw std::out_of_range{"Semantic row-table index is out of range"};
        materialize();
        std::invoke(std::forward<Updater>(updater), rows_.at(index));
    }

    /// Appends another table's construction rows without keeping a duplicate batch in memory.
    /// @param source Table whose rows are transferred when resident or copied when externally backed.
    /// @return No value; source becomes empty after resident transfer and remains unchanged after backed copying.
    /// @post Existing destination rows stay in order before every appended source row.
    void append_from(SemanticRowTable& source) {
        if (this == &source || source.empty())
            return;
        if (empty() && !backing_owner_ && rows_.empty()) {
            *this = std::move(source);
            return;
        }
        materialize();
        if (source.paged_backing_) {
            if (source.size() > rows_.max_size() - rows_.size())
                throw std::length_error{"Paged semantic row-table append exceeds the host addressable range"};
            rows_.reserve(rows_.size() + source.size());
            for (std::size_t index = 0U; index < source.size(); ++index) {
                auto row = source.read(index);
                if (!row)
                    throw std::runtime_error{"A paged semantic row table could not be copied during append: " +
                                             row.error().message};
                rows_.push_back(std::move(*row));
            }
            return;
        }
        if (source.backing_owner_) {
            rows_.insert(rows_.end(), source.begin(), source.end());
            return;
        }
        rows_.insert(rows_.end(), std::make_move_iterator(source.rows_.begin()),
                     std::make_move_iterator(source.rows_.end()));
        source.clear();
    }

    /// Appends a contiguous range of rows after reserving mutable resident storage.
    /// @tparam Iterator Iterator type providing readable Row values.
    /// @tparam Sentinel End marker compatible with Iterator.
    /// @param first First row to append.
    /// @param last End marker for the appended range.
    /// @return No value; the table detaches immutable backing before appending.
    /// @pre The input range does not refer to this table's current storage.
    /// @errors May propagate allocation or row-copy failures; already appended rows remain valid table rows.
    template <std::input_iterator Iterator, std::sentinel_for<Iterator> Sentinel>
    void append_range(Iterator first, Sentinel last) {
        materialize();
        rows_.insert(rows_.end(), std::move(first), std::move(last));
    }

    /// Replaces all rows with a range from a builder-owned queue or another input range.
    /// @tparam Iterator Iterator type providing readable Row values.
    /// @tparam Sentinel End marker compatible with Iterator.
    /// @param first First row in the replacement range.
    /// @param last End marker for the replacement range.
    /// @return No value; any current resident or backed rows are released before the replacement is copied.
    /// @post The destination contains exactly the input range in its original order.
    /// @pre The input range does not refer to this table's current storage.
    /// @errors May propagate allocation failures while copying the replacement rows.
    template <std::input_iterator Iterator, std::sentinel_for<Iterator> Sentinel>
    void assign(Iterator first, Sentinel last) {
        clear();
        rows_.assign(std::move(first), std::move(last));
    }

    /// Constructs one row in resident storage and returns it to the builder.
    /// @tparam Arguments Constructor argument types for Row.
    /// @param arguments Arguments forwarded to Row's constructor.
    /// @return Mutable reference to the newly appended resident row.
    template <typename... Arguments>
    Row& emplace_back(Arguments&&... arguments) {
        materialize();
        return rows_.emplace_back(std::forward<Arguments>(arguments)...);
    }

    /// Sorts a resident build table before publication.
    /// @tparam Compare Strict weak ordering for two Row values.
    /// @param compare Comparator defining the canonical posting order.
    /// @return No value; an externally backed table is rejected because published rows are immutable.
    /// @errors Throws std::logic_error if sorting is requested after external backing has been attached.
    template <typename Compare>
    void sort(Compare compare) {
        if (is_backed())
            throw std::logic_error{"An externally backed semantic row table is immutable"};
        std::ranges::sort(rows_, std::move(compare));
    }

    /// Removes adjacent duplicate construction rows after the caller establishes canonical ordering.
    /// @pre Rows are sorted so every equal row is adjacent.
    /// @post Row order is preserved and one copy of each adjacent equal run remains.
    /// @sideeffects Materializes immutable backing first, so mutation cannot change another model generation.
    void erase_adjacent_duplicates() requires std::equality_comparable<Row> {
        materialize();
        rows_.erase(std::unique(rows_.begin(), rows_.end()), rows_.end());
    }

    /// Drops all current rows and releases any external backing owner.
    /// @return No value; the table becomes empty and ready for construction.
    void clear() noexcept {
        std::vector<Row>{}.swap(rows_);
        backing_owner_.reset();
        backing_rows_ = nullptr;
        backing_size_ = 0U;
        paged_backing_.reset();
    }

    /// Releases unused vector capacity when a table has no rows and therefore needs no mapping segment.
    /// @return No value; nonempty tables are left unchanged.
    void release_empty_resident_capacity() noexcept {
        if (rows_.empty() && !is_backed())
            std::vector<Row>{}.swap(rows_);
    }

    /// Binds this table to a service-owned immutable contiguous row span and releases its resident vector capacity.
    /// @tparam Owner Storage owner type that keeps rows alive for the full model lifetime.
    /// @param owner Shared owner for the external mapped or otherwise stable row buffer.
    /// @param rows Pointer to the first external row; must remain stable while owner remains alive.
    /// @param row_count Number of external rows; zero rows are represented by an empty resident table.
    /// @return No value; later append/reserve operations detach before mutation.
    /// @pre Row is trivially copyable and the external span contains row_count aligned Row objects.
    /// @errors Throws std::invalid_argument for a missing owner, a null nonempty span, or a row count overflow.
    template <typename Owner>
    void attach_backing(std::shared_ptr<Owner> owner, const Row* rows, std::size_t row_count) {
        static_assert(std::is_trivially_copyable_v<Row>,
                      "External semantic row tables require a trivially copyable fixed-layout row type");
        if (row_count == 0U) {
            clear();
            return;
        }
        if (!owner || !rows || row_count > std::numeric_limits<std::size_t>::max() / sizeof(Row))
            throw std::invalid_argument{"External semantic row-table backing is invalid"};
        backing_owner_ = std::move(owner);
        backing_rows_ = rows;
        backing_size_ = row_count;
        paged_backing_.reset();
        std::vector<Row>{}.swap(rows_);
    }

    /// Binds this table to a bounded immutable page-backed row view and releases contiguous resident storage.
    /// @param rows Checked typed view that copies rows while its source pages are pinned.
    /// @return No value; dense row ordinals and the table's logical identity remain unchanged.
    /// @sideeffects Existing resident or contiguous backing is released after the new view is installed.
    void attach_paged_backing(recode::core::contracts::SemanticPagedRowView<Row> rows) {
        if (rows.empty()) {
            clear();
            return;
        }
        backing_owner_.reset();
        backing_rows_ = nullptr;
        backing_size_ = 0U;
        std::vector<Row>{}.swap(rows_);
        paged_backing_ = std::move(rows);
    }

private:
    /// Copies an immutable external view only when a caller resumes construction or changes row membership.
    /// @return No value; all future mutation affects this table alone.
    void materialize() {
        if (paged_backing_) {
            std::vector<Row> replacement;
            replacement.reserve(paged_backing_->size());
            for (std::size_t index = 0U; index < paged_backing_->size(); ++index) {
                auto row = paged_backing_->read(index);
                if (!row)
                    throw std::runtime_error{"A paged semantic row table could not be materialized: " +
                                             row.error().message};
                replacement.push_back(std::move(*row));
            }
            rows_ = std::move(replacement);
            paged_backing_.reset();
            backing_owner_.reset();
            backing_rows_ = nullptr;
            backing_size_ = 0U;
            return;
        }
        if (!backing_owner_)
            return;
        std::vector<Row> replacement;
        replacement.reserve(backing_size_);
        replacement.insert(replacement.end(), backing_rows_, backing_rows_ + backing_size_);
        rows_ = std::move(replacement);
        backing_owner_.reset();
        backing_rows_ = nullptr;
        backing_size_ = 0U;
    }

    /// Mutable staging rows retained only until immutable backing is attached.
    std::vector<Row> rows_;
    /// Type-erased service owner pinning backing_rows_ for the duration of this table.
    std::shared_ptr<const void> backing_owner_;
    /// Read-only dense row range supplied by backing_owner_.
    const Row* backing_rows_{};
    /// Number of rows in backing_rows_.
    std::size_t backing_size_{};
    /// Bounded immutable alternative used when row references must not outlive a page lease.
    std::optional<recode::core::contracts::SemanticPagedRowView<Row>> paged_backing_;
};

