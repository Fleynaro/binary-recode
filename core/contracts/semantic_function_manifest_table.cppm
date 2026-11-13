// Module purpose: This module provides a compact owning directory for function manifests. Fixed-width metadata lives
// in pageable rows, and per-function identity strings plus deduplicated ABI/machine profiles share one flat pageable
// byte arena. Public reads decode owning values on demand, leaving no profile object dictionary resident.
export module recode.core.contracts.semantic_function_manifest_table;

import std;
import recode.core.address;
import recode.core.address_space;
import recode.core.abi_calling_convention;
import recode.core.identifiers;
import recode.core.storage_location;
import recode.core.contracts.semantic_function_manifest;
import recode.core.contracts.global_dfg;
import recode.core.contracts.semantic_paged_row_view;
import recode.core.contracts.semantic_table;

export namespace recode::core::contracts {

/// Stores function identity and source metadata as fixed rows plus flat text and deduplicated profile dictionaries.
/// Appends and replacements retain dense function ordinals; reads return owning values and never expose cache pages.
export class SemanticFunctionManifestTable final {
private:
    /// Fixed-width manifest payload; text strings are encoded together in one flat record per function.
    struct ManifestRow final {
        /// Numeric entry address within the address-space name stored in this row's text bundle.
        std::uint64_t entry_offset{};
        /// Module RVA when the corresponding presence flag is set.
        std::uint64_t module_relative_entry{};
        /// Counts retained from the exact graph body used by analysis.
        std::uint64_t source_instruction_count{};
        std::uint64_t source_exact_instruction_count{};
        std::uint64_t source_observed_byte_count{};
        std::uint64_t operation_count{};
        std::uint64_t value_count{};
        /// Flat text bundle location and size.
        std::uint64_t text_offset{};
        std::uint64_t text_size{};
        /// Stable function anchor is separate so its ownership can transfer without rebuilding other strings.
        std::uint64_t function_anchor_offset{};
        std::uint64_t function_anchor_size{};
        /// Byte ranges for optional serialized profiles in the shared pageable payload arena.
        std::uint64_t calling_convention_profile_offset{};
        std::uint64_t calling_convention_profile_size{};
        std::uint64_t machine_effect_profile_offset{};
        std::uint64_t machine_effect_profile_size{};
        /// Presence and interpretation flags for optional values.
        std::uint8_t flags{};
    };

    /// Range into the shared profile/text arena; a zero size represents an absent profile.
    struct ProfileRange final {
        std::uint64_t offset{};
        std::uint64_t size{};

        friend bool operator==(const ProfileRange&, const ProfileRange&) = default;
    };

    static constexpr std::uint8_t has_module_identity{1U << 0U};
    static constexpr std::uint8_t has_module_relative_entry{1U << 1U};
    static constexpr std::uint8_t has_source_body_content_id{1U << 2U};
    static constexpr std::uint8_t source_body_bytes_complete{1U << 3U};
    static constexpr std::uint8_t has_memory_byte_order{1U << 4U};
    static constexpr std::uint8_t memory_is_big_endian{1U << 5U};

    static_assert(std::is_trivially_copyable_v<ManifestRow>);

public:
    /// Owning value returned by checked row reads and compatibility iteration.
    using value_type = SemanticFunctionManifest;
    /// Fixed row type exposed to the spill subsystem for typed page-backed views.
    using storage_row_type = ManifestRow;

    /// Iterator that materializes one owning manifest for each visited ordinal.
    class const_iterator final {
    public:
        /// Materialized manifest value type.
        using value_type = SemanticFunctionManifest;
        /// Signed ordinal difference type.
        using difference_type = std::ptrdiff_t;
        /// Reference remains valid until this iterator advances or changes position.
        using reference = const value_type&;
        /// Pointer associated with the current materialized value.
        using pointer = const value_type*;
        /// Reads each row independently and preserves single-pass iterator semantics.
        using iterator_concept = std::forward_iterator_tag;
        /// Legacy iterator category for multipass dense-row traversal.
        using iterator_category = std::forward_iterator_tag;

        /// Creates a singular iterator.
        const_iterator() = default;

        /// Creates an iterator for one dense function ordinal.
        const_iterator(const SemanticFunctionManifestTable* owner, std::size_t index) noexcept
            : owner_{owner}, index_{index} {}

        /// Materializes the current manifest and keeps it in iterator-owned storage.
        [[nodiscard]] reference operator*() const {
            if (!owner_ || index_ >= owner_->size())
                throw std::out_of_range{"Semantic function-manifest iterator is not dereferenceable"};
            if (!materialized_)
                materialized_ = owner_->get(index_);
            return *materialized_;
        }

        /// Returns the iterator-owned materialized manifest.
        [[nodiscard]] pointer operator->() const { return std::addressof(operator*()); }

        /// Advances and discards the prior manifest materialization.
        const_iterator& operator++() noexcept {
            ++index_;
            materialized_.reset();
            return *this;
        }

        /// Advances while retaining the old position value in the returned iterator copy.
        const_iterator operator++(int) {
            auto previous = *this;
            ++*this;
            return previous;
        }

        /// Compares dense ordinal and owner identity.
        friend bool operator==(const const_iterator& left, const const_iterator& right) noexcept {
            return left.owner_ == right.owner_ && left.index_ == right.index_;
        }

