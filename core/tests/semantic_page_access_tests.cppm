module;
#include <gtest/gtest.h>

export module recode.core.tests.semantic_page_access;

import std;
import recode.core.abi_calling_convention;
import recode.core.address;
import recode.core.address_space;
import recode.core.contracts.global_dfg;
import recode.core.contracts.semantic_function_manifest;
import recode.core.contracts.semantic_function_manifest_table;
import recode.core.contracts.semantic_shared_profile;
import recode.core.contracts.semantic_row_page_store;
import recode.core.contracts.semantic_paged_row_view;
import recode.core.contracts.semantic_table;
import recode.core.diagnostics;
import recode.core.function;
import recode.core.identifiers;
import recode.core.storage_location;

namespace recode::core::tests {
namespace {

using recode::core::DiagnosticCode;
using recode::core::Result;
using recode::core::AbiCallingConventionProfile;
using recode::core::Address;
using recode::core::AddressSpaceId;
using recode::core::EntityId;
using recode::core::FunctionKey;
using recode::core::StorageLocation;
using recode::core::contracts::GlobalDfgMachineEffectProfile;
using recode::core::contracts::ISemanticRowPageStore;
using recode::core::contracts::SemanticFunctionManifest;
using recode::core::contracts::SemanticFunctionManifestTable;
using recode::core::contracts::SemanticSharedProfile;
using recode::core::contracts::SemanticPagedRowView;
using recode::core::contracts::SemanticRowPageStoreStatistics;

/// Provides a small deterministic LRU page store that rejects requests when every bounded frame is pinned.
class FakeBoundedSemanticPageStore final : public ISemanticRowPageStore {
public:
    /// Creates an immutable in-memory source behind a bounded cache of fixed-size page frames.
    /// @param source_bytes Complete immutable byte sequence used as the fake backing file.
    /// @param page_size_bytes Configured byte capacity of one cached frame.
    /// @param maximum_resident_pages Hard frame count used to exercise lease and eviction rules.
    FakeBoundedSemanticPageStore(std::vector<std::byte> source_bytes, std::size_t page_size_bytes,
                                 std::size_t maximum_resident_pages)
        : source_bytes_{std::move(source_bytes)}, page_size_bytes_{page_size_bytes},
          maximum_resident_pages_{maximum_resident_pages} {}

    /// Reports the exact length of the immutable fake backing source.
    /// @return Backing byte count.
    [[nodiscard]] std::size_t size_bytes() const noexcept override { return source_bytes_.size(); }

    /// Reports the configured payload capacity for each cached frame.
    /// @return Page size in bytes.
    [[nodiscard]] std::size_t page_size_bytes() const noexcept override { return page_size_bytes_; }

    /// Reports the hard frame count configured for this fake store.
    /// @return Maximum resident page count.
    [[nodiscard]] std::size_t maximum_resident_pages() const noexcept override {
        return maximum_resident_pages_;
    }

    /// Pins or loads one page while enforcing the configured frame limit.
    /// @param page_index Zero-based page ordinal requested by the caller.
    /// @return A lease for the requested page or a bounded diagnostic when no frame can be admitted.
    [[nodiscard]] Result<PageLease> pin_page(std::size_t page_index) const override {
        std::lock_guard lock{mutex_};
        if (page_size_bytes_ == 0U || maximum_resident_pages_ == 0U ||
            page_index >= (source_bytes_.size() + page_size_bytes_ - 1U) / page_size_bytes_)
            return std::unexpected(recode::core::Error::make(
                DiagnosticCode::invalid_argument, "Fake semantic page index is outside the source"));

        auto cached = frames_.find(page_index);
        if (cached == frames_.end()) {
            if (frames_.size() >= maximum_resident_pages_) {
                auto victim = frames_.end();
                for (auto candidate = frames_.begin(); candidate != frames_.end(); ++candidate) {
                    if (candidate->second.bytes.use_count() != 1L)
                        continue;
                    if (victim == frames_.end() || candidate->second.last_use < victim->second.last_use)
                        victim = candidate;
                }
                if (victim == frames_.end()) {
                    ++statistics_.rejected_pins;
                    return std::unexpected(recode::core::Error::make(
                        DiagnosticCode::resource_unavailable,
                        "Every fake semantic page frame is pinned by a live lease"));
                }
                frames_.erase(victim);
                ++statistics_.page_evictions;
            }

            const auto byte_offset = page_index * page_size_bytes_;
            const auto byte_count = std::min(page_size_bytes_, source_bytes_.size() - byte_offset);
            auto page = std::make_shared<std::vector<std::byte>>(
                source_bytes_.begin() + static_cast<std::ptrdiff_t>(byte_offset),
                source_bytes_.begin() + static_cast<std::ptrdiff_t>(byte_offset + byte_count));
            cached = frames_.emplace(page_index, Frame{std::move(page), ++use_clock_}).first;
            ++statistics_.page_loads;
            statistics_.peak_resident_pages = std::max(statistics_.peak_resident_pages, frames_.size());
        } else {
            cached->second.last_use = ++use_clock_;
        }

        const auto owner = cached->second.bytes;
        return make_lease(page_index, owner, std::span<const std::byte>{owner->data(), owner->size()});
    }

