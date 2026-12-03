module;

#include <gtest/gtest.h>

export module undefined_function_coverage_tests;

import analyzer_cancellation_token;
import analyzer_test_support;
import analyzer_undefined_function_coverage;
import analyzer_types;
import std;

namespace recode::analyzer::tests {
namespace {

/// Mirrors Ghidra's simple-block reverse search: calls and indirect jumps do not establish ordinary predecessors.
TEST(UndefinedFunctionBlockModelTest, SimpleModelFindsOrdinaryRootAndIgnoresCallAndIndirectJumpSources) {
    UndefinedFunctionGraph graph;
    graph.add({0x1000U, 0x1010U, UndefinedFunctionEdgeKind::fallthrough});
    graph.add({0x1010U, 0x1020U, UndefinedFunctionEdgeKind::direct_jump});
    graph.add({0x9000U, 0x1020U, UndefinedFunctionEdgeKind::direct_call});
    graph.add({0xA000U, 0x1010U, UndefinedFunctionEdgeKind::indirect_jump});

    EXPECT_EQ(find_function_using_simple_block_model(graph, 0x1020U), std::optional<Address>{0x1000U});
}

/// A source-less simple-model cycle has no provable entry, so the isolated-entry model must be allowed to run.
TEST(UndefinedFunctionBlockModelTest, SimpleModelRejectsCyclesWithoutARoot) {
    UndefinedFunctionGraph graph;
    graph.add({0x2000U, 0x2010U, UndefinedFunctionEdgeKind::fallthrough});
    graph.add({0x2010U, 0x2000U, UndefinedFunctionEdgeKind::direct_jump});

    EXPECT_EQ(find_function_using_simple_block_model(graph, 0x2000U), std::nullopt);
}

/// Mirrors isolated-entry discovery: call targets are entries and traversal stops before another entry.
TEST(UndefinedFunctionBlockModelTest, IsolatedModelSplitsAtCallEntryAndFindsItsBody) {
    UndefinedFunctionGraph graph;
    graph.add({0x3000U, 0x3010U, UndefinedFunctionEdgeKind::fallthrough});
    graph.add({0x3010U, 0x3020U, UndefinedFunctionEdgeKind::fallthrough});
    graph.add({0x3020U, 0x3030U, UndefinedFunctionEdgeKind::direct_jump});
    graph.add({0x9000U, 0x3020U, UndefinedFunctionEdgeKind::direct_call});

    EXPECT_EQ(find_function_using_isolated_block_model(graph, 0x3010U), std::optional<Address>{0x3000U});
    EXPECT_EQ(find_function_using_isolated_block_model(graph, 0x3020U), std::optional<Address>{0x3020U});
    EXPECT_EQ(collect_undefined_function_body(graph, 0x3000U, {0x3000U, 0x3020U}),
              (std::set<Address>{0x3000U, 0x3010U}));
    EXPECT_EQ(collect_undefined_function_body(graph, 0x3020U, {0x3000U, 0x3020U}),
              (std::set<Address>{0x3020U, 0x3030U}));
}

/// Ghidra's isolated model allows multiple entries to retain the same reachable tail block.
TEST(UndefinedFunctionBlockModelTest, IsolatedEntriesRetainACommonTailInBothBodies) {
    UndefinedFunctionGraph graph;
    graph.add({0x4000U, 0x4010U, UndefinedFunctionEdgeKind::direct_jump});
    graph.add({0x4020U, 0x4010U, UndefinedFunctionEdgeKind::direct_jump});
    graph.add({0x4010U, 0x4030U, UndefinedFunctionEdgeKind::fallthrough});

    const std::set<Address> entries{0x4000U, 0x4020U};
    EXPECT_EQ(collect_undefined_function_body(graph, 0x4000U, entries),
              (std::set<Address>{0x4000U, 0x4010U, 0x4030U}));
    EXPECT_EQ(collect_undefined_function_body(graph, 0x4020U, entries),
              (std::set<Address>{0x4010U, 0x4020U, 0x4030U}));
}

/// Sequential LEA and RET instruction starts belong to one fallthrough component and therefore one body.
TEST(UndefinedFunctionBlockModelTest, GroupsSequentialLeaAndRetInstructionsIntoOneBody) {
    UndefinedFunctionGraph graph;
    graph.add({0x1400020A0U, 0x1400020A7U, UndefinedFunctionEdgeKind::fallthrough});

    const auto entry = find_function_using_simple_block_model(graph, 0x1400020A7U);
    ASSERT_EQ(entry, std::optional<Address>{0x1400020A0U});
    EXPECT_EQ(collect_undefined_function_body(graph, *entry),
              (std::set<Address>{0x1400020A0U, 0x1400020A7U}));
}

/// Requires evidence on the entry selected for the whole block-model body, not merely on the interior candidate.
TEST(UndefinedFunctionBlockModelTest, EntryReferenceFilterChecksTheSelectedStartAfterResolvingTheBody) {
    EXPECT_TRUE(AnalysisOptions{}.undefined_function_require_entry_reference);

    auto context = load_fixture("function_start_search");
    constexpr Address selected_entry{0x1000U};
    constexpr Address referenced_interior{0x1010U};
    UndefinedFunctionGraph graph;
    graph.add({selected_entry, referenced_interior, UndefinedFunctionEdgeKind::fallthrough});

    Reference interior_reference;
    interior_reference.source = 0x9000U;
    interior_reference.target = referenced_interior;
    interior_reference.kind = ReferenceKind::computed_call;
    ASSERT_TRUE(context.add_reference(std::move(interior_reference)));

    const auto resolved_entry = find_function_using_simple_block_model(graph, referenced_interior);
    ASSERT_EQ(resolved_entry, std::optional<Address>{selected_entry});
    const auto interior_has_reference = has_reference_at_undefined_function_entry(context, referenced_interior);
    ASSERT_TRUE(interior_has_reference) << (interior_has_reference ? "" : interior_has_reference.error());
    EXPECT_TRUE(*interior_has_reference) << "the candidate itself has an incoming reference";

    const auto entry_has_reference = has_reference_at_undefined_function_entry(context, *resolved_entry);
    ASSERT_TRUE(entry_has_reference) << (entry_has_reference ? "" : entry_has_reference.error());
    EXPECT_FALSE(*entry_has_reference)
        << "the block-model-selected start has no reference, so the inferred function must be rejected";

    Reference fallthrough_reference;
    fallthrough_reference.source = 0x8FF0U;
    fallthrough_reference.target = selected_entry;
    fallthrough_reference.kind = ReferenceKind::fallthrough;
    ASSERT_TRUE(context.add_reference(std::move(fallthrough_reference)));
    const auto sequential_entry = has_reference_at_undefined_function_entry(context, *resolved_entry);
    ASSERT_TRUE(sequential_entry) << (sequential_entry ? "" : sequential_entry.error());
    EXPECT_FALSE(*sequential_entry) << "a sequential fallthrough does not prove a function boundary";

    Reference entry_reference;
    const auto data_region = std::ranges::find_if(context.image().memory_regions(), [](const auto& region) {
        return !region.executable && region.size != 0U;
    });
    ASSERT_NE(data_region, context.image().memory_regions().end()) << "fixture must contain non-executable memory";
    entry_reference.source = data_region->start;
    entry_reference.target = selected_entry;
    entry_reference.kind = ReferenceKind::data;
    ASSERT_TRUE(context.add_reference(std::move(entry_reference)));
    const auto referenced_entry = has_reference_at_undefined_function_entry(context, *resolved_entry);
    ASSERT_TRUE(referenced_entry) << (referenced_entry ? "" : referenced_entry.error());
    EXPECT_TRUE(*referenced_entry) << "a data/vtable-style reference to the selected entry is valid evidence";
}

/// A code instruction's data-valued reference to executable code is not independent evidence of a function entry.
TEST(UndefinedFunctionBlockModelTest, RejectsExecutableCodeDataReferenceAtTheSelectedEntry) {
    auto context = load_fixture("function_start_search");
    prepare_fixture_listing(context);
    constexpr Address selected_entry{0x1000U};
    ASSERT_FALSE(context.instructions().empty()) << "fixture must contain decoded instructions";
    const Address code_instruction = context.instructions().begin()->first;
    ASSERT_TRUE(context.image().is_executable(code_instruction)) << "fixture's first instruction must be executable";

    Reference next_pc_reference;
    next_pc_reference.source = code_instruction;
    next_pc_reference.target = selected_entry;
    next_pc_reference.kind = ReferenceKind::data;
    ASSERT_TRUE(context.add_reference(std::move(next_pc_reference)));

    const auto has_reference = has_reference_at_undefined_function_entry(context, selected_entry);
    ASSERT_TRUE(has_reference) << (has_reference ? "" : has_reference.error());
    EXPECT_FALSE(*has_reference) << "code-derived next-PC references are not independent entry evidence";
}

/// Applies the exact-entry filter when the isolated model, rather than the simple model, supplies the body start.
TEST(UndefinedFunctionBlockModelTest, EntryReferenceFilterUsesTheIsolatedModelsSelectedEntry) {
    auto context = load_fixture("function_start_search");
    constexpr Address selected_entry{0x4000U};
    constexpr Address referenced_interior{0x4010U};
    UndefinedFunctionGraph graph;
    graph.add({selected_entry, referenced_interior, UndefinedFunctionEdgeKind::fallthrough});
    graph.add({referenced_interior, selected_entry, UndefinedFunctionEdgeKind::direct_jump});

    Reference interior_reference;
    interior_reference.source = 0xA000U;
    interior_reference.target = referenced_interior;
    interior_reference.kind = ReferenceKind::computed_jump;
    ASSERT_TRUE(context.add_reference(std::move(interior_reference)));

    EXPECT_EQ(find_function_using_simple_block_model(graph, referenced_interior), std::nullopt);
    const auto resolved_entry = find_function_using_isolated_block_model(graph, referenced_interior);
    ASSERT_EQ(resolved_entry, std::optional<Address>{selected_entry});
    const auto has_reference = has_reference_at_undefined_function_entry(context, *resolved_entry);
    ASSERT_TRUE(has_reference) << (has_reference ? "" : has_reference.error());
    EXPECT_FALSE(*has_reference)
        << "an xref to the isolated body's interior is not evidence for its selected start";
}

/// Indirect control flow can identify a function even when its entry was not a direct call target.
TEST(UndefinedFunctionCoverageTest, AcceptsPersistedComputedJumpAtTheSelectedEntry) {
    auto context = load_fixture("function_start_search");
    constexpr Address entry{0x2000U};
    auto source = std::make_shared<ProjectModelReadSource>();
    source->references_to_pages = [entry](std::span<const recode::core::Address> addresses,
                                          std::size_t offset, std::size_t limit)
        -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        if (offset != 0U || limit != undefined_function_entry_reference_page_size)
            return std::unexpected(std::string{"entry reference lookup must request one bounded reference page"});
        std::vector<recode::core::ReferencePage> pages(addresses.size());
        for (std::size_t index{}; index < addresses.size(); ++index) {
            auto& page = pages[index];
            if (addresses[index].space.name() != "ram" || addresses[index].offset != entry)
                continue;
            recode::core::Reference reference;
            reference.source = recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x3000U};
            reference.target = addresses[index];
            reference.kind = recode::core::ReferenceKind::computed_jump;
            page.total_count = 1U;
            page.references.push_back(std::move(reference));
        }
        return pages;
    };
    context.set_project_model_read_source(std::move(source));