        /// Computes ordinal distance for legacy call sites that index parallel fact tables.
        friend difference_type operator-(const const_iterator& left, const const_iterator& right) {
            if (left.owner_ != right.owner_)
                throw std::invalid_argument{"Semantic function-manifest iterators have different owners"};
            if (left.index_ >= right.index_)
                return static_cast<difference_type>(left.index_ - right.index_);
            return -static_cast<difference_type>(right.index_ - left.index_);
        }

    private:
        /// Table whose immutable dense rows are being traversed.
        const SemanticFunctionManifestTable* owner_{};
        /// Current dense manifest ordinal.
        std::size_t index_{};
        /// Iterator-owned copy; it never refers to an evictable page frame.
        mutable std::optional<value_type> materialized_;
    };

    /// Returns the dense function count.
    [[nodiscard]] std::size_t size() const noexcept { return rows_.size(); }

    /// Reports the number of unique ABI profile payloads interned into the pageable arena.
    [[nodiscard]] std::size_t calling_convention_profile_count() const noexcept {
        return calling_convention_profile_count_;
    }

    /// Reports the number of unique machine-effect profile payloads interned into the pageable arena.
    [[nodiscard]] std::size_t machine_effect_profile_count() const noexcept {
        return machine_effect_profile_count_;
    }

    /// Estimates transient content-hash indexes used only while interning profile payloads.
    [[nodiscard]] std::uint64_t profile_interning_index_bytes() const noexcept {
        return saturated_add(profile_index_storage_bytes(calling_convention_profile_ids_),
                             profile_index_storage_bytes(machine_effect_profile_ids_));
    }

    /// Reports whether no function rows are present.
    [[nodiscard]] bool empty() const noexcept { return rows_.empty(); }

    /// Reports whether fixed rows and their nonempty text arena use immutable backing.
    [[nodiscard]] bool is_backed() const noexcept {
        return (rows_.empty() || rows_.is_backed()) && (text_bytes_.empty() || text_bytes_.is_backed());
    }

    /// Reports whether both fixed rows and text bytes use bounded page storage when present.
    [[nodiscard]] bool is_paged_backed() const noexcept {
        return (rows_.empty() || rows_.is_paged_backed()) &&
               (text_bytes_.empty() || text_bytes_.is_paged_backed()) && is_backed();
    }

    /// Returns one owning manifest by dense ordinal.
    /// @param index Zero-based function ordinal.
    /// @return Independent manifest value with its strings and shared profile payloads materialized.
    /// @errors Throws std::out_of_range for a missing ordinal, std::logic_error for malformed rows, and
    /// std::runtime_error when a page-backed segment cannot be read.
    [[nodiscard]] SemanticFunctionManifest get(std::size_t index) const {
        auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A semantic function-manifest row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        validate_row(row);
        const auto anchor_result = text_bytes_.read_range(static_cast<std::size_t>(row.function_anchor_offset),
                                                          static_cast<std::size_t>(row.function_anchor_size));
        if (!anchor_result)
            throw std::runtime_error{"A semantic function-manifest anchor could not be read: " +
                                     anchor_result.error().message};
        const auto text_result = text_bytes_.read_range(static_cast<std::size_t>(row.text_offset),
                                                        static_cast<std::size_t>(row.text_size));
        if (!text_result)
            throw std::runtime_error{"A semantic function-manifest text bundle could not be read: " +
                                     text_result.error().message};
        const std::span<const char> text{*text_result};
        std::size_t cursor{};
        auto entity = read_string(text, cursor);
        auto address_space = read_string(text, cursor);
        SemanticFunctionManifest manifest;
        manifest.function = recode::core::FunctionKey{
            recode::core::EntityId{std::move(entity)},
            recode::core::Address{recode::core::AddressSpaceId{std::move(address_space)}, row.entry_offset}};
        manifest.function_anchor.assign(anchor_result->begin(), anchor_result->end());
        manifest.function_anchor_material = read_string(text, cursor);
        manifest.function_content_id = read_string(text, cursor);
        auto module_identity = read_string(text, cursor);
        manifest.source_body_manifest_id = read_string(text, cursor);
        auto source_body_content_id = read_string(text, cursor);
        if (cursor != text.size())
            throw std::logic_error{"Semantic function-manifest text bundle has trailing bytes"};

        if ((row.flags & has_module_identity) != 0U)
            manifest.module_identity = std::move(module_identity);
        if ((row.flags & has_module_relative_entry) != 0U)
            manifest.module_relative_entry = row.module_relative_entry;
        if ((row.flags & has_source_body_content_id) != 0U)
            manifest.source_body_content_id = std::move(source_body_content_id);
        manifest.source_instruction_count = row.source_instruction_count;
        manifest.source_exact_instruction_count = row.source_exact_instruction_count;
        manifest.source_observed_byte_count = row.source_observed_byte_count;
        manifest.source_body_bytes_complete = (row.flags & source_body_bytes_complete) != 0U;
        manifest.operation_count = row.operation_count;
        manifest.value_count = row.value_count;
        if (row.calling_convention_profile_size != 0U) {
            auto profile = read_profile_range(row.calling_convention_profile_offset,
                                              row.calling_convention_profile_size);
            manifest.calling_convention_profile = std::make_shared<recode::core::AbiCallingConventionProfile>(
                decode_abi_profile(profile));
        }
        if (row.machine_effect_profile_size != 0U) {
            auto profile = read_profile_range(row.machine_effect_profile_offset,
                                              row.machine_effect_profile_size);
            manifest.machine_effect_profile = std::make_shared<GlobalDfgMachineEffectProfile>(
                decode_machine_effect_profile(profile));
        }
        if ((row.flags & has_memory_byte_order) != 0U)
            manifest.memory_big_endian = (row.flags & memory_is_big_endian) != 0U;
        return manifest;
    }

