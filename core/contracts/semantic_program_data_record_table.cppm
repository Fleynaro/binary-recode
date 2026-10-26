// Module purpose: This module provides compact, page-readable record tables for Program Semantic Model facts. Rows
// contain fixed-width coordinates and text spans; strings live in a flat arena and are materialized only on reads.
export module recode.core.contracts.semantic_program_data_record_table;

import std;
export import recode.core.contracts.semantic_table;
export import recode.core.contracts.semantic_paged_row_view;

export namespace recode::core::contracts {

/// Locates one UTF-8 string inside a flat semantic-record text arena.
struct SemanticProgramDataTextSpan final {
    /// Dense byte offset into the owning arena.
    std::uint64_t offset{};
    /// Number of bytes in the string; manifest identities are bounded well below this limit.
    std::uint32_t size{};
    /// Distinguishes an absent optional string from an explicitly present empty string.
    std::uint32_t present{};

    /// Compares exact arena coordinates and optional-presence state.
    friend bool operator==(const SemanticProgramDataTextSpan&, const SemanticProgramDataTextSpan&) = default;
};

/// Stores manifest text in one flat byte table and interns small repeated identity strings.
export class SemanticProgramDataStringArena final {
public:
    /// Appends or interns one string and returns its stable byte span.
    /// @param value String value to preserve exactly.
    /// @param intern Reuse an existing span when an identical interned value was already stored.
    /// @return A span into the arena; absent values are represented by the default span by the caller.
    /// @errors Throws length_error if the string or arena exceeds the compact row-coordinate representation.
    [[nodiscard]] SemanticProgramDataTextSpan store(std::string_view value, bool intern = false) {
        if (value.size() > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"Program data-manifest string exceeds its fixed-width length field"};
        if (intern) {
            if (const auto found = interned_.find(std::string{value}); found != interned_.end())
                return found->second;
        }
        if (value.size() > std::numeric_limits<std::uint64_t>::max() - bytes_.size())
            throw std::length_error{"Program data-manifest text arena exceeds its 64-bit offset field"};
        const SemanticProgramDataTextSpan span{static_cast<std::uint64_t>(bytes_.size()),
                                               static_cast<std::uint32_t>(value.size()), 1U};
        bytes_.append_range(value.begin(), value.end());
        if (intern)
            interned_.emplace(std::string{value}, span);
        return span;
    }

    /// Reconstructs a checked owning string without returning a reference into an evictable page.
    /// @param span Text coordinates from a compact semantic fact row.
    /// @return Exact string bytes, or empty when the span marks the value absent.
    /// @errors Throws out_of_range or runtime_error for malformed coordinates or backing I/O failure.
    [[nodiscard]] std::string read(SemanticProgramDataTextSpan span) const {
        if (span.present == 0U)
            return {};
        if (span.offset > std::numeric_limits<std::size_t>::max() ||
            span.size > std::numeric_limits<std::size_t>::max() - static_cast<std::size_t>(span.offset))
            throw std::out_of_range{"Program data-manifest text span exceeds host addressable coordinates"};
        auto bytes = bytes_.read_range(static_cast<std::size_t>(span.offset), span.size);
        if (!bytes)
            throw std::runtime_error{"Program data-manifest text could not be read: " + bytes.error().message};
        return std::string{bytes->begin(), bytes->end()};
    }

    /// Returns the immutable text-byte segment used by the spill subsystem.
    [[nodiscard]] const SemanticRowTable<char>& segment() const noexcept { return bytes_; }
    /// Returns the mutable text-byte segment while constructing or attaching backing.
    [[nodiscard]] SemanticRowTable<char>& segment() noexcept { return bytes_; }
    /// Reports bytes retained by the resident arena and its row-vector capacity.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        return static_cast<std::uint64_t>(bytes_.capacity());
    }
    /// Reports the number of text bytes, excluding unused vector capacity.
    [[nodiscard]] std::size_t size() const noexcept { return bytes_.size(); }
    /// Reports whether the arena owns any text bytes.
    [[nodiscard]] bool empty() const noexcept { return bytes_.empty(); }
    /// Releases temporary string-interning buckets after the arena becomes immutable.
    void release_interning_index() noexcept { std::unordered_map<std::string, SemanticProgramDataTextSpan>{}.swap(interned_); }

private:
    /// Compact text bytes shared by every row in the owning record table.
    SemanticRowTable<char> bytes_;
    /// Build-only index for address-space and module identity strings; digest payloads are appended once per row.
    std::unordered_map<std::string, SemanticProgramDataTextSpan> interned_;
};