    const auto has_reference = has_reference_at_undefined_function_entry(context, entry);
    ASSERT_TRUE(has_reference) << (has_reference ? "" : has_reference.error());
    EXPECT_TRUE(*has_reference);
}

/// Pointer data in a non-executable section (such as a vtable) is independent function-entry evidence.
TEST(UndefinedFunctionCoverageTest, AcceptsPersistedDataPointerFromNonExecutableMemory) {
    auto context = load_fixture("function_start_search");
    constexpr Address entry{0x2050U};
    const auto data_region = std::ranges::find_if(context.image().memory_regions(), [](const auto& region) {
        return !region.executable && region.size != 0U;
    });
    ASSERT_NE(data_region, context.image().memory_regions().end()) << "fixture must contain non-executable memory";
    const Address source_address = data_region->start;
    auto source = std::make_shared<ProjectModelReadSource>();
    source->references_to_pages = [entry, source_address](std::span<const recode::core::Address> addresses,
                                                          std::size_t offset, std::size_t limit)
        -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        if (offset != 0U || limit != undefined_function_entry_reference_page_size)
            return std::unexpected(std::string{"persisted data-pointer lookup must use one bounded reference page"});
        std::vector<recode::core::ReferencePage> pages(addresses.size());
        for (std::size_t index{}; index < addresses.size(); ++index) {
            auto& page = pages[index];
            if (addresses[index].space.name() != "ram" || addresses[index].offset != entry)
                continue;
            recode::core::Reference reference;
            reference.source = recode::core::Address{recode::core::AddressSpaceId{"ram"}, source_address};
            reference.target = addresses[index];
            reference.kind = recode::core::ReferenceKind::data;
            page.total_count = 1U;
            page.references.push_back(std::move(reference));
        }
        return pages;
    };
    context.set_project_model_read_source(std::move(source));

    const auto has_reference = has_reference_at_undefined_function_entry(context, entry);
    ASSERT_TRUE(has_reference) << (has_reference ? "" : has_reference.error());
    EXPECT_TRUE(*has_reference);
}