    /// Provides the compatibility single-pass range interface.
    [[nodiscard]] const_iterator begin() const noexcept { return {this, 0U}; }
    /// Provides the one-past-end iterator for range algorithms.
    [[nodiscard]] const_iterator end() const noexcept { return {this, size()}; }
    /// Provides the compatibility non-const begin iterator; dereference stays immutable.
    [[nodiscard]] const_iterator begin() noexcept { return {this, 0U}; }
    /// Provides the compatibility non-const end iterator; dereference stays immutable.
    [[nodiscard]] const_iterator end() noexcept { return {this, size()}; }

    /// Returns an owning manifest value at a checked dense ordinal.
    [[nodiscard]] SemanticFunctionManifest operator[](std::size_t index) const { return get(index); }

    /// Returns an owning copy of the first manifest for vector-like read compatibility.
    [[nodiscard]] SemanticFunctionManifest front() const {
        if (empty())
            throw std::out_of_range{"Semantic function-manifest table is empty"};
        return get(0U);
    }

    /// Returns an owning copy of the last manifest for vector-like read compatibility.
    [[nodiscard]] SemanticFunctionManifest back() const {
        if (empty())
            throw std::out_of_range{"Semantic function-manifest table is empty"};
        return get(size() - 1U);
    }

    /// Returns only the stable anchor string without materializing the rest of the manifest.
    [[nodiscard]] std::string function_anchor(std::size_t index) const {
        auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A semantic function-manifest row could not be read: " +
                                     row_result.error().message};
        const auto& row = *row_result;
        validate_row(row);
        auto anchor_result = text_bytes_.read_range(static_cast<std::size_t>(row.function_anchor_offset),
                                                    static_cast<std::size_t>(row.function_anchor_size));
        if (!anchor_result)
            throw std::runtime_error{"A semantic function-manifest anchor could not be read: " +
                                     anchor_result.error().message};
        return {anchor_result->begin(), anchor_result->end()};
    }

    /// Replaces only the stable anchor payload while keeping the dense function ordinal fixed.
    void replace_function_anchor(std::size_t index, std::string_view anchor) {
        auto row_result = rows_.read(index);
        if (!row_result)
            throw std::runtime_error{"A semantic function-manifest row could not be read: " +
                                     row_result.error().message};
        auto row = *row_result;
        validate_row(row);
        row.function_anchor_offset = text_bytes_.size();
        row.function_anchor_size = anchor.size();
        text_bytes_.append_range(anchor.begin(), anchor.end());
        rows_.replace_at(index, row);
    }

    /// Appends one manifest and returns its stable dense ordinal.
    std::size_t push_back(const SemanticFunctionManifest& manifest) { return append(manifest); }
    /// Appends one moved manifest and returns its stable dense ordinal.
    std::size_t push_back(SemanticFunctionManifest&& manifest) { return append(manifest); }

    /// Replaces one manifest while retaining its dense ordinal.
    void replace(std::size_t index, const SemanticFunctionManifest& manifest) {
        if (index >= size())
            throw std::out_of_range{"Semantic function-manifest replacement index is out of range"};
        const auto row = build_row(manifest);
        rows_.replace_at(index, row);
    }

    /// Applies a value update and replaces only the selected row while preserving its ordinal.
    template <typename Updater>
    void modify(std::size_t index, Updater&& updater) {
        auto manifest = get(index);
        std::invoke(std::forward<Updater>(updater), manifest);
        replace(index, manifest);
    }

    /// Rebuilds flat text and profile dictionaries, dropping unreachable payload left by replacements.
    void compact() {
        SemanticFunctionManifestTable compacted;
        compacted.reserve(size());
        for (std::size_t index = 0U; index < size(); ++index)
            compacted.push_back(get(index));
        *this = std::move(compacted);
    }

    /// Appends a decoded or staged table without changing source or destination ordinals.
    void append_from(const SemanticFunctionManifestTable& source) {
        if (source.size() > std::numeric_limits<std::size_t>::max() - size())
            throw std::length_error{"Semantic function-manifest append count overflows host storage"};
        reserve(size() + source.size());
        for (std::size_t index = 0U; index < source.size(); ++index)
            push_back(source.get(index));
    }

    /// Reserves fixed-row capacity for a known function count.
    void reserve(std::size_t count) { rows_.reserve(count); }

    /// Reports bytes in used fixed rows and the combined text/profile payload arena.
    [[nodiscard]] std::uint64_t payload_bytes() const noexcept {
        return saturated_add(row_payload_bytes(rows_.size()), text_bytes_.size());
    }

    /// Reports bytes currently supplied by immutable row and text backing.
    [[nodiscard]] std::uint64_t backed_bytes() const noexcept {
        return saturated_add(rows_.backed_bytes(), text_bytes_.backed_bytes());
    }