    /// Returns a consistent snapshot of the fake bounded cache's counters.
    /// @return Current configured bounds and observed cache activity.
    [[nodiscard]] SemanticRowPageStoreStatistics statistics() const noexcept override {
        std::lock_guard lock{mutex_};
        auto current = statistics_;
        current.page_size_bytes = page_size_bytes_;
        current.maximum_resident_pages = maximum_resident_pages_;
        current.resident_pages = frames_.size();
        return current;
    }

private:
    /// Retains one cached page frame and its most recent access ordinal.
    struct Frame final {
        /// Shared byte buffer whose extra owners indicate an outstanding page lease.
        std::shared_ptr<std::vector<std::byte>> bytes;
        /// Monotonic access order used to choose the least recently used unpinned frame.
        std::uint64_t last_use{};
    };

    /// Immutable fake backing file used to populate evictable cache frames.
    std::vector<std::byte> source_bytes_;
    /// Payload capacity of each page frame.
    std::size_t page_size_bytes_{};
    /// Strict maximum number of frames that may exist in frames_.
    std::size_t maximum_resident_pages_{};
    /// Serializes cache membership and keeps the fake's metrics internally consistent.
    mutable std::mutex mutex_;
    /// LRU cache of currently resident frames, including frames pinned by leases.
    mutable std::map<std::size_t, Frame> frames_;
    /// Monotonic logical clock for deterministic eviction ordering.
    mutable std::uint64_t use_clock_{};
    /// Bounded cache counters retained for test assertions.
    mutable SemanticRowPageStoreStatistics statistics_;
};

/// Verifies that a lease pins its frame, a full pinned cache rejects admission, and released frames are evictable.
TEST(CoreSemanticPageAccessTest, PinnedFramesStayWithinConfiguredCapacityAndReleasedFramesCanBeEvicted) {
    auto source = std::make_shared<FakeBoundedSemanticPageStore>(
        std::vector<std::byte>(24U, std::byte{0x5a}), 8U, 2U);

    auto first_result = source->pin_page(0U);
    auto second_result = source->pin_page(1U);
    ASSERT_TRUE(first_result);
    ASSERT_TRUE(second_result);
    std::optional<ISemanticRowPageStore::PageLease> first{std::move(*first_result)};
    std::optional<ISemanticRowPageStore::PageLease> second{std::move(*second_result)};

    const auto rejected = source->pin_page(2U);
    ASSERT_FALSE(rejected);
    EXPECT_EQ(rejected.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_EQ(source->statistics().resident_pages, 2U);
    EXPECT_EQ(source->statistics().peak_resident_pages, 2U);
    EXPECT_EQ(source->statistics().rejected_pins, 1U);

    first.reset();
    const auto admitted = source->pin_page(2U);
    ASSERT_TRUE(admitted);
    EXPECT_EQ(admitted->page_index(), 2U);
    EXPECT_EQ(source->statistics().resident_pages, 2U);
    EXPECT_EQ(source->statistics().page_evictions, 1U);
    EXPECT_EQ(source->statistics().peak_resident_pages, 2U);
    EXPECT_EQ(second->page_index(), 1U);
}

/// Verifies that typed rows crossing page boundaries are reconstructed exactly under a two-frame cache limit.
TEST(CoreSemanticPageAccessTest, FixedRowsCanCrossPageBoundariesWithoutRetainingPageReferences) {
    struct PairRow final {
        /// First fixed-layout field stored in the row.
        std::uint32_t first{};
        /// Second fixed-layout field stored in the row.
        std::uint32_t second{};
    };
    static_assert(std::is_trivially_copyable_v<PairRow>);

    std::vector<std::byte> bytes(4U * sizeof(PairRow));
    const std::array<PairRow, 4U> expected{{{1U, 11U}, {2U, 22U}, {3U, 33U}, {4U, 44U}}};
    for (std::size_t index = 0U; index < expected.size(); ++index) {
        const auto row_bytes = std::bit_cast<std::array<std::byte, sizeof(PairRow)>>(expected[index]);
        std::copy(row_bytes.begin(), row_bytes.end(), bytes.begin() +
                  static_cast<std::ptrdiff_t>(index * sizeof(PairRow)));
    }

    auto source = std::make_shared<FakeBoundedSemanticPageStore>(std::move(bytes), 10U, 2U);
    auto view_result = SemanticPagedRowView<PairRow>::create(source, 0U, expected.size());
    ASSERT_TRUE(view_result);
    const auto& view = *view_result;
    ASSERT_EQ(view.size(), expected.size());

    for (std::size_t index = 0U; index < expected.size(); ++index) {
        const auto row = view.read(index);
        ASSERT_TRUE(row) << row.error().message;
        EXPECT_EQ(row->first, expected[index].first);
        EXPECT_EQ(row->second, expected[index].second);
    }

    const auto copied_range = view.read_range(1U, 2U);
    ASSERT_TRUE(copied_range) << copied_range.error().message;
    ASSERT_EQ(copied_range->size(), 2U);
    EXPECT_EQ((*copied_range)[0U].first, expected[1U].first);
    EXPECT_EQ((*copied_range)[0U].second, expected[1U].second);
    EXPECT_EQ((*copied_range)[1U].first, expected[2U].first);
    EXPECT_EQ((*copied_range)[1U].second, expected[2U].second);
    const auto escaping_range = view.read_range(3U, 2U);
    EXPECT_FALSE(escaping_range);
    EXPECT_EQ(escaping_range.error().code, DiagnosticCode::invalid_argument);

    const auto stats = source->statistics();
    EXPECT_EQ(stats.page_size_bytes, 10U);
    EXPECT_EQ(stats.maximum_resident_pages, 2U);
    EXPECT_LE(stats.resident_pages, stats.maximum_resident_pages);
    EXPECT_LE(stats.peak_resident_pages, stats.maximum_resident_pages);
    EXPECT_GT(stats.page_evictions, 0U);
}

/// Verifies that typed row views reject escaping extents and reads beyond their dense row count.
TEST(CoreSemanticPageAccessTest, TypedViewRejectsInvalidExtentAndRowOrdinal) {
    auto source = std::make_shared<FakeBoundedSemanticPageStore>(
        std::vector<std::byte>(32U, std::byte{0}), 8U, 1U);

    const auto invalid_extent = SemanticPagedRowView<std::uint64_t>::create(source, 24U, 2U);
    EXPECT_FALSE(invalid_extent);
    EXPECT_EQ(invalid_extent.error().code, DiagnosticCode::invalid_argument);

    auto valid_view = SemanticPagedRowView<std::uint64_t>::create(source, 0U, 4U);
    ASSERT_TRUE(valid_view);
    const auto invalid_row = valid_view->read(4U);
    EXPECT_FALSE(invalid_row);
    EXPECT_EQ(invalid_row.error().code, DiagnosticCode::invalid_argument);
}

/// Verifies that a row read cannot exceed the frame budget when a caller deliberately pins the first required page.
TEST(CoreSemanticPageAccessTest, RowReadReportsPinnedCacheExhaustionWithoutGrowingTheWorkingSet) {
    auto source = std::make_shared<FakeBoundedSemanticPageStore>(
        std::vector<std::byte>(16U, std::byte{0x7f}), 8U, 1U);
    auto pinned_result = source->pin_page(0U);
    ASSERT_TRUE(pinned_result);
    std::optional<ISemanticRowPageStore::PageLease> pinned{std::move(*pinned_result)};

    auto view_result = SemanticPagedRowView<std::uint64_t>::create(source, 4U, 1U);
    ASSERT_TRUE(view_result);
    const auto row = view_result->read(0U);
    ASSERT_FALSE(row);
    EXPECT_EQ(row.error().code, DiagnosticCode::resource_unavailable);
    EXPECT_EQ(source->statistics().resident_pages, 1U);
    EXPECT_EQ(source->statistics().maximum_resident_pages, 1U);
    EXPECT_EQ(source->statistics().rejected_pins, 1U);
}

/// Verifies that SemanticRowTable uses copy-out reads and detaches paged storage before copy-on-write mutation.
TEST(CoreSemanticPageAccessTest, SemanticRowTablePreservesDenseRowsAndCopyOnWriteForPagedBacking) {
    struct PairRow final {
        /// First fixed-layout field stored in the row.
        std::uint32_t first{};
        /// Second fixed-layout field stored in the row.
        std::uint32_t second{};
    };
    const std::array<PairRow, 2U> expected{{{7U, 70U}, {8U, 80U}}};
    std::vector<std::byte> bytes(sizeof(expected));
    for (std::size_t index = 0U; index < expected.size(); ++index) {
        const auto row_bytes = std::bit_cast<std::array<std::byte, sizeof(PairRow)>>(expected[index]);
        std::copy(row_bytes.begin(), row_bytes.end(),
                  bytes.begin() + static_cast<std::ptrdiff_t>(index * sizeof(PairRow)));
    }
    auto source = std::make_shared<FakeBoundedSemanticPageStore>(std::move(bytes), 10U, 2U);
    auto view = SemanticPagedRowView<PairRow>::create(source, 0U, expected.size());
    ASSERT_TRUE(view);

    SemanticRowTable<PairRow> rows;
    rows.attach_paged_backing(std::move(*view));
    ASSERT_EQ(rows.size(), expected.size());
    EXPECT_TRUE(rows.is_backed());
    EXPECT_TRUE(rows.is_paged_backed());
    EXPECT_EQ(rows.capacity(), 0U);
    EXPECT_EQ(rows.backed_bytes(), sizeof(expected));
    const auto second = rows.read(1U);
    ASSERT_TRUE(second);
    EXPECT_EQ(second->first, 8U);
    EXPECT_EQ(second->second, 80U);
    const auto copied_range = rows.read_range(0U, 2U);
    ASSERT_TRUE(copied_range) << copied_range.error().message;
    ASSERT_EQ(copied_range->size(), 2U);
    EXPECT_EQ((*copied_range)[0U].first, 7U);
    EXPECT_EQ((*copied_range)[1U].second, 80U);
    EXPECT_THROW(static_cast<void>(rows[0U]), std::logic_error);
    EXPECT_THROW(static_cast<void>(rows.data()), std::logic_error);
    static_assert(std::ranges::forward_range<SemanticRowTable<PairRow>>);
    std::vector<std::uint32_t> visited_values;
    for (const auto& row : rows)
        visited_values.push_back(row.first);
    EXPECT_EQ(visited_values, (std::vector<std::uint32_t>{7U, 8U}));
    const auto match = std::ranges::lower_bound(rows, std::uint32_t{8U}, {}, &PairRow::first);
    ASSERT_NE(match, rows.end());
    EXPECT_EQ(match->second, 80U);

    auto copied = rows;
    copied.push_back(PairRow{9U, 90U});
    EXPECT_TRUE(rows.is_paged_backed());
    EXPECT_EQ(rows.size(), 2U);
    EXPECT_FALSE(copied.is_backed());
    ASSERT_EQ(copied.size(), 3U);
    EXPECT_EQ(copied.back().first, 9U);
    const auto first_after_detach = copied.read(0U);
    ASSERT_TRUE(first_after_detach);
    EXPECT_EQ(first_after_detach->first, 7U);
}

/// Verifies that selected row ranges borrow contiguous rows but copy paged rows lazily across source-page eviction.
TEST(CoreSemanticPageAccessTest, SemanticRowRangeViewKeepsPageCopiesAliveWithoutPinningFrames) {
    struct PairRow final {
        /// Stable first value in the pair.
        std::uint32_t first{};
        /// Stable second value in the pair.
        std::uint32_t second{};
    };
    static_assert(std::is_trivially_copyable_v<PairRow>);
    const std::array<PairRow, 3U> expected{{{2U, 20U}, {3U, 30U}, {4U, 40U}}};
    std::vector<std::byte> bytes(sizeof(expected));
    for (std::size_t index = 0U; index < expected.size(); ++index) {
        const auto row_bytes = std::bit_cast<std::array<std::byte, sizeof(PairRow)>>(expected[index]);
        std::copy(row_bytes.begin(), row_bytes.end(),
                  bytes.begin() + static_cast<std::ptrdiff_t>(index * sizeof(PairRow)));
    }

    auto source = std::make_shared<FakeBoundedSemanticPageStore>(std::move(bytes), 7U, 1U);
    auto page_view = SemanticPagedRowView<PairRow>::create(source, 0U, expected.size());
    ASSERT_TRUE(page_view);
    static_assert(std::ranges::borrowed_range<SemanticRowRangeView<PairRow>>);
    const auto temporary_match = std::ranges::find(
        SemanticRowRangeView<PairRow>::paged(*page_view, 0U, expected.size()), std::uint32_t{3U},
        &PairRow::first);
    ASSERT_NE(temporary_match,
              SemanticRowRangeView<PairRow>::paged(*page_view, 0U, expected.size()).end());
    EXPECT_EQ(temporary_match->second, 30U)
        << "A returned iterator owns the paged source descriptor after its temporary range is destroyed.";
    SemanticRowTable<PairRow> paged_rows;
    paged_rows.attach_paged_backing(std::move(*page_view));
    auto selected = paged_rows.read_range_view(0U, 2U);
    ASSERT_EQ(selected.size(), 2U);
    EXPECT_EQ(selected.data(), nullptr)
        << "Paged ranges must not publish a pointer to an iterator cache or materialize their complete row span.";
    EXPECT_EQ(selected[0U].first, expected[0U].first);
    EXPECT_EQ(selected[1U].second, expected[1U].second);
    EXPECT_EQ(selected.front().second, expected[0U].second);
    EXPECT_EQ(selected.back().first, expected[1U].first);
    EXPECT_EQ(std::ranges::distance(selected), 2);
      const auto selected_suffix = selected.subrange(1U, 1U);
      ASSERT_EQ(selected_suffix.size(), 1U);
      EXPECT_EQ(selected_suffix.front().first, expected[1U].first);
      EXPECT_TRUE(selected.subrange(0U, 0U).empty());
      EXPECT_THROW((void)selected.subrange(2U, 1U), std::out_of_range);
    std::vector<PairRow> traversed_rows;
    for (const auto& row : selected)
        traversed_rows.push_back(row);
    EXPECT_TRUE(std::ranges::equal(traversed_rows, std::array{expected[0U], expected[1U]},
                                   [](const PairRow& left, const PairRow& right) {
                                       return left.first == right.first && left.second == right.second;
                                   }));
    EXPECT_LE(source->statistics().resident_pages, 1U)
        << "Copy-out ranges must not keep cache frames pinned after the range is returned.";

    const auto retained = selected;
    selected = {};
    const auto later_row = paged_rows.read(2U);
    ASSERT_TRUE(later_row);
    EXPECT_GT(source->statistics().page_evictions, 0U);
    traversed_rows.clear();
    for (const auto& row : retained)
        traversed_rows.push_back(row);
    EXPECT_TRUE(std::ranges::equal(traversed_rows, std::array{expected[0U], expected[1U]},
                                   [](const PairRow& left, const PairRow& right) {
                                       return left.first == right.first && left.second == right.second;
                                   }))
        << "A lazy range remains iterable after all of its source pages were evicted.";
    EXPECT_EQ(retained.front().first, expected[0U].first);
    EXPECT_EQ(retained.back().second, expected[1U].second);
      EXPECT_EQ(selected_suffix.front().second, expected[1U].second)
          << "A lazy subrange retains its own source descriptor after the parent view and page frame are gone.";

    SemanticRowTable<PairRow> contiguous_rows;
    contiguous_rows.push_back(expected[0U]);
    contiguous_rows.push_back(expected[1U]);
    auto borrowed = contiguous_rows.read_range_view(0U, 2U);
    EXPECT_EQ(borrowed.data(), contiguous_rows.data())
        << "Resident and contiguous-backed models should keep range reads zero-copy.";
      const auto borrowed_suffix = borrowed.subrange(1U, 1U);
      EXPECT_EQ(borrowed_suffix.data(), contiguous_rows.data() + 1U);
      EXPECT_EQ(borrowed_suffix.front().second, expected[1U].second);
}

[[nodiscard]] SemanticFunctionManifest make_function_manifest(std::uint64_t offset) {
    SemanticFunctionManifest manifest;
    manifest.function = FunctionKey{EntityId{"entity-manifest-test"},
                                    Address{AddressSpaceId{"ram"}, 0x1000U + offset}};
    manifest.function_anchor = "anchor-" + std::to_string(offset);
    manifest.function_anchor_material = "framed-anchor-material-" + std::to_string(offset);
    manifest.function_content_id = "content-" + std::to_string(offset);
    if ((offset % 2U) != 0U) {
        manifest.module_identity = "module-stable-id";
        manifest.module_relative_entry = offset * 0x10U;
    }
    manifest.source_body_manifest_id = "source-manifest-" + std::to_string(offset);
    if (offset != 0U)
        manifest.source_body_content_id = "source-content-" + std::to_string(offset);
    manifest.source_instruction_count = 10U + offset;
    manifest.source_exact_instruction_count = 8U + offset;
    manifest.source_observed_byte_count = 25U + offset;
    manifest.source_body_bytes_complete = (offset % 2U) == 0U;
    manifest.operation_count = 100U + offset;
    manifest.value_count = 200U + offset;
    if (offset == 0U)
        manifest.memory_big_endian = false;
    else if (offset == 1U)
        manifest.memory_big_endian = true;
    return manifest;
}

TEST(SemanticFunctionManifestTableTests, RoundTripsMetadataAndInternsSharedProfiles) {
    SemanticFunctionManifestTable manifests;
    manifests.reserve(3U);
    auto abi_profile = std::make_shared<AbiCallingConventionProfile>();
    abi_profile->id = "abi-test-profile";
    abi_profile->compiler_spec_id = "compiler-spec-test";
    abi_profile->argument_register_slots.push_back(
        {0U, recode::core::AbiValueClass::integer_or_pointer, StorageLocation{"register", 0x08U, 8U}});
    abi_profile->return_register_slots.push_back(
        {0U, recode::core::AbiValueClass::floating_point, StorageLocation{"register", 0x100U, 16U}});
    abi_profile->callee_preserved_registers.push_back(StorageLocation{"register", 0x40U, 8U});
    abi_profile->shadow_space_bytes = 32U;
    abi_profile->first_stack_argument_offset_from_entry_sp = 40U;
    abi_profile->stack_argument_alignment = 8U;
    abi_profile->variadic_float_register_mirror = true;
    auto effect_profile = std::make_shared<GlobalDfgMachineEffectProfile>();
    effect_profile->id = "effect-test-profile";
    effect_profile->return_address_size = 8U;
    effect_profile->stack_pointer = StorageLocation{"register", 0x20U, 8U};
    effect_profile->preserved_storage.push_back(StorageLocation{"register", 0x40U, 8U});
    effect_profile->volatile_storage.push_back(StorageLocation{"register", 0x08U, 8U});
    effect_profile->register_write_rules.push_back({
        StorageLocation{"register", 0x00U, 4U}, StorageLocation{"register", 0x00U, 8U},
        recode::core::contracts::GlobalDfgRegisterWriteMode::zero_extend_high_bits});
    effect_profile->convention_is_established = true;

    auto first = make_function_manifest(0U);
    first.calling_convention_profile = abi_profile;
    first.machine_effect_profile = effect_profile;
    auto second = make_function_manifest(1U);
    second.calling_convention_profile = std::make_shared<AbiCallingConventionProfile>(*abi_profile);
    second.machine_effect_profile = std::make_shared<GlobalDfgMachineEffectProfile>(*effect_profile);
    auto third = make_function_manifest(2U);

    EXPECT_EQ(manifests.push_back(first), 0U);
    EXPECT_EQ(manifests.push_back(std::move(second)), 1U);
    EXPECT_EQ(manifests.push_back(third), 2U);
    ASSERT_EQ(manifests.size(), 3U);
    EXPECT_EQ(manifests.calling_convention_profile_count(), 1U);
    EXPECT_EQ(manifests.machine_effect_profile_count(), 1U);
    EXPECT_EQ(manifests.get(0U), first);
    EXPECT_EQ(*manifests.get(1U).calling_convention_profile, *abi_profile)
        << "Separately allocated equal ABI profiles must share one exact byte-range payload.";
    EXPECT_EQ(*manifests.get(1U).machine_effect_profile, *effect_profile)
        << "Separately allocated equal machine-effect profiles must share one exact byte-range payload.";
    EXPECT_EQ(manifests[1U].function, make_function_manifest(1U).function);
    EXPECT_FALSE(manifests.get(0U).source_body_content_id);
    EXPECT_FALSE(*manifests.get(0U).memory_big_endian);
    EXPECT_TRUE(*manifests.get(1U).memory_big_endian);
    EXPECT_EQ(manifests.get(2U).calling_convention_profile.has_value(), false);

    const auto found = std::ranges::find(manifests, std::string{"anchor-1"},
                                         &SemanticFunctionManifest::function_anchor);
    ASSERT_NE(found, manifests.end());
    EXPECT_EQ(found - manifests.begin(), 1);
    EXPECT_EQ(std::ranges::distance(manifests), 3);

    SemanticFunctionManifestTable copied = manifests;
    copied.replace_function_anchor(0U, "replacement-anchor");
    EXPECT_EQ(copied.function_anchor(0U), "replacement-anchor");
    EXPECT_EQ(manifests.function_anchor(0U), "anchor-0");
    EXPECT_NE(copied[0U].function_anchor, manifests[0U].function_anchor);

    copied.modify(2U, [](SemanticFunctionManifest& manifest) {
        manifest.operation_count += 7U;
        manifest.memory_big_endian = true;
    });
    EXPECT_EQ(copied[2U].operation_count, third.operation_count + 7U);
    EXPECT_TRUE(*copied[2U].memory_big_endian);
    EXPECT_EQ(manifests[2U], third);
    copied.compact();
    EXPECT_EQ(copied[0U].function_anchor, "replacement-anchor");
}

TEST(SemanticFunctionManifestTableTests, ReleasesBuilderProfileIndexesAndStartsANewAppendBatch) {
    SemanticFunctionManifestTable manifests;
    auto abi_profile = std::make_shared<AbiCallingConventionProfile>();
    abi_profile->id = "abi-index-release-test";
    auto effect_profile = std::make_shared<GlobalDfgMachineEffectProfile>();
    effect_profile->id = "effect-index-release-test";

    auto first = make_function_manifest(0U);
    first.calling_convention_profile = abi_profile;
    first.machine_effect_profile = effect_profile;
    auto second = make_function_manifest(1U);
    second.calling_convention_profile = abi_profile;
    second.machine_effect_profile = effect_profile;
    manifests.push_back(first);
    manifests.push_back(second);

    ASSERT_EQ(manifests.calling_convention_profile_count(), 1U);
    ASSERT_EQ(manifests.machine_effect_profile_count(), 1U);
    const auto profile_indexes_before = manifests.profile_interning_index_bytes();
    ASSERT_GT(profile_indexes_before, 0U);
    const auto resident_profile_bytes_before = manifests.profile_resident_bytes();
    ASSERT_GE(resident_profile_bytes_before, profile_indexes_before);

    manifests.release_profile_interning_indexes();
    EXPECT_EQ(manifests.profile_interning_index_bytes(), 0U);
    EXPECT_EQ(manifests.profile_resident_bytes(), resident_profile_bytes_before - profile_indexes_before);
    EXPECT_EQ(manifests.get(0U), first);
    EXPECT_EQ(manifests.get(1U), second);

    auto third = make_function_manifest(2U);
    third.calling_convention_profile = abi_profile;
    third.machine_effect_profile = effect_profile;
    EXPECT_EQ(manifests.push_back(third), 2U);
    EXPECT_EQ(manifests.calling_convention_profile_count(), 2U)
        << "A post-finalization append starts a new bounded dedup batch and may repeat an older payload.";
    EXPECT_EQ(manifests.machine_effect_profile_count(), 2U);
    EXPECT_GT(manifests.profile_interning_index_bytes(), 0U);
    EXPECT_EQ(manifests.get(2U), third);
    manifests.compact();
    EXPECT_EQ(manifests.calling_convention_profile_count(), 1U)
        << "Explicit compaction traverses every row and deduplicates equal payloads again.";
    EXPECT_EQ(manifests.machine_effect_profile_count(), 1U);
}

TEST(SemanticFunctionManifestTableTests, PageBackedReadsSurviveEvictionAndDetachOnCopyMutation) {
    SemanticFunctionManifestTable manifests;
    manifests.push_back(make_function_manifest(0U));
    manifests.push_back(make_function_manifest(1U));
    auto third = make_function_manifest(2U);
    auto abi_profile = std::make_shared<AbiCallingConventionProfile>();
    abi_profile->id = "paged-abi-profile";
    abi_profile->compiler_spec_id = "paged-compiler-spec";
    abi_profile->argument_register_slots.push_back(
        {4U, recode::core::AbiValueClass::vector, StorageLocation{"register", 0x100U, 16U}});
    abi_profile->callee_preserved_registers.push_back(StorageLocation{"register", 0x140U, 16U});
    abi_profile->shadow_space_bytes = 64U;
    abi_profile->stack_argument_alignment = 16U;
    third.calling_convention_profile = abi_profile;
    auto effect_profile = std::make_shared<GlobalDfgMachineEffectProfile>();
    effect_profile->id = "paged-machine-effect-profile";
    effect_profile->stack_pointer = StorageLocation{"register", 0x20U, 8U};
    effect_profile->preserved_storage.push_back(StorageLocation{"register", 0x40U, 8U});
    effect_profile->volatile_storage.push_back(StorageLocation{"register", 0x08U, 8U});
    effect_profile->register_write_rules.push_back({
        StorageLocation{"register", 0x00U, 4U}, StorageLocation{"register", 0x00U, 8U},
        recode::core::contracts::GlobalDfgRegisterWriteMode::zero_extend_high_bits});
    effect_profile->convention_is_established = true;
    third.machine_effect_profile = effect_profile;
    manifests.push_back(third);

    const auto make_page_view = []<typename Rows>(const Rows& rows, std::size_t page_size) {
        using Row = typename Rows::value_type;
        const auto row_bytes = std::as_bytes(std::span<const Row>{rows.data(), rows.size()});
        std::vector<std::byte> backing_bytes{row_bytes.begin(), row_bytes.end()};
        auto page_source = std::make_shared<FakeBoundedSemanticPageStore>(
            std::move(backing_bytes), page_size, 1U);
        auto view = SemanticPagedRowView<Row>::create(page_source, 0U, rows.size());
        if (!view)
            throw std::runtime_error{"A test function-manifest page view could not be created"};
        return std::pair{std::move(page_source), std::move(*view)};
    };

    auto [row_source, row_view] = make_page_view(manifests.row_segment(), 13U);
    auto [text_source, text_view] = make_page_view(manifests.text_segment(), 11U);
    manifests.attach_paged_backing(std::move(row_view), std::move(text_view));
    ASSERT_TRUE(manifests.is_paged_backed());
    EXPECT_EQ(manifests.row_segment().capacity(), 0U);
    EXPECT_EQ(manifests.text_segment().capacity(), 0U);

    const auto retained = manifests.get(2U);
    EXPECT_EQ(retained.function_anchor, "anchor-2");
    EXPECT_EQ(retained.function_anchor_material, "framed-anchor-material-2");
    EXPECT_EQ(retained.function.entry.offset, 0x1002U);
    ASSERT_TRUE(retained.calling_convention_profile);
    EXPECT_EQ(*retained.calling_convention_profile, *abi_profile)
        << "ABI profile payloads remain readable across single-frame eviction from the shared arena.";
    ASSERT_TRUE(retained.machine_effect_profile);
    EXPECT_EQ(*retained.machine_effect_profile, *effect_profile)
        << "Machine-effect profile payloads remain readable across single-frame eviction from the shared arena.";
    EXPECT_EQ(manifests[0U], make_function_manifest(0U));
    const auto found = std::ranges::find(manifests, std::string{"anchor-1"},
                                         &SemanticFunctionManifest::function_anchor);
    ASSERT_NE(found, manifests.end());
    EXPECT_EQ(found->function.entry.offset, 0x1001U);

    EXPECT_LE(row_source->statistics().resident_pages, 1U);
    EXPECT_LE(text_source->statistics().resident_pages, 1U);
    EXPECT_GT(row_source->statistics().page_evictions + text_source->statistics().page_evictions, 0U);

    SemanticFunctionManifestTable copied = manifests;
    copied.replace_function_anchor(0U, "changed-only-in-copy");
    EXPECT_FALSE(copied.is_paged_backed());
    EXPECT_TRUE(manifests.is_paged_backed());
    EXPECT_EQ(copied.function_anchor(0U), "changed-only-in-copy");
    EXPECT_EQ(manifests.function_anchor(0U), "anchor-0");
    EXPECT_EQ(retained.function_anchor, "anchor-2");

    SemanticFunctionManifestTable appended;
    appended.append_from(manifests);
    EXPECT_EQ(appended, manifests);
    EXPECT_TRUE(manifests.is_paged_backed());
}

} // namespace
} // namespace recode::core::tests