/// A persisted data relationship from executable code does not independently establish an entry point.
TEST(UndefinedFunctionCoverageTest, RejectsPersistedExecutableCodeDataReferenceAtTheSelectedEntry) {
    auto context = load_fixture("function_start_search");
    prepare_fixture_listing(context);
    constexpr Address entry{0x2050U};
    ASSERT_FALSE(context.instructions().empty()) << "fixture must contain decoded instructions";
    const Address source_address = context.instructions().begin()->first;
    ASSERT_TRUE(context.image().is_executable(source_address)) << "fixture's first instruction must be executable";
    auto source = std::make_shared<ProjectModelReadSource>();
    source->references_to_pages = [entry, source_address](std::span<const recode::core::Address> addresses,
                                                          std::size_t offset, std::size_t limit)
        -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        if (offset != 0U || limit != undefined_function_entry_reference_page_size)
            return std::unexpected(std::string{"persisted data lookup must use one bounded reference page"});
        std::vector<recode::core::ReferencePage> pages(addresses.size());
        for (std::size_t index{}; index < addresses.size(); ++index) {
            auto& page = pages[index];
            if (addresses[index].space.name() != "ram" || addresses[index].offset != entry)
                continue;
            recode::core::Reference reference;
            reference.source = recode::core::Address{recode::core::AddressSpaceId{"ram"}, source_address};
            reference.target = addresses[index];
            reference.kind = recode::core::ReferenceKind::data;
            page.total_count = 1U;
            page.references.push_back(std::move(reference));
        }
        return pages;
    };
    context.set_project_model_read_source(std::move(source));

    const auto has_reference = has_reference_at_undefined_function_entry(context, entry);
    ASSERT_TRUE(has_reference) << (has_reference ? "" : has_reference.error());
    EXPECT_FALSE(*has_reference);
}

/// Pages past sequential and scalar relationships instead of letting a preview hide a valid computed transfer.
TEST(UndefinedFunctionCoverageTest, SkipsPersistedFallthroughReferencesAndFindsLaterEntryEvidence) {
    auto context = load_fixture("function_start_search");
    constexpr Address entry{0x2050U};
    std::vector<std::size_t> queried_offsets;
    auto source = std::make_shared<ProjectModelReadSource>();
    source->references_to_pages = [&](std::span<const recode::core::Address> addresses,
                                      std::size_t offset, std::size_t limit)
        -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        queried_offsets.push_back(offset);
        if (limit != undefined_function_entry_reference_page_size || addresses.size() != 1U ||
            addresses.front().space.name() != "ram" || addresses.front().offset != entry ||
            (offset != 0U && offset != 64U))
            return std::unexpected(std::string{"unexpected bounded entry-reference page request"});
        std::vector<recode::core::ReferencePage> pages(1U);
        auto& page = pages.front();
        page.offset = offset;
        page.total_count = 65U;
        if (offset == 0U) {
            for (std::size_t index{}; index < limit; ++index) {
                recode::core::Reference reference;
                reference.source = recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x3000U + index};
                reference.target = addresses.front();
                reference.kind = recode::core::ReferenceKind::fallthrough;
                page.references.push_back(std::move(reference));
            }
        } else {
            recode::core::Reference reference;
            reference.source = recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x4000U};
            reference.target = addresses.front();
            reference.kind = recode::core::ReferenceKind::computed_call;
            page.references.push_back(std::move(reference));
        }
        return pages;
    };
    context.set_project_model_read_source(std::move(source));

    const auto has_reference = has_reference_at_undefined_function_entry(context, entry);
    ASSERT_TRUE(has_reference) << (has_reference ? "" : has_reference.error());
    EXPECT_TRUE(*has_reference);
    EXPECT_EQ(queried_offsets, (std::vector<std::size_t>{0U, 64U}));
}

/// Checks shifted block-model entries together in one bounded set-oriented project-query call.
TEST(UndefinedFunctionCoverageTest, BatchesSelectedEntryReferenceChecksAndMergesLocalReferences) {
    auto context = load_fixture("function_start_search");
    constexpr Address local_entry{0x2100U};
    constexpr Address persisted_entry{0x2200U};
    constexpr Address unreferenced_entry{0x2300U};
    std::size_t persisted_query_calls{};
    std::size_t persisted_target_count{};
    auto source = std::make_shared<ProjectModelReadSource>();
    source->references_to_pages = [&](std::span<const recode::core::Address> addresses,
                                      std::size_t offset, std::size_t limit)
        -> std::expected<std::vector<recode::core::ReferencePage>, std::string> {
        ++persisted_query_calls;
        persisted_target_count = addresses.size();
        if (offset != 0U || limit != undefined_function_entry_reference_page_size)
            return std::unexpected(std::string{"entry reference batch must request one bounded reference page"});
        std::vector<recode::core::ReferencePage> pages(addresses.size());
        for (std::size_t index{}; index < addresses.size(); ++index) {
            auto& page = pages[index];
            if (addresses[index].space.name() != "ram" || addresses[index].offset != persisted_entry)
                continue;
            recode::core::Reference reference;
            reference.source = recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0x3100U};
            reference.target = addresses[index];
            reference.kind = recode::core::ReferenceKind::computed_jump;
            page.total_count = 1U;
            page.references.push_back(std::move(reference));
        }
        return pages;
    };
    context.set_project_model_read_source(std::move(source));

    Reference local_reference;
    const auto data_region = std::ranges::find_if(context.image().memory_regions(), [](const auto& region) {
        return !region.executable && region.size != 0U;
    });
    ASSERT_NE(data_region, context.image().memory_regions().end()) << "fixture must contain non-executable memory";
    local_reference.source = data_region->start;
    local_reference.target = local_entry;
    local_reference.kind = ReferenceKind::data;
    ASSERT_TRUE(context.add_reference(std::move(local_reference)));

    const std::array entries{local_entry, persisted_entry, unreferenced_entry};
    const auto flags = undefined_function_entry_reference_flags(context, entries);
    ASSERT_TRUE(flags) << (flags ? "" : flags.error());
    EXPECT_EQ(*flags, (std::vector<std::uint8_t>{1U, 1U, 0U}));
    EXPECT_EQ(persisted_query_calls, 1U);
    EXPECT_EQ(persisted_target_count, 2U)
        << "only entries not satisfied by the current-run index are sent as one bounded batch";
}

/// Checks that exact prior function entries flow through the bounded project-model reader contract.
TEST(UndefinedFunctionCoverageTest, ReadsPersistedFunctionEntryFlagsThroughProjectQuerySource) {
    auto context = load_fixture("function_start_search");
    const Address entry = context.image().entry_point_va().value();
    auto source = std::make_shared<ProjectModelReadSource>();
    source->has_function_entry = [entry](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        if (addresses.size() > 512U)
            return std::unexpected(std::string{"test source received an oversized query"});
        std::vector<std::uint8_t> flags;
        flags.reserve(addresses.size());
        for (const Address address : addresses)
            flags.push_back(address == entry ? 1U : 0U);
        return flags;
    };
    context.set_project_model_read_source(std::move(source));

    const std::array candidates{entry, entry + 1U, entry};
    const auto flags = context.project_function_entry_flags(candidates);
    ASSERT_TRUE(flags) << (flags ? "" : flags.error());
    EXPECT_EQ(*flags, (std::vector<std::uint8_t>{1U, 0U, 1U}));
}