    /// Estimates resident row/text capacity and the transient profile-content indexes.
    [[nodiscard]] std::uint64_t resident_capacity_bytes() const noexcept {
        const auto rows = row_payload_bytes(rows_.capacity());
        return saturated_add(saturated_add(rows, text_bytes_.capacity()), profile_interning_index_bytes());
    }

    /// Reports profile-index bytes outside the pageable row and text/profile segments.
    [[nodiscard]] std::uint64_t profile_resident_bytes() const noexcept {
        return profile_interning_index_bytes();
    }

    /// Reports fixed-row count capacity for vector-like diagnostics.
    [[nodiscard]] std::size_t capacity() const noexcept { return rows_.capacity(); }

    /// Releases every manifest and profile payload.
    void clear() noexcept {
        rows_.clear();
        text_bytes_.clear();
        decltype(calling_convention_profile_ids_){}.swap(calling_convention_profile_ids_);
        decltype(machine_effect_profile_ids_){}.swap(machine_effect_profile_ids_);
        calling_convention_profile_count_ = 0U;
        machine_effect_profile_count_ = 0U;
        profile_interning_indexes_released_ = false;
    }

    /// Releases builder-only content indexes while preserving profile bytes in the pageable text arena.
    /// Later construction starts a fresh deduplication batch without scanning the finalized rows.
    void release_profile_interning_indexes() noexcept {
        decltype(calling_convention_profile_ids_){}.swap(calling_convention_profile_ids_);
        decltype(machine_effect_profile_ids_){}.swap(machine_effect_profile_ids_);
        profile_interning_indexes_released_ = true;
    }

    /// Releases row/text capacity for empty segments.
    void release_empty_resident_capacity() noexcept {
        rows_.release_empty_resident_capacity();
        text_bytes_.release_empty_resident_capacity();
    }

    /// Exposes the fixed-row builder segment for the bounded spill transaction.
    [[nodiscard]] SemanticRowTable<ManifestRow>& row_segment() noexcept { return rows_; }
    /// Exposes flat identity strings and profile bytes for the bounded spill transaction.
    [[nodiscard]] SemanticRowTable<char>& text_segment() noexcept { return text_bytes_; }

    /// Binds fixed rows and combined text/profile bytes to immutable page-backed segments after a spill transaction.
    void attach_paged_backing(SemanticPagedRowView<ManifestRow> rows,
                              SemanticPagedRowView<char> text) {
        rows_.attach_paged_backing(std::move(rows));
        text_bytes_.attach_paged_backing(std::move(text));
    }

    /// Compares all owning function-manifest values in ordinal order.
    friend bool operator==(const SemanticFunctionManifestTable& left,
                           const SemanticFunctionManifestTable& right) {
        if (left.size() != right.size())
            return false;
        for (std::size_t index = 0U; index < left.size(); ++index)
            if (!(left.get(index) == right.get(index)))
                return false;
        return true;
    }

private:
    /// Appends one manifest after building all referenced flat payloads.
    std::size_t append(const SemanticFunctionManifest& manifest) {
        const auto row = build_row(manifest);
        rows_.push_back(row);
        return rows_.size() - 1U;
    }

    /// Encodes a fixed row and appends its single flat text record.
    ManifestRow build_row(const SemanticFunctionManifest& manifest) {
        ensure_profile_interning_indexes();
        ManifestRow row;
        row.entry_offset = manifest.function.entry.offset;
        row.source_instruction_count = manifest.source_instruction_count;
        row.source_exact_instruction_count = manifest.source_exact_instruction_count;
        row.source_observed_byte_count = manifest.source_observed_byte_count;
        row.operation_count = manifest.operation_count;
        row.value_count = manifest.value_count;
        row.function_anchor_offset = text_bytes_.size();
        row.function_anchor_size = manifest.function_anchor.size();
        text_bytes_.append_range(manifest.function_anchor.begin(), manifest.function_anchor.end());
        if (manifest.module_identity)
            row.flags |= has_module_identity;
        if (manifest.module_relative_entry) {
            row.flags |= has_module_relative_entry;
            row.module_relative_entry = *manifest.module_relative_entry;
        }
        if (manifest.source_body_content_id)
            row.flags |= has_source_body_content_id;
        if (manifest.source_body_bytes_complete)
            row.flags |= source_body_bytes_complete;
        if (manifest.memory_big_endian) {
            row.flags |= has_memory_byte_order;
            if (*manifest.memory_big_endian)
                row.flags |= memory_is_big_endian;
        }
        const auto abi_profile = intern_profile(manifest.calling_convention_profile,
                                                calling_convention_profile_ids_, encode_abi_profile);
        row.calling_convention_profile_offset = abi_profile.offset;
        row.calling_convention_profile_size = abi_profile.size;
        const auto machine_profile = intern_profile(manifest.machine_effect_profile,
                                                    machine_effect_profile_ids_, encode_machine_effect_profile);
        row.machine_effect_profile_offset = machine_profile.offset;
        row.machine_effect_profile_size = machine_profile.size;

        std::vector<char> text;
        const auto reserve_text = checked_text_reserve(manifest);
        text.reserve(reserve_text);
        append_string(text, manifest.function.entity.value());
        append_string(text, manifest.function.entry.space.name());
        append_string(text, manifest.function_anchor_material);
        append_string(text, manifest.function_content_id);
        append_string(text, manifest.module_identity.value_or(std::string{}));
        append_string(text, manifest.source_body_manifest_id);
        append_string(text, manifest.source_body_content_id.value_or(std::string{}));
        row.text_offset = text_bytes_.size();
        row.text_size = text.size();
        text_bytes_.append_range(text.begin(), text.end());
        return row;
    }

