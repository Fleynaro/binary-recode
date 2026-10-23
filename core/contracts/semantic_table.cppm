// Module purpose: This module defines a small vector-like owner for semantic index rows that may transition from
// mutable in-memory construction to immutable externally backed storage. It keeps dense row identity and random
// access semantics while allowing a service-owned mapping to outlive the builder and remain pinned by the model.
export module recode.core.contracts.semantic_table;

import std;

/// Owns one semantic row table during construction and can later bind it to an immutable external row span.
/// The backing owner is type-erased so Core contracts do not depend on a file system, mapping API, or storage service.
/// @tparam Row Fixed-layout row type whose backing representation is supplied by a service implementation.
/// @invariants A bound backing owner pins the exact stable span until detach/destruction; row counts never change
///             while backed, and mutation first materializes an independent resident copy.
export template <typename Row>
class SemanticRowTable final {
public:
    /// Row type stored by this table.
    using value_type = Row;

    /// Iterator type for both resident and externally backed read access.
    using const_iterator = const Row*;

    /// Creates an empty table ready to receive builder rows.
    SemanticRowTable() = default;

    /// Copies resident rows or shares a pinned immutable backing span.
    /// @param other Existing table whose row sequence is copied exactly.
    /// @post Mutating the copy materializes independent rows and cannot alter the source table.
    SemanticRowTable(const SemanticRowTable& other)
        : rows_{other.rows_}, backing_owner_{other.backing_owner_}, backing_rows_{other.backing_rows_},
          backing_size_{other.backing_size_} {}

    /// Copies resident rows or shares a pinned immutable backing span.
    /// @param other Existing table whose row sequence replaces this table.
    /// @return This table after replacement.
    /// @post Mutating this table cannot alter another table that shares its previous backing owner.
    SemanticRowTable& operator=(const SemanticRowTable& other) {
        if (this == &other)
            return *this;
        if (other.backing_owner_)
            std::vector<Row>{}.swap(rows_);
        else
            rows_ = other.rows_;
        backing_owner_ = other.backing_owner_;
        backing_rows_ = other.backing_rows_;
        backing_size_ = other.backing_size_;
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
        rows_ = std::move(rows);
        return *this;
    }

    /// Returns the number of rows in either resident or backed storage.
    /// @return Stable row count; backed tables cannot be resized without materialization.
    [[nodiscard]] std::size_t size() const noexcept {
        return backing_owner_ ? backing_size_ : rows_.size();
    }

    /// Returns whether this table contains no rows.
    /// @return True when the current row count is zero.
    [[nodiscard]] bool empty() const noexcept { return size() == 0U; }

    /// Reports resident vector capacity without counting external mapped bytes as heap capacity.
    /// @return Number of rows currently allocated in the ordinary vector.
    [[nodiscard]] std::size_t capacity() const noexcept { return rows_.capacity(); }

    /// Reports whether rows are currently held by an externally owned immutable span.
    /// @return True when an external backing owner currently supplies table rows.
    [[nodiscard]] bool is_backed() const noexcept { return static_cast<bool>(backing_owner_); }

    /// Reports the row payload bytes supplied by external backing storage.
    /// @return Fixed row bytes, excluding file headers, alignment, and allocator metadata.
    [[nodiscard]] std::size_t backed_bytes() const noexcept {
        if (!backing_owner_ || backing_size_ > std::numeric_limits<std::size_t>::max() / sizeof(Row))
            return 0U;
        return backing_size_ * sizeof(Row);
    }

    /// Returns a stable read-only view over every row.
    /// @return Pointer to the first row, or an equal begin/end pointer for an empty table.
    [[nodiscard]] const_iterator begin() const noexcept { return data(); }

    /// Returns the one-past-end read-only iterator.
    /// @return Pointer immediately after the last row.
    [[nodiscard]] const_iterator end() const noexcept {
        const auto* first = data();
        return size() == 0U ? first : first + size();
    }

    /// Returns a stable read-only view over every row.
    /// @return Pointer to the first row, or an equal begin/end pointer for an empty table.
    [[nodiscard]] const_iterator begin() noexcept { return data(); }

    /// Returns the one-past-end read-only iterator.
    /// @return Pointer immediately after the last row.
    [[nodiscard]] const_iterator end() noexcept {
        const auto* first = data();
        return size() == 0U ? first : first + size();
    }

    /// Returns a stable read-only view over every row.
    /// @return Pointer to the first row, or null for an empty table.
    [[nodiscard]] const Row* data() const noexcept {
        if (backing_owner_)
            return backing_rows_;
        return rows_.data();
    }

    /// Returns a checked read-only row by dense index.
    /// @param index Zero-based row index within this table.
    /// @return Reference to the requested row.
    /// @errors Throws std::out_of_range when index is not within size().
    [[nodiscard]] const Row& operator[](std::size_t index) const {
        if (index >= size())
            throw std::out_of_range{"Semantic row-table index is out of range"};
        return data()[index];
    }

    /// Returns the first immutable row in the current storage.
    /// @return Reference to row zero.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] const Row& front() const {
        if (empty())
            throw std::out_of_range{"The first row of an empty semantic row table was requested"};
        return data()[0U];
    }

    /// Returns the final immutable row in the current storage.
    /// @return Reference to the final row.
    /// @errors Throws std::out_of_range when the table is empty.
    [[nodiscard]] const Row& back() const {
        if (empty())
            throw std::out_of_range{"The final row of an empty semantic row table was requested"};
        return data()[size() - 1U];
    }

    /// Reserves resident construction capacity.
    /// @param requested_rows Minimum row capacity required by the builder.
    /// @return No value; an externally backed table is detached into independent resident rows first.
    void reserve(std::size_t requested_rows) {
        materialize();
        rows_.reserve(requested_rows);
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

    /// Replaces one resident row after detaching an immutable external span when necessary.
    /// @param index Dense row index to replace.
    /// @param row New row value assigned at that index.
    /// @return No value; row count and every other row's identity stay unchanged.
    /// @errors Throws std::out_of_range when index is not present and may propagate allocation errors while detaching.
    void replace(std::size_t index, Row row) {
        materialize();
        rows_.at(index) = std::move(row);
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
        if (backing_owner_)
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
    }

    /// Releases unused vector capacity when a table has no rows and therefore needs no mapping segment.
    /// @return No value; nonempty tables are left unchanged.
    void release_empty_resident_capacity() noexcept {
        if (rows_.empty() && !backing_owner_)
            std::vector<Row>{}.swap(rows_);
    }

    /// Binds this table to a service-owned immutable row span and releases its resident vector capacity.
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
        std::vector<Row>{}.swap(rows_);
    }

private:
    /// Copies an immutable external view only when a caller resumes construction or changes row membership.
    /// @return No value; all future mutation affects this table alone.
    void materialize() {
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
};