/// Streams persisted function snapshots without growing the mutable legacy function map.
TEST(UndefinedFunctionCoverageTest, StreamsPinnedProjectFunctionsInBoundedCursorPages) {
    auto context = load_fixture("function_start_search");
    constexpr std::size_t persisted_function_count = 600U;
    auto source = std::make_shared<ProjectModelReadSource>();
    std::size_t page_calls{};
    source->function_page = [&page_calls, persisted_function_count](
                                std::optional<recode::core::contracts::ProjectModelFunctionCursor> cursor,
                                std::size_t limit)
        -> std::expected<recode::core::contracts::ProjectModelFunctionCursorPage, std::string> {
        ++page_calls;
        if (limit != 512U)
            return std::unexpected(std::string{"project function reader received an invalid page limit"});
        const std::size_t first = cursor ? static_cast<std::size_t>(cursor->entry_offset / 16U + 1U) : 0U;
        const std::size_t end = std::min(persisted_function_count, first + limit);
        recode::core::contracts::ProjectModelFunctionCursorPage page;
        page.functions.reserve(end - first);
        page.row_sequences.reserve(end - first);
        for (std::size_t index = first; index < end; ++index) {
            const std::string id = "persisted-function-" + std::to_string(index);
            recode::core::FunctionSnapshot function;
            function.key = recode::core::FunctionKey{
                recode::core::EntityId{id},
                recode::core::Address{recode::core::AddressSpaceId{"ram"}, static_cast<std::uint64_t>(index * 16U)}};
            page.functions.push_back(std::move(function));
            page.row_sequences.push_back(index + 1U);
        }
        page.has_more = end < persisted_function_count;
        if (!page.functions.empty()) {
            const auto& last = page.functions.back().key;
            page.next_cursor = recode::core::contracts::ProjectModelFunctionCursor{
                std::string{last.entry.space.name()}, last.entry.offset, last.entity.value()};
        }
        return page;
    };
    context.set_project_model_read_source(std::move(source));

    std::size_t visited{};
    std::size_t callback_count{};
    std::optional<recode::core::Address> last_address;
    const auto streamed = context.visit_project_function_snapshot_batches(
        [&](std::span<const recode::core::FunctionSnapshot> functions) -> std::expected<void, std::string> {
            ++callback_count;
            if (functions.empty() || functions.size() > 512U)
                return std::unexpected(std::string{"project function scan delivered an invalid batch size"});
            for (const auto& function : functions) {
                if (last_address && function.key.entry <= *last_address)
                    return std::unexpected(std::string{"project function scan is not strictly address ordered"});
                last_address = function.key.entry;
                ++visited;
            }
            return {};
        });

    ASSERT_TRUE(streamed) << (streamed ? "" : streamed.error());
    EXPECT_EQ(visited, persisted_function_count);
    EXPECT_EQ(callback_count, 2U);
    EXPECT_EQ(page_calls, 2U);
    EXPECT_TRUE(context.functions().empty()) << "persisted functions must remain query-backed, not cloned into RAM";
}

/// Streams persisted selected data roots in bounded address-index pages without hydrating `AnalysisContext::data()`.
TEST(UndefinedFunctionCoverageTest, StreamsPinnedDataObjectsInBoundedAddressPages) {
    auto context = load_fixture("function_start_search");
    constexpr std::size_t persisted_data_count = 600U;
    const std::size_t local_data_count = context.data().size();
    auto source = std::make_shared<ProjectModelReadSource>();
    std::size_t page_calls{};
    source->data_object_range_page = [&page_calls, persisted_data_count](
                                                   recode::core::AddressRange range,
                                                   std::optional<recode::core::Address> cursor, std::size_t limit)
        -> std::expected<recode::core::contracts::ProjectModelDataObjectRangePage, std::string> {
        ++page_calls;
        if (limit != 512U || range.start.space.name() != "ram" || range.start.offset != 0U)
            return std::unexpected(std::string{"project data-object reader received an invalid request"});
        const std::size_t first = cursor ? static_cast<std::size_t>(cursor->offset / 16U + 1U) : 0U;
        const std::size_t end = std::min(persisted_data_count, first + limit);
        recode::core::contracts::ProjectModelDataObjectRangePage page;
        page.objects.reserve(end - first);
        for (std::size_t index = first; index < end; ++index) {
            const recode::core::Address address{recode::core::AddressSpaceId{"ram"},
                                                static_cast<std::uint64_t>(index * 16U)};
            recode::core::DataObject object;
            object.id = recode::core::EntityId{"persisted-data-" + std::to_string(index)};
            object.range = recode::core::AddressRange{address, address};
            object.selection = recode::core::CandidateSelectionState::selected;
            page.objects.push_back(std::move(object));
        }
        page.has_more = end < persisted_data_count;
        if (!page.objects.empty())
            page.next_cursor = page.objects.back().range.start;
        return page;
    };
    context.set_project_model_read_source(std::move(source));

    std::size_t visited{};
    std::size_t callback_count{};
    std::optional<recode::core::Address> last_address;
    const auto streamed = context.visit_project_data_object_range_batches(
        recode::core::AddressRange{
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, 0U},
            recode::core::Address{recode::core::AddressSpaceId{"ram"}, 10000U}},
        [&](std::span<const recode::core::DataObject> objects) -> std::expected<void, std::string> {
            ++callback_count;
            if (objects.empty() || objects.size() > 512U)
                return std::unexpected(std::string{"project data-object scan delivered an invalid batch size"});
            for (const auto& object : objects) {
                if (last_address && object.range.start <= *last_address)
                    return std::unexpected(std::string{"project data-object scan is not strictly address ordered"});
                last_address = object.range.start;
                ++visited;
            }
            return {};
        });

    ASSERT_TRUE(streamed) << (streamed ? "" : streamed.error());
    EXPECT_EQ(page_calls, 2U);
    EXPECT_EQ(callback_count, 2U);
    EXPECT_EQ(visited, persisted_data_count);
    EXPECT_EQ(context.data().size(), local_data_count)
        << "persisted data objects must remain query-backed, not appended to the local map";
}