    /// Starts a fresh incremental profile-content index after a finalized table is mutated again.
    void ensure_profile_interning_indexes() {
        if (!profile_interning_indexes_released_)
            return;
        calling_convention_profile_ids_.clear();
        machine_effect_profile_ids_.clear();
        profile_interning_indexes_released_ = false;
    }

    /// Serializes a profile once and shares its byte range among equal profiles.
    template <typename Profile, typename Encoder>
    [[nodiscard]] ProfileRange intern_profile(
        const SemanticSharedProfile<Profile>& profile,
        std::unordered_map<std::uint64_t, std::vector<ProfileRange>>& profile_ids,
        Encoder&& encoder) {
        if (!profile)
            return {};
        const auto shared = profile.shared_value();
        if (!shared)
            throw std::logic_error{"A present semantic function profile has no shared payload"};
        auto encoded = std::invoke(std::forward<Encoder>(encoder), *shared);
        const auto hash = profile_payload_hash(encoded);
        if (const auto existing = profile_ids.find(hash); existing != profile_ids.end()) {
            for (const auto range : existing->second) {
                if (profile_range_equals(range, encoded))
                    return range;
            }
        }
        const ProfileRange range{static_cast<std::uint64_t>(text_bytes_.size()),
                                 static_cast<std::uint64_t>(encoded.size())};
        text_bytes_.append_range(encoded.begin(), encoded.end());
        profile_ids[hash].push_back(range);
        if constexpr (std::is_same_v<Profile, recode::core::AbiCallingConventionProfile>)
            ++calling_convention_profile_count_;
        else
            ++machine_effect_profile_count_;
        return range;
    }

    /// Appends a length-prefixed string to a function's flat binary text bundle.
    static void append_string(std::vector<char>& destination, std::string_view value) {
        const auto length = static_cast<std::uint64_t>(value.size());
        for (unsigned shift = 0U; shift < 64U; shift += 8U)
            destination.push_back(static_cast<char>((length >> shift) & 0xffU));
        destination.insert(destination.end(), value.begin(), value.end());
    }

    /// Reads one length-prefixed string and rejects malformed bundle boundaries.
    [[nodiscard]] static std::string read_string(std::span<const char> source, std::size_t& cursor) {
        if (cursor > source.size() || source.size() - cursor < sizeof(std::uint64_t))
            throw std::logic_error{"Semantic function-manifest text bundle has a truncated string length"};
        std::uint64_t length{};
        for (unsigned shift = 0U; shift < 64U; shift += 8U)
            length |= static_cast<std::uint64_t>(static_cast<unsigned char>(source[cursor++])) << shift;
        if (length > source.size() - cursor)
            throw std::logic_error{"Semantic function-manifest text bundle has an escaping string range"};
        const auto count = static_cast<std::size_t>(length);
        std::string result{source.data() + cursor, count};
        cursor += count;
        return result;
    }

    /// Appends an unsigned scalar in canonical little-endian order for the private profile arena format.
    template <std::unsigned_integral Integer>
    static void append_unsigned(std::vector<char>& destination, Integer value) {
        for (std::size_t byte = 0U; byte < sizeof(Integer); ++byte)
            destination.push_back(static_cast<char>((value >> (byte * 8U)) & static_cast<Integer>(0xffU)));
    }

    /// Reads an unsigned scalar from the private profile arena format with strict bounds checks.
    template <std::unsigned_integral Integer>
    [[nodiscard]] static Integer read_unsigned(std::span<const char> source, std::size_t& cursor) {
        if (cursor > source.size() || source.size() - cursor < sizeof(Integer))
            throw std::logic_error{"A serialized function profile has a truncated scalar"};
        Integer result{};
        for (std::size_t byte = 0U; byte < sizeof(Integer); ++byte)
            result |= static_cast<Integer>(static_cast<unsigned char>(source[cursor++])) << (byte * 8U);
        return result;
    }

    /// Appends one exact storage location using its stable address-space name and byte range.
    static void append_storage(std::vector<char>& destination, const recode::core::StorageLocation& storage) {
        append_string(destination, storage.space.name());
        append_unsigned(destination, storage.offset);
        append_unsigned(destination, storage.size);
    }

    /// Reads one storage location and rejects an empty address-space identity.
    [[nodiscard]] static recode::core::StorageLocation read_storage(std::span<const char> source,
                                                                    std::size_t& cursor) {
        auto space = read_string(source, cursor);
        if (space.empty())
            throw std::logic_error{"A serialized function profile contains an empty storage address space"};
        const auto offset = read_unsigned<std::uint64_t>(source, cursor);
        const auto size = read_unsigned<std::uint32_t>(source, cursor);
        return {std::move(space), offset, size};
    }

    /// Appends a bounded vector count and returns the width-checked count.
    [[nodiscard]] static std::uint32_t checked_profile_count(std::size_t count) {
        if (count > std::numeric_limits<std::uint32_t>::max())
            throw std::length_error{"A function profile vector exceeds its portable 32-bit count"};
        return static_cast<std::uint32_t>(count);
    }