/// Stores fixed-width semantic rows beside their flat text arena and returns owning values on demand.
/// @tparam Value Public fact value reconstructed by a checked row read.
/// @tparam Codec Codec defining the fixed row type and exact encode/decode transformation.
export template <typename Value, typename Codec> class SemanticProgramDataRecordTable final {
public:
    /// Public materialized value type.
    using value_type = Value;
    /// Trivially copyable row type used by the bounded page store.
    using storage_row_type = typename Codec::storage_row_type;

    static_assert(std::is_trivially_copyable_v<storage_row_type>,
                  "Program data-manifest page rows must have a fixed trivially copyable representation");

    /// Iterator materializes one independent owning fact value per position and never exposes a page reference.
    class const_iterator final {
    public:
        /// Materialized fact type.
        using value_type = Value;
        /// Dense ordinal distance type.
        using difference_type = std::ptrdiff_t;
        /// Reference to iterator-owned materialized storage.
        using reference = const Value&;
        /// Pointer to iterator-owned materialized storage.
        using pointer = const Value*;
        /// Reads one row per dereference and is multipass by dense row ordinal.
        using iterator_concept = std::forward_iterator_tag;
        /// Legacy iterator category for standard range algorithms.
        using iterator_category = std::forward_iterator_tag;

        /// Constructs a singular iterator.
        const_iterator() = default;
        /// Constructs an iterator for a dense record ordinal.
        const_iterator(const SemanticProgramDataRecordTable* owner, std::size_t index) noexcept
            : owner_{owner}, index_{index} {}

        /// Materializes the selected fact; advancing the iterator releases its prior owning copy.
        [[nodiscard]] reference operator*() const {
            if (!owner_ || index_ >= owner_->size())
                throw std::out_of_range{"Program data-manifest iterator is not dereferenceable"};
            if (!materialized_)
                materialized_ = owner_->get(index_);
            return *materialized_;
        }
        /// Returns the iterator-owned materialized fact.
        [[nodiscard]] pointer operator->() const { return std::addressof(operator*()); }
        /// Advances and drops the prior materialized fact.
        const_iterator& operator++() noexcept {
            ++index_;
            materialized_.reset();
            return *this;
        }
        /// Advances and returns the prior iterator state.
        const_iterator operator++(int) {
            auto previous = *this;
            ++*this;
            return previous;
        }
        /// Compares the owner and dense ordinal.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.owner_ == right.owner_ && left.index_ == right.index_;
        }
        /// Computes dense ordinal distance for range and test helpers.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) {
            if (left.owner_ != right.owner_)
                throw std::invalid_argument{"Program data-manifest iterators have different owners"};
            if (left.index_ >= right.index_)
                return static_cast<difference_type>(left.index_ - right.index_);
            return -static_cast<difference_type>(right.index_ - left.index_);
        }

    private:
        const SemanticProgramDataRecordTable* owner_{};
        std::size_t index_{};
        mutable std::optional<Value> materialized_;
    };

    /// Returns the number of dense facts.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }
    /// Reports whether no facts are present.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }
    /// Reports resident capacity of the fixed row table.
    [[nodiscard]] std::size_t capacity() const noexcept { return rows_.capacity(); }
    /// Reports whether nonempty row and text segments have immutable backing.
    [[nodiscard]] bool is_backed() const noexcept {
        return (rows_.empty() || rows_.is_backed()) && (text_.empty() || text_.segment().is_backed());
    }
    /// Reports whether every nonempty row and text segment uses bounded page backing.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return (rows_.empty() || rows_.is_paged_backed()) &&
               (text_.empty() || text_.segment().is_paged_backed()) && is_backed();
    }
    /// Returns the compact fact by dense ordinal.
    /// @errors Throws out_of_range for an invalid ordinal and runtime_error for failed page reads.
    [[nodiscard]] Value get(std::size_t index) const {
        auto row = rows_.read(index);
        if (!row)
            throw std::runtime_error{"Program data-manifest row could not be read: " + row.error().message};
        return Codec::decode(*row, text_);
    }
    /// Returns the fact at a dense ordinal as an owning value.
    [[nodiscard]] Value operator[](std::size_t index) const { return get(index); }
    /// Returns an owning copy of the first fact.
    [[nodiscard]] Value front() const {
        if (empty())
            throw std::out_of_range{"Program data-manifest table is empty"};
        return get(0U);
    }
    /// Returns an owning copy of the final fact.
    [[nodiscard]] Value back() const {
        if (empty())
            throw std::out_of_range{"Program data-manifest table is empty"};
        return get(size() - 1U);
    }
    /// Returns a compatibility input range over owning fact values.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }
    /// Returns the one-past-end iterator.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }
    /// Returns a compatibility non-const iterator; facts remain immutable through iteration.
    [[nodiscard]] const_iterator begin() noexcept { return {this, 0U}; }
    /// Returns a compatibility non-const end iterator.
    [[nodiscard]] const_iterator end() noexcept { return {this, size()}; }

    /// Appends one fact to resident construction storage.
    void push_back(const Value& value) { rows_.push_back(Codec::encode(value, text_)); }
    /// Appends one moved fact to resident construction storage.
    void push_back(Value&& value) { rows_.push_back(Codec::encode(value, text_)); }
    /// Replaces one fact while preserving its dense ordinal.
    void replace_at(std::size_t index, Value value) {
        rows_.replace_at(index, Codec::encode(value, text_));
    }
    /// Reserves fixed rows before a known-size build batch.
    void reserve(std::size_t row_count) { rows_.reserve(row_count); }
    /// Replaces all rows with an owning builder vector and releases that vector's allocations.
    void assign(std::vector<Value>&& values) {
        clear();
        rows_.reserve(values.size());
        for (auto& value : values) {
            rows_.push_back(Codec::encode(value, text_));
            // Release variable source strings as soon as their canonical bytes have been copied into the flat arena.
            // The source vector remains alive for dense ordinal order, but it no longer duplicates the completed
            // prefix's digest/module-label allocations during a large manifest conversion.
            Codec::release_source_payload(value);
        }
        std::vector<Value>{}.swap(values);
    }
    /// Appends source rows through owning copy-out, preserving source immutability and text lifetimes.
    void append_from(const SemanticProgramDataRecordTable& source) {
        if (this == &source || source.empty())
            return;
        rows_.reserve_for_append(source.size());
        for (std::size_t index = 0U; index < source.size(); ++index)
            push_back(source.get(index));
    }
    /// Removes all facts, bytes, and temporary interning entries.
    void clear() noexcept {
        rows_.clear();
        text_.segment().clear();
        text_.release_interning_index();
    }
    /// Releases temporary string interning state before a generation is published.
    void release_interning_index() noexcept { text_.release_interning_index(); }

    /// Exposes fixed rows to the shared page-spill subsystem.
    [[nodiscard]] const SemanticRowTable<storage_row_type>& row_segment() const noexcept { return rows_; }
    /// Exposes mutable fixed rows for backing attachment.
    [[nodiscard]] SemanticRowTable<storage_row_type>& row_segment() noexcept { return rows_; }
    /// Exposes the flat text arena to the shared page-spill subsystem.
    [[nodiscard]] const SemanticRowTable<char>& text_segment() const noexcept { return text_.segment(); }
    /// Exposes mutable text bytes for backing attachment.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_.segment(); }
    /// Reports logical bytes in both compact segments.
    [[nodiscard]] std::uint64_t payload_bytes() const noexcept {
        return static_cast<std::uint64_t>(rows_.size()) * sizeof(storage_row_type) +
               static_cast<std::uint64_t>(text_.size());
    }
    /// Reports resident row and text-vector capacity bytes.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        return static_cast<std::uint64_t>(rows_.capacity()) * sizeof(storage_row_type) +
               text_.resident_capacity_bytes();
    }
    /// Reports fixed-row and text bytes served from immutable backing.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return rows_.backed_bytes() + text_.segment().backed_bytes();
    }
    /// Attaches checked page views and releases all corresponding resident vectors.
    void attach_paged_backing(SemanticPagedRowView<storage_row_type> rows,
                              SemanticPagedRowView<char> text_bytes) {
        rows_.attach_paged_backing(std::move(rows));
        text_.segment().attach_paged_backing(std::move(text_bytes));
        text_.release_interning_index();
    }
    /// Binds fixed rows and text bytes to a primary-mapping store while retaining bounded-generation lifetimes.
    template <typename Owner>
    void attach_backing(std::shared_ptr<Owner> owner, const storage_row_type* rows, std::size_t row_count,
                        const char* text_bytes, std::size_t text_size) {
        rows_.attach_backing(owner, rows, row_count);
        text_.segment().attach_backing(std::move(owner), text_bytes, text_size);
        text_.release_interning_index();
    }

    /// Compares public facts rather than storage layout or current backing policy.
    friend bool operator==(const SemanticProgramDataRecordTable& left,
                           const SemanticProgramDataRecordTable& right) {
        if (left.size() != right.size())
            return false;
        for (std::size_t index = 0U; index < left.size(); ++index) {
            if (left.get(index) != right.get(index))
                return false;
        }
        return true;
    }

private:
    SemanticRowTable<storage_row_type> rows_;
    SemanticProgramDataStringArena text_;
};

} // namespace recode::core::contracts