/// Streams persisted memory-sourced references without hydrating the compatibility reference vector.
TEST(UndefinedFunctionCoverageTest, StreamsPinnedMemoryReferencesInBoundedBatches) {
    auto context = load_fixture("function_start_search");
    constexpr std::size_t persisted_reference_count = 600U;
    const std::size_t local_reference_count = context.references().size();
    auto source = std::make_shared<ProjectModelReadSource>();
    std::size_t reader_calls{};
    source->visit_memory_reference_batches = [&reader_calls, persisted_reference_count](
                                                 const ProjectMemoryReferenceBatchVisitor& visitor)
        -> std::expected<void, std::string> {
        for (std::size_t first{}; first < persisted_reference_count; first += 512U) {
            ++reader_calls;
            const std::size_t end = std::min(persisted_reference_count, first + 512U);
            std::vector<recode::core::Reference> batch;
            batch.reserve(end - first);
            for (std::size_t index = first; index < end; ++index) {
                recode::core::Reference reference;
                reference.id = recode::core::EntityId{"persisted-reference-" + std::to_string(index)};
                reference.source = recode::core::Address{
                    recode::core::AddressSpaceId{"ram"}, static_cast<std::uint64_t>(index * 16U)};
                reference.target = recode::core::Address{
                    recode::core::AddressSpaceId{"ram"}, static_cast<std::uint64_t>(index * 16U + 8U)};
                reference.kind = recode::core::ReferenceKind::data;
                batch.push_back(std::move(reference));
            }
            if (const auto visited = visitor(batch); !visited)
                return std::unexpected(visited.error());
        }
        return {};
    };
    context.set_project_model_read_source(std::move(source));

    std::size_t visited{};
    std::size_t callback_count{};
    std::optional<recode::core::Address> last_source;
    const auto streamed = context.visit_project_memory_reference_batches(
        [&](std::span<const recode::core::Reference> references) -> std::expected<void, std::string> {
            ++callback_count;
            if (references.empty() || references.size() > 512U)
                return std::unexpected(std::string{"project reference scan delivered an invalid batch size"});
            for (const auto& reference : references) {
                if (last_source && reference.source <= *last_source)
                    return std::unexpected(std::string{"project reference scan is not strictly source ordered"});
                last_source = reference.source;
                ++visited;
            }
            return {};
        });

    ASSERT_TRUE(streamed) << (streamed ? "" : streamed.error());
    EXPECT_EQ(reader_calls, 2U);
    EXPECT_EQ(callback_count, 2U);
    EXPECT_EQ(visited, persisted_reference_count);
    EXPECT_EQ(context.references().size(), local_reference_count)
        << "persisted references must remain query-backed, not appended to the local vector";
}

/// Verifies indirect evidence is promoted, decoded executable code is covered, and a second pass is a no-op.
TEST(UndefinedFunctionCoverageTest, InfersIndirectTargetAndClosesCoverageIdempotently) {
    auto context = load_fixture("function_start_search");
    prepare_fixture_listing(context);
    context.options().undefined_function_coverage = true;
    context.options().undefined_function_require_entry_reference = false;

    const auto source = std::ranges::find_if(context.instructions(), [&](const auto& row) {
        return context.image().is_executable(row.first);
    });
    ASSERT_NE(source, context.instructions().end());
    const auto target = std::ranges::find_if(context.instructions(), [&](const auto& row) {
        return row.first != source->first && context.image().is_executable(row.first) &&
               context.function_containing(row.first) == nullptr;
    });
    ASSERT_NE(target, context.instructions().end()) << "fixture should contain decoded unowned code";

    Reference indirect_target;
    indirect_target.source = source->first;
    indirect_target.target = target->first;
    indirect_target.kind = ReferenceKind::computed_call;
    ASSERT_TRUE(context.add_reference(std::move(indirect_target)));

    UndefinedFunctionCoverageAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent reference_added{.kind = EventKind::reference_added, .addresses = {source->first}};
    analyzer.analyze(context, std::span{&reference_added, 1U}, cancellation);

    EXPECT_EQ(context.function_at(target->first), nullptr)
        << "low-confidence entries must wait until all function-discovery callbacks have drained";
    analyzer.analysis_ended(context, false);

    const Function* inferred = context.function_containing(target->first);
    ASSERT_NE(inferred, nullptr);
    EXPECT_EQ(inferred->analysis_provenance, "inferred");
    analyzer.analysis_ended(context, false);
    for (const auto& [address, instruction] : context.instructions()) {
        static_cast<void>(instruction);
        if (context.image().is_executable(address))
            EXPECT_NE(context.function_containing(address), nullptr) << "unowned instruction at 0x" << std::hex << address;
    }

    const auto function_count_after_first_run = context.functions().size();
    analyzer.analyze(context, {}, cancellation);
    EXPECT_EQ(context.functions().size(), function_count_after_first_run);
}

/// Rejects a persisted indirect target if a live same-run function body already owns that address.
TEST(UndefinedFunctionCoverageTest, DoesNotCreateAnInferredEntryInsideALiveFunctionBody) {
    auto context = load_fixture("function_start_search");
    prepare_fixture_listing(context);
    context.options().undefined_function_coverage = true;
    context.options().undefined_function_require_entry_reference = false;

    std::optional<Address> target_address;
    std::uint32_t target_length{};
    for (auto instruction = context.instructions().begin(); instruction != context.instructions().end(); ++instruction) {
        const auto next = std::next(instruction);
        if (next == context.instructions().end() || instruction->second.instruction.length == 0U ||
            next->second.instruction.length == 0U ||
            instruction->first + instruction->second.instruction.length != next->first ||
            context.function_containing(instruction->first) != nullptr || context.function_containing(next->first) != nullptr)
            continue;
        const Address body_end = next->first + next->second.instruction.length - 1U;
        const std::array starts{instruction->first, next->first};
        if (context.create_project_coverage_function(instruction->first,
                                                     std::vector<AddressRange>{{instruction->first, body_end}}, starts,
                                                     "test-existing-owner", nullptr, false)) {
            target_address = next->first;
            target_length = static_cast<std::uint32_t>(next->second.instruction.length);
            break;
        }
    }
    ASSERT_TRUE(target_address) << "fixture should contain two adjacent unowned executable instructions";
    const Function* existing_owner = context.function_containing(*target_address);
    ASSERT_NE(existing_owner, nullptr);

    auto source = std::make_shared<ProjectModelReadSource>();
    source->executable_ranges = {AddressRange{*target_address, *target_address}};
    source->visit_instruction_batches = [target_address = *target_address, target_length](
                                            const ProjectCoverageInstructionBatchVisitor& visitor)
        -> std::expected<void, std::string> {
        const std::array batch{ProjectCoverageInstruction{target_address, target_length, false, std::nullopt}};
        return visitor(batch);
    };
    // The pinned snapshot predates the current-run function mutation and therefore reports no project owner.
    source->has_function_owner = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    source->has_inferred_reference = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 1U);
    };
    context.set_project_model_read_source(std::move(source));

    UndefinedFunctionCoverageAnalyzer analyzer;
    analyzer.analysis_ended(context, false);

    EXPECT_EQ(context.function_at(*target_address), nullptr);
    EXPECT_EQ(context.function_containing(*target_address), existing_owner);
}