    /// Reads a collection count that cannot exceed the number of remaining input bytes.
    [[nodiscard]] static std::uint32_t read_profile_count(std::span<const char> source, std::size_t& cursor) {
        const auto count = read_unsigned<std::uint32_t>(source, cursor);
        if (count > source.size() - cursor)
            throw std::logic_error{"A serialized function profile collection count exceeds its payload"};
        return count;
    }

    /// Serializes an ABI profile into the stable private payload format stored in the pageable byte arena.
    [[nodiscard]] static std::vector<char> encode_abi_profile(
        const recode::core::AbiCallingConventionProfile& profile) {
        std::vector<char> encoded;
        append_unsigned(encoded, std::uint8_t{1U});
        append_string(encoded, profile.id);
        append_string(encoded, profile.compiler_spec_id);
        append_unsigned(encoded, checked_profile_count(profile.argument_register_slots.size()));
        const auto append_slot = [&](const recode::core::AbiRegisterSlot& slot) {
            append_unsigned(encoded, slot.ordinal);
            append_unsigned(encoded, static_cast<std::uint8_t>(slot.value_class));
            append_storage(encoded, slot.storage);
        };
        for (const auto& slot : profile.argument_register_slots)
            append_slot(slot);
        append_unsigned(encoded, checked_profile_count(profile.return_register_slots.size()));
        for (const auto& slot : profile.return_register_slots)
            append_slot(slot);
        append_unsigned(encoded, checked_profile_count(profile.callee_preserved_registers.size()));
        for (const auto& storage : profile.callee_preserved_registers)
            append_storage(encoded, storage);
        append_unsigned(encoded, profile.shadow_space_bytes);
        append_unsigned(encoded, profile.first_stack_argument_offset_from_entry_sp);
        append_unsigned(encoded, profile.stack_argument_alignment);
        append_unsigned(encoded, static_cast<std::uint8_t>(profile.variadic_float_register_mirror));
        return encoded;
    }

    /// Decodes and validates the ABI profile arena format into an independent owning value.
    [[nodiscard]] static recode::core::AbiCallingConventionProfile decode_abi_profile(
        std::span<const char> encoded) {
        std::size_t cursor{};
        if (read_unsigned<std::uint8_t>(encoded, cursor) != 1U)
            throw std::logic_error{"A serialized ABI profile has an unsupported format version"};
        recode::core::AbiCallingConventionProfile profile;
        profile.id = read_string(encoded, cursor);
        profile.compiler_spec_id = read_string(encoded, cursor);
        const auto read_slots = [&](std::vector<recode::core::AbiRegisterSlot>& slots) {
            const auto count = read_profile_count(encoded, cursor);
            slots.reserve(count);
            for (std::uint32_t index = 0U; index < count; ++index) {
                recode::core::AbiRegisterSlot slot;
                slot.ordinal = read_unsigned<std::uint32_t>(encoded, cursor);
                const auto value_class = read_unsigned<std::uint8_t>(encoded, cursor);
                if (value_class > static_cast<std::uint8_t>(recode::core::AbiValueClass::vector))
                    throw std::logic_error{"A serialized ABI profile contains an unknown value class"};
                slot.value_class = static_cast<recode::core::AbiValueClass>(value_class);
                slot.storage = read_storage(encoded, cursor);
                slots.push_back(std::move(slot));
            }
        };
        read_slots(profile.argument_register_slots);
        read_slots(profile.return_register_slots);
        const auto preserved_count = read_profile_count(encoded, cursor);
        profile.callee_preserved_registers.reserve(preserved_count);
        for (std::uint32_t index = 0U; index < preserved_count; ++index)
            profile.callee_preserved_registers.push_back(read_storage(encoded, cursor));
        profile.shadow_space_bytes = read_unsigned<std::uint32_t>(encoded, cursor);
        profile.first_stack_argument_offset_from_entry_sp = read_unsigned<std::uint32_t>(encoded, cursor);
        profile.stack_argument_alignment = read_unsigned<std::uint32_t>(encoded, cursor);
        const auto variadic_mirror = read_unsigned<std::uint8_t>(encoded, cursor);
        if (variadic_mirror > 1U || cursor != encoded.size())
            throw std::logic_error{"A serialized ABI profile has invalid flags or trailing bytes"};
        profile.variadic_float_register_mirror = variadic_mirror != 0U;
        return profile;
    }

    /// Serializes a machine-effect profile, including optional stack facts and register-write rules.
    [[nodiscard]] static std::vector<char> encode_machine_effect_profile(
        const GlobalDfgMachineEffectProfile& profile) {
        std::vector<char> encoded;
        append_unsigned(encoded, std::uint8_t{1U});
        append_string(encoded, profile.id);
        append_unsigned(encoded, static_cast<std::uint8_t>(profile.return_address_size.has_value()));
        if (profile.return_address_size)
            append_unsigned(encoded, *profile.return_address_size);
        append_unsigned(encoded, static_cast<std::uint8_t>(profile.stack_pointer.has_value()));
        if (profile.stack_pointer)
            append_storage(encoded, *profile.stack_pointer);
        const auto append_storage_vector = [&](const std::vector<recode::core::StorageLocation>& values) {
            append_unsigned(encoded, checked_profile_count(values.size()));
            for (const auto& storage : values)
                append_storage(encoded, storage);
        };
        append_storage_vector(profile.preserved_storage);
        append_storage_vector(profile.volatile_storage);
        append_unsigned(encoded, checked_profile_count(profile.register_write_rules.size()));
        for (const auto& rule : profile.register_write_rules) {
            append_storage(encoded, rule.written_storage);
            append_storage(encoded, rule.full_storage);
            append_unsigned(encoded, static_cast<std::uint8_t>(rule.mode));
        }
        append_unsigned(encoded, static_cast<std::uint8_t>(profile.convention_is_established));
        return encoded;
    }