/// Inferred functions may share Ghidra-style cold code only with undefined owners, never concrete functions.
TEST(UndefinedFunctionCoverageTest, AllowsSharedUndefinedBodyAndRejectsSharedConcreteBody) {
    auto context = load_fixture("function_start_search");
    prepare_fixture_listing(context);
    std::vector<Address> executable_instructions;
    for (const auto& [address, instruction] : context.instructions()) {
        static_cast<void>(instruction);
        if (context.image().is_executable(address) && context.function_containing(address) == nullptr)
            executable_instructions.push_back(address);
        if (executable_instructions.size() == 9U)
            break;
    }
    ASSERT_EQ(executable_instructions.size(), 9U) << "fixture should provide nine unowned executable instructions";
    const Address first_entry = executable_instructions[0];
    const Address second_entry = executable_instructions[2];
    const Address shared_tail = executable_instructions[4];
    const Address concrete_entry = executable_instructions[6];
    const Address rejected_entry = executable_instructions[8];

    const std::array first_starts{first_entry, shared_tail};
    ASSERT_TRUE(context.create_project_coverage_function(
        first_entry, std::vector<AddressRange>{{first_entry, first_entry}, {shared_tail, shared_tail}}, first_starts,
        "test-undefined-shared-tail", nullptr, true));

    const std::array second_starts{second_entry, shared_tail};
    EXPECT_FALSE(context.create_project_coverage_function(
        second_entry, std::vector<AddressRange>{{second_entry, second_entry}, {shared_tail, shared_tail}},
        second_starts, "test-undefined-shared-tail-strict", nullptr, true));
    ASSERT_TRUE(context.create_project_coverage_function(
        second_entry, std::vector<AddressRange>{{second_entry, second_entry}, {shared_tail, shared_tail}},
        second_starts, "test-undefined-shared-tail", nullptr, true, true));
    ASSERT_TRUE(context.function_at(first_entry)->undefined);
    ASSERT_TRUE(context.function_at(second_entry)->undefined);
    EXPECT_NE(context.function_containing(shared_tail), nullptr);

    const std::array concrete_starts{concrete_entry};
    ASSERT_TRUE(context.create_project_coverage_function(
        concrete_entry, std::vector<AddressRange>{{concrete_entry, concrete_entry}}, concrete_starts,
        "test-concrete-owner", nullptr, false));
    const std::array rejected_starts{rejected_entry, concrete_entry};
    EXPECT_FALSE(context.create_project_coverage_function(
        rejected_entry, std::vector<AddressRange>{{rejected_entry, rejected_entry},
                                                  {concrete_entry, concrete_entry}},
        rejected_starts, "test-shared-concrete-owner", nullptr, true, true));
}

/// A new candidate can traverse a tail body already owned by an earlier undefined-function pass.
TEST(UndefinedFunctionCoverageTest, TraversesPreviouslyOwnedUndefinedTailWhenBuildingAnotherBody) {
    auto context = load_fixture("function_start_search");
    prepare_fixture_listing(context);
    context.options().undefined_function_coverage = true;
    context.options().undefined_function_require_entry_reference = false;

    const auto has_non_call_flow_predecessor = [&](Address target) {
        if (const auto* incoming = context.reference_indices_to(target); incoming != nullptr) {
            for (const std::size_t index : *incoming) {
                if (index >= context.references().size())
                    return true;
                const Reference& reference = context.references()[index];
                if (reference.kind == ReferenceKind::fallthrough ||
                    reference.kind == ReferenceKind::conditional_jump ||
                    reference.kind == ReferenceKind::unconditional_jump ||
                    reference.kind == ReferenceKind::computed_jump)
                    return true;
            }
        }
        auto prior = context.instructions().lower_bound(target);
        while (prior != context.instructions().begin()) {
            --prior;
            if (target - prior->first > 15U)
                break;
            const auto& instruction = prior->second.instruction;
            if (instruction.flow.has_fallthrough && instruction.length != 0U &&
                static_cast<Address>(instruction.length) <= std::numeric_limits<Address>::max() - prior->first &&
                prior->first + static_cast<Address>(instruction.length) == target)
                return true;
        }
        return false;
    };

    std::vector<Address> unowned_executable;
    std::optional<Address> second_entry;
    for (const auto& [address, instruction] : context.instructions()) {
        static_cast<void>(instruction);
        if (!context.image().is_executable(address) || context.function_containing(address) != nullptr)
            continue;
        unowned_executable.push_back(address);
        if (!second_entry && !has_non_call_flow_predecessor(address))
            second_entry = address;
    }
    ASSERT_TRUE(second_entry) << "fixture should contain a predecessor-free unowned executable instruction";
    ASSERT_GE(unowned_executable.size(), 3U);

    std::optional<Address> first_entry;
    std::optional<Address> shared_tail;
    for (const Address address : unowned_executable) {
        if (address == *second_entry)
            continue;
        if (!first_entry)
            first_entry = address;
        else if (address != *first_entry) {
            shared_tail = address;
            break;
        }
    }
    ASSERT_TRUE(first_entry);
    ASSERT_TRUE(shared_tail);
    const std::array prior_body_starts{*first_entry, *shared_tail};
    ASSERT_TRUE(context.create_project_coverage_function(
        *first_entry, std::vector<AddressRange>{{*first_entry, *first_entry}, {*shared_tail, *shared_tail}},
        prior_body_starts, "test-prior-undefined-shared-tail", nullptr, true));

    const auto source = std::ranges::find_if(context.instructions(), [&](const auto& row) {
        return context.image().is_executable(row.first) && context.function_containing(row.first) != nullptr;
    });
    ASSERT_NE(source, context.instructions().end());

    Reference existing_tail_jump;
    existing_tail_jump.source = *first_entry;
    existing_tail_jump.target = *shared_tail;
    existing_tail_jump.kind = ReferenceKind::unconditional_jump;
    ASSERT_TRUE(context.add_reference(std::move(existing_tail_jump)));

    Reference new_tail_jump;
    new_tail_jump.source = *second_entry;
    new_tail_jump.target = *shared_tail;
    new_tail_jump.kind = ReferenceKind::unconditional_jump;
    ASSERT_TRUE(context.add_reference(std::move(new_tail_jump)));

    Reference entry_reference;
    entry_reference.source = source->first;
    entry_reference.target = *second_entry;
    entry_reference.kind = ReferenceKind::computed_call;
    ASSERT_TRUE(context.add_reference(std::move(entry_reference)));

    UndefinedFunctionCoverageAnalyzer analyzer;
    analyzer.analysis_ended(context, false);

    const Function* inferred = context.function_at(*second_entry);
    ASSERT_NE(inferred, nullptr);
    EXPECT_TRUE(inferred->undefined);
    EXPECT_TRUE(std::ranges::any_of(inferred->body_ranges, [&](const AddressRange& range) {
        return range.contains(*shared_tail);
    })) << "the new body must retain the instruction already owned by the earlier undefined function";
}