    /// Decodes one machine-effect profile and rejects unknown option tags, rules, or trailing bytes.
    [[nodiscard]] static GlobalDfgMachineEffectProfile decode_machine_effect_profile(
        std::span<const char> encoded) {
        std::size_t cursor{};
        if (read_unsigned<std::uint8_t>(encoded, cursor) != 1U)
            throw std::logic_error{"A serialized machine-effect profile has an unsupported format version"};
        GlobalDfgMachineEffectProfile profile;
        profile.id = read_string(encoded, cursor);
        const auto has_return_address_size = read_unsigned<std::uint8_t>(encoded, cursor);
        if (has_return_address_size > 1U)
            throw std::logic_error{"A serialized machine-effect profile has an invalid return-size flag"};
        if (has_return_address_size != 0U)
            profile.return_address_size = read_unsigned<std::uint32_t>(encoded, cursor);
        const auto has_stack_pointer = read_unsigned<std::uint8_t>(encoded, cursor);
        if (has_stack_pointer > 1U)
            throw std::logic_error{"A serialized machine-effect profile has an invalid stack-pointer flag"};
        if (has_stack_pointer != 0U)
            profile.stack_pointer = read_storage(encoded, cursor);
        const auto read_storage_vector = [&](std::vector<recode::core::StorageLocation>& values) {
            const auto count = read_profile_count(encoded, cursor);
            values.reserve(count);
            for (std::uint32_t index = 0U; index < count; ++index)
                values.push_back(read_storage(encoded, cursor));
        };
        read_storage_vector(profile.preserved_storage);
        read_storage_vector(profile.volatile_storage);
        const auto rule_count = read_profile_count(encoded, cursor);
        profile.register_write_rules.reserve(rule_count);
        for (std::uint32_t index = 0U; index < rule_count; ++index) {
            GlobalDfgRegisterWriteRule rule;
            rule.written_storage = read_storage(encoded, cursor);
            rule.full_storage = read_storage(encoded, cursor);
            const auto mode = read_unsigned<std::uint8_t>(encoded, cursor);
            if (mode > static_cast<std::uint8_t>(GlobalDfgRegisterWriteMode::zero_extend_high_bits))
                throw std::logic_error{"A serialized machine-effect profile contains an unknown write mode"};
            rule.mode = static_cast<GlobalDfgRegisterWriteMode>(mode);
            profile.register_write_rules.push_back(std::move(rule));
        }
        const auto convention_is_established = read_unsigned<std::uint8_t>(encoded, cursor);
        if (convention_is_established > 1U || cursor != encoded.size())
            throw std::logic_error{"A serialized machine-effect profile has invalid flags or trailing bytes"};
        profile.convention_is_established = convention_is_established != 0U;
        return profile;
    }

    /// Hashes bytes only to select candidate ranges; equality is always confirmed byte-for-byte.
    [[nodiscard]] static std::uint64_t profile_payload_hash(std::span<const char> payload) noexcept {
        std::uint64_t hash{14695981039346656037ULL};
        for (const auto byte : payload) {
            hash ^= static_cast<unsigned char>(byte);
            hash *= 1099511628211ULL;
        }
        return hash;
    }

    /// Reads one profile payload from the shared arena and reports bounded-page read failures clearly.
    [[nodiscard]] std::vector<char> read_profile_range(std::uint64_t offset, std::uint64_t size) const {
        if (offset > std::numeric_limits<std::size_t>::max() || size > std::numeric_limits<std::size_t>::max())
            throw std::logic_error{"A semantic function profile range exceeds host addressable storage"};
        auto result = text_bytes_.read_range(static_cast<std::size_t>(offset), static_cast<std::size_t>(size));
        if (!result)
            throw std::runtime_error{"A semantic function profile could not be read: " + result.error().message};
        return std::move(*result);
    }

    /// Compares one candidate range to a serialized profile without retaining a second payload copy.
    [[nodiscard]] bool profile_range_equals(ProfileRange range, std::span<const char> payload) const {
        if (range.size != payload.size())
            return false;
        const auto existing = read_profile_range(range.offset, range.size);
        return std::ranges::equal(existing, payload);
    }

    /// Computes a checked reserve estimate for all manifest strings and eight length headers.
    [[nodiscard]] static std::size_t checked_text_reserve(const SemanticFunctionManifest& manifest) {
        constexpr std::size_t header_bytes{7U * sizeof(std::uint64_t)};
        std::size_t total{header_bytes};
        const std::array<std::size_t, 7U> lengths{
            manifest.function.entity.value().size(), manifest.function.entry.space.name().size(),
            manifest.function_anchor_material.size(),
            manifest.function_content_id.size(), manifest.module_identity ? manifest.module_identity->size() : 0U,
            manifest.source_body_manifest_id.size(),
            manifest.source_body_content_id ? manifest.source_body_content_id->size() : 0U};
        for (const auto length : lengths) {
            if (length > std::numeric_limits<std::size_t>::max() - total)
                throw std::length_error{"Semantic function-manifest text bundle exceeds host storage"};
            total += length;
        }
        return total;
    }