/// Rechecks persisted Listing rows through bounded callbacks without inserting them into the PE context map.
TEST(UndefinedFunctionCoverageTest, UsesProjectListingForPersistedCoverageWithoutHydratingInstructions) {
    auto context = load_fixture("function_start_search");
    context.options().undefined_function_coverage = true;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry);
    const auto decoded = context.decode(*entry);
    ASSERT_TRUE(decoded);
    ASSERT_GT(decoded->length, 0U);
    const Address body_end = *entry + decoded->length - 1U;
    ASSERT_TRUE(context.add_data(DataObject{*entry, static_cast<std::uint32_t>(decoded->length), "test-byte"}));

    auto source = std::make_shared<ProjectModelReadSource>();
    source->executable_ranges = {AddressRange{*entry, body_end}};
    std::size_t instruction_page_calls{};
    source->instruction_page = [entry = *entry, length = static_cast<std::uint32_t>(decoded->length),
                                &instruction_page_calls](
                                  std::optional<Address> cursor, std::size_t limit)
        -> std::expected<ProjectCoverageInstructionPage, std::string> {
        ++instruction_page_calls;
        EXPECT_EQ(limit, 512U);
        if (cursor)
            return ProjectCoverageInstructionPage{};
        return ProjectCoverageInstructionPage{
            .instructions = {ProjectCoverageInstruction{entry, length}},
            .next_cursor = std::nullopt,
        };
    };
    source->has_function_owner = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    source->has_inferred_reference = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        std::vector<std::uint8_t> candidates(addresses.size(), 0U);
        if (!candidates.empty())
            candidates.front() = 1U;
        return candidates;
    };
    context.set_project_model_read_source(std::move(source));

    UndefinedFunctionCoverageAnalyzer analyzer;
    CancellationToken cancellation;
    const AnalysisEvent code_added{.kind = EventKind::code_added, .addresses = {*entry}};
    analyzer.analyze(context, std::span{&code_added, 1U}, cancellation);
    EXPECT_EQ(instruction_page_calls, 0U)
        << "incremental callbacks must not rescan the persisted Listing; the full scan is a finalization step";
    analyzer.analysis_ended(context, false);
    EXPECT_EQ(instruction_page_calls, 1U)
        << "finalization discovers reference candidates and replays compact uncovered-instruction facts without "
           "scanning the persisted Listing again";

    const Function* undefined_function = context.function_at(*entry);
    ASSERT_NE(undefined_function, nullptr);
    EXPECT_TRUE(undefined_function->undefined)
        << "residual coverage owners created by Undefined Function Coverage must remain classified as undefined";
    EXPECT_EQ(undefined_function->analysis_provenance, "coverage-fallback");
    EXPECT_EQ(undefined_function->body_ranges, (std::vector<AddressRange>{AddressRange{*entry, body_end}}));
    EXPECT_TRUE(context.data().contains(*entry))
        << "coverage takes ownership from persisted decoded Listing evidence without deleting the data annotation";
    EXPECT_TRUE(context.instructions().empty())
        << "persisted Listing rows must stay query-backed instead of being cloned into AnalysisContext";

    const auto function_count_after_first_run = context.functions().size();
    analyzer.analysis_ended(context, false);
    EXPECT_EQ(context.functions().size(), function_count_after_first_run);
}

/// Applies the default strict entry-reference rule to residual coverage owners as well as CFG-inferred functions.
TEST(UndefinedFunctionCoverageTest, RejectsPersistedCoverageFallbackWithoutEntryReference) {
    auto context = load_fixture("function_start_search");
    prepare_fixture_listing(context);
    context.options().undefined_function_coverage = true;
    ASSERT_TRUE(context.options().undefined_function_require_entry_reference);
    const auto orphan = std::ranges::find_if(context.instructions(), [&](const auto& row) {
        return context.image().is_executable(row.first) && context.function_containing(row.first) == nullptr &&
               std::ranges::none_of(context.references(), [&](const Reference& reference) {
                   return reference.target == row.first;
               });
    });
    ASSERT_NE(orphan, context.instructions().end())
        << "fixture should contain an unowned decoded instruction without incoming references";
    const Address entry = orphan->first;
    const auto instruction_length = static_cast<std::uint32_t>(orphan->second.instruction.length);
    auto source = std::make_shared<ProjectModelReadSource>();
    source->executable_ranges = {AddressRange{entry, entry + instruction_length - 1U}};
    source->instruction_page = [entry, instruction_length](
                                  std::optional<Address> cursor, std::size_t limit)
        -> std::expected<ProjectCoverageInstructionPage, std::string> {
        EXPECT_EQ(limit, 512U);
        if (cursor)
            return ProjectCoverageInstructionPage{};
        return ProjectCoverageInstructionPage{
            .instructions = {ProjectCoverageInstruction{entry, instruction_length}},
            .next_cursor = std::nullopt,
        };
    };
    source->has_function_owner = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    source->has_inferred_reference = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    context.set_project_model_read_source(std::move(source));

    UndefinedFunctionCoverageAnalyzer analyzer;
    analyzer.analysis_ended(context, false);

    EXPECT_EQ(context.function_at(entry), nullptr)
        << "residual coverage must not promote an unreferenced instruction into a function entry";
}

/// Ensures a final pass covers decoded rows that this task has not committed into its pinned Listing snapshot yet.
TEST(UndefinedFunctionCoverageTest, MergesCurrentRunDecodedInstructionsWithPinnedProjectListing) {
    auto context = load_fixture("function_start_search");
    context.options().undefined_function_coverage = true;
    context.options().undefined_function_require_entry_reference = false;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry);
    ASSERT_TRUE(context.disassemble(*entry));
    ASSERT_TRUE(context.instructions().contains(*entry));

    const auto first = context.instructions().find(*entry);
    ASSERT_NE(first, context.instructions().end());
    const Address second_entry = *entry + first->second.instruction.length;
    if (!context.instructions().contains(second_entry))
        ASSERT_TRUE(context.disassemble(second_entry)) << "fixture entry should flow into a second instruction";
    const auto second = context.instructions().find(second_entry);
    ASSERT_NE(second, context.instructions().end());
    ASSERT_GT(second->second.instruction.length, 0U);
    const Address executable_end = second_entry + second->second.instruction.length - 1U;

    auto source = std::make_shared<ProjectModelReadSource>();
    source->executable_ranges = {AddressRange{*entry, executable_end}};
    source->instruction_page = [entry = *entry, length = first->second.instruction.length](
                                  std::optional<Address> cursor, std::size_t limit)
        -> std::expected<ProjectCoverageInstructionPage, std::string> {
        EXPECT_EQ(limit, 512U);
        if (cursor)
            return ProjectCoverageInstructionPage{};
        return ProjectCoverageInstructionPage{
            // The pinned snapshot contains only the old committed Listing. `second_entry` exists only in this run.
            .instructions = {ProjectCoverageInstruction{entry, static_cast<std::uint32_t>(length)}},
            .next_cursor = std::nullopt,
        };
    };
    source->has_function_owner = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    source->has_inferred_reference = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    context.set_project_model_read_source(std::move(source));

    UndefinedFunctionCoverageAnalyzer analyzer;
    analyzer.analysis_ended(context, false);

    EXPECT_NE(context.function_containing(*entry), nullptr);
    EXPECT_NE(context.function_containing(second_entry), nullptr)
        << "current-run instruction must be covered before it is committed to the project query";
    for (const auto& [address, instruction] : context.instructions()) {
        static_cast<void>(instruction);
        if (*entry <= address && address <= executable_end)
            EXPECT_NE(context.function_containing(address), nullptr)
                << "current-run instruction remained uncovered at 0x" << std::hex << address;
    }
}