    /// Rejects impossible flags and invalid row, string, or profile byte ranges.
    void validate_row(const ManifestRow& row) const {
        constexpr std::uint8_t allowed_flags = has_module_identity | has_module_relative_entry |
            has_source_body_content_id | source_body_bytes_complete | has_memory_byte_order | memory_is_big_endian;
        if ((row.flags & static_cast<std::uint8_t>(~allowed_flags)) != 0U ||
            ((row.flags & memory_is_big_endian) != 0U && (row.flags & has_memory_byte_order) == 0U) ||
            row.text_offset > text_bytes_.size() || row.text_size > text_bytes_.size() - row.text_offset ||
            row.function_anchor_offset > text_bytes_.size() ||
            row.function_anchor_size > text_bytes_.size() - row.function_anchor_offset ||
            row.text_offset > std::numeric_limits<std::size_t>::max() ||
            row.text_size > std::numeric_limits<std::size_t>::max() ||
            row.function_anchor_offset > std::numeric_limits<std::size_t>::max() ||
            row.function_anchor_size > std::numeric_limits<std::size_t>::max() ||
            !valid_profile_range(row.calling_convention_profile_offset,
                                 row.calling_convention_profile_size) ||
            !valid_profile_range(row.machine_effect_profile_offset,
                                 row.machine_effect_profile_size))
            throw std::logic_error{"Semantic function-manifest row flags or text range are invalid"};
    }

    /// Validates an optional profile byte range against the shared arena and host addressable size.
    [[nodiscard]] bool valid_profile_range(std::uint64_t offset, std::uint64_t size) const noexcept {
        if (size == 0U)
            return offset == 0U;
        return offset <= text_bytes_.size() && size <= text_bytes_.size() - offset &&
               offset <= std::numeric_limits<std::size_t>::max() &&
               size <= std::numeric_limits<std::size_t>::max();
    }

    /// Returns a saturated row byte count for a host-sized count.
    [[nodiscard]] static std::uint64_t row_payload_bytes(std::size_t count) noexcept {
        if (count > std::numeric_limits<std::uint64_t>::max() / sizeof(ManifestRow))
            return std::numeric_limits<std::uint64_t>::max();
        return static_cast<std::uint64_t>(count) * sizeof(ManifestRow);
    }

    /// Returns a saturated byte count for an allocation count and element width.
    [[nodiscard]] static std::uint64_t vector_capacity_bytes(std::size_t count, std::size_t width) noexcept {
        if (count > std::numeric_limits<std::uint64_t>::max() / width)
            return std::numeric_limits<std::uint64_t>::max();
        return static_cast<std::uint64_t>(count) * width;
    }

    /// Estimates profile-index bucket and entry storage while excluding implementation-specific node overhead.
    template <typename Map>
    [[nodiscard]] static std::uint64_t unordered_map_storage_bytes(const Map& map) noexcept {
        if (map.empty())
            return 0U;
        return saturated_add(vector_capacity_bytes(map.bucket_count(), sizeof(void*)),
                             vector_capacity_bytes(map.size(), sizeof(typename Map::value_type)));
    }

    /// Includes candidate-range vector capacity in profile-index residency telemetry.
    template <typename Map>
    [[nodiscard]] static std::uint64_t profile_index_storage_bytes(const Map& map) noexcept {
        auto total = unordered_map_storage_bytes(map);
        for (const auto& [hash, ranges] : map) {
            static_cast<void>(hash);
            total = saturated_add(total, vector_capacity_bytes(ranges.capacity(), sizeof(ProfileRange)));
        }
        return total;
    }

    /// Adds byte counts without wrapping telemetry values.
    [[nodiscard]] static std::uint64_t saturated_add(std::uint64_t left, std::uint64_t right) noexcept {
        return right > std::numeric_limits<std::uint64_t>::max() - left
            ? std::numeric_limits<std::uint64_t>::max() : left + right;
    }

    /// Fixed manifest row directory, pageable after the builder releases its mutable phase.
    SemanticRowTable<ManifestRow> rows_;
    /// Flat length-prefixed strings and deduplicated profile bytes in one pageable arena.
    SemanticRowTable<char> text_bytes_;
    /// Build-time ABI content hash index; exact byte comparison resolves collisions.
    std::unordered_map<std::uint64_t, std::vector<ProfileRange>> calling_convention_profile_ids_;
    /// Build-time machine-effect content hash index; exact byte comparison resolves collisions.
    std::unordered_map<std::uint64_t, std::vector<ProfileRange>> machine_effect_profile_ids_;
    /// Unique encoded payload counts used by diagnostics and scale validation.
    std::size_t calling_convention_profile_count_{};
    std::size_t machine_effect_profile_count_{};
    /// True when the build-only content indexes were released from the published immutable table.
    bool profile_interning_indexes_released_{};
};

} // namespace recode::core::contracts