/// Lets final persisted-Listing coverage see indirect evidence created during this same analyzer run.
TEST(UndefinedFunctionCoverageTest, MergesCurrentRunReferencesWithPinnedProjectReferences) {
    auto context = load_fixture("function_start_search");
    context.options().undefined_function_coverage = true;
    const auto entry = context.image().entry_point_va();
    ASSERT_TRUE(entry);
    const auto decoded = context.decode(*entry);
    ASSERT_TRUE(decoded);
    ASSERT_GT(decoded->length, 0U);
    const Address target = *entry + decoded->length;
    const auto target_instruction = context.decode(target);
    ASSERT_TRUE(target_instruction);
    ASSERT_GT(target_instruction->length, 0U);
    const Address body_end = target + target_instruction->length - 1U;

    auto source = std::make_shared<ProjectModelReadSource>();
    source->executable_ranges = {AddressRange{target, body_end}};
    source->instruction_page = [target, length = static_cast<std::uint32_t>(target_instruction->length)](
                                  std::optional<Address> cursor, std::size_t limit)
        -> std::expected<ProjectCoverageInstructionPage, std::string> {
        EXPECT_EQ(limit, 512U);
        if (cursor)
            return ProjectCoverageInstructionPage{};
        return ProjectCoverageInstructionPage{
            .instructions = {ProjectCoverageInstruction{target, length}},
            .next_cursor = std::nullopt,
        };
    };
    source->has_function_owner = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    source->has_inferred_reference = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        // The pinned snapshot predates the reference emitted by this run.
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };

    Reference same_run_reference;
    same_run_reference.source = target + target_instruction->length;
    same_run_reference.target = target;
    same_run_reference.kind = ReferenceKind::computed_call;
    ASSERT_TRUE(context.add_reference(std::move(same_run_reference)));
    context.set_project_model_read_source(std::move(source));

    UndefinedFunctionCoverageAnalyzer analyzer;
    analyzer.analysis_ended(context, false);

    const Function* undefined_function = context.function_at(target);
    ASSERT_NE(undefined_function, nullptr);
    EXPECT_TRUE(undefined_function->undefined)
        << "a residual coverage owner is still an undefined function even when the same-run reference was not in the pinned snapshot";
    EXPECT_EQ(undefined_function->analysis_provenance, "coverage-fallback");
    EXPECT_TRUE(context.instructions().empty())
        << "same-run references should be joined with project Listing rows without hydrating instructions";
}

/// Keeps one residual straight-line component intact across Listing pages and splits after a terminal instruction.
TEST(UndefinedFunctionCoverageTest, CarriesFallbackAcrossPagesAndStopsAfterTerminalInstruction) {
    auto context = load_fixture("aggressive_instruction_finder", "test_aggressive_instruction_finder.exe");
    context.options().undefined_function_coverage = true;
    context.options().undefined_function_require_entry_reference = false;
    const std::size_t initial_function_count = context.functions().size();

    constexpr std::size_t instruction_count{600U};
    const auto& regions = context.image().memory_regions();
    std::optional<Address> start;
    std::optional<AddressRange> executable_range;
    for (const auto& region : regions) {
        if (!region.executable || region.size < instruction_count)
            continue;
        const Address region_end = region.start + region.size - 1U;
        const Address last_candidate = region_end - (instruction_count - 1U);
        for (Address candidate = region.start; candidate <= last_candidate; candidate += 0x100U) {
            bool available = true;
            for (std::size_t offset{}; offset < instruction_count; ++offset) {
                const Address address = candidate + offset;
                if (context.instructions().contains(address) || context.function_containing(address) != nullptr) {
                    available = false;
                    break;
                }
            }
            if (!available)
                continue;
            start = candidate;
            executable_range = AddressRange{region.start, region_end};
            break;
        }
        if (start)
            break;
    }
    ASSERT_TRUE(start) << "fixture should contain 600 executable bytes without a local instruction or function owner";
    ASSERT_TRUE(executable_range);

    auto source = std::make_shared<ProjectModelReadSource>();
    source->executable_ranges = {*executable_range};
    source->visit_instruction_batches = [base = *start](const ProjectCoverageInstructionBatchVisitor& visitor)
        -> std::expected<void, std::string> {
        constexpr std::size_t page_size{512U};
        constexpr std::size_t instruction_count{600U};
        std::vector<ProjectCoverageInstruction> page;
        page.reserve(page_size);
        for (std::size_t index{}; index < instruction_count; ++index) {
            const Address address = base + index;
            const std::optional<Address> fallthrough = index == 512U ? std::nullopt
                                                                     : std::optional<Address>{address + 1U};
            page.push_back(ProjectCoverageInstruction{address, 1U, false, fallthrough});
            if (page.size() == page_size || index + 1U == instruction_count) {
                if (const auto visited = visitor(page); !visited)
                    return visited;
                page.clear();
            }
        }
        return {};
    };
    source->has_function_owner = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    source->has_inferred_reference = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    context.set_project_model_read_source(std::move(source));

    UndefinedFunctionCoverageAnalyzer analyzer;
    analyzer.analysis_ended(context, false);

    ASSERT_EQ(context.functions().size(), initial_function_count + 2U);
    const auto first = context.functions().find(*start);
    ASSERT_NE(first, context.functions().end());
    EXPECT_EQ(first->second.analysis_provenance, "coverage-fallback");
    EXPECT_TRUE(first->second.undefined);
    EXPECT_EQ(first->second.body_ranges, (std::vector<AddressRange>{{*start, *start + 512U}}));
    const auto after_terminal = context.functions().find(*start + 513U);
    ASSERT_NE(after_terminal, context.functions().end());
    EXPECT_EQ(after_terminal->second.body_ranges,
              (std::vector<AddressRange>{{*start + 513U, *start + 599U}}));
}

/// Stops the persisted coverage finalizer at the first bounded callback after task cancellation.
TEST(UndefinedFunctionCoverageTest, FinalizationObservesCancellationDuringPersistedListingScan) {
    auto context = load_fixture("function_start_search");
    context.options().undefined_function_coverage = true;
    const Address entry = context.image().entry_point_va().value();
    const std::size_t initial_function_count = context.functions().size();
    auto source = std::make_shared<ProjectModelReadSource>();
    source->executable_ranges = {AddressRange{entry, entry}};
    CancellationToken cancellation;
    std::size_t batch_calls{};
    source->visit_instruction_batches = [&cancellation, &batch_calls, entry](
                                            const ProjectCoverageInstructionBatchVisitor& visitor)
        -> std::expected<void, std::string> {
        ++batch_calls;
        const std::array batch{ProjectCoverageInstruction{entry, 1U, false, std::nullopt}};
        const auto delivered = visitor(batch);
        cancellation.cancel();
        return delivered;
    };
    source->has_function_owner = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    source->has_inferred_reference = [](std::span<const Address> addresses)
        -> std::expected<std::vector<std::uint8_t>, std::string> {
        return std::vector<std::uint8_t>(addresses.size(), 0U);
    };
    context.set_project_model_read_source(std::move(source));

    UndefinedFunctionCoverageAnalyzer analyzer;
    EXPECT_NO_THROW(analyzer.analysis_ended(context, false, cancellation));

    EXPECT_TRUE(cancellation.is_cancelled());
    EXPECT_EQ(batch_calls, 1U);
    EXPECT_EQ(context.functions().size(), initial_function_count)
        << "cancellation during finalization must not create a partial coverage owner";
}

} // namespace
} // namespace recode::analyzer::tests
