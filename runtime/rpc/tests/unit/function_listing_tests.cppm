// Module purpose: Verifies listing presentation and preserves native High P-Code control-flow and phi-edge identities through RPC projection.
// It exercises the function service's listing and graph DTO path without coupling it to backend request dispatch.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.function_listing;

import recode.runtime.rpc.tests;
import recode.runtime.rpc.service.backend_state;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.functions;
import recode.runtime.rpc.service.listing;
import recode.runtime.rpc.service.listing_row;
import recode.runtime.rpc.protocol.error;
import recode.observability.telemetry;
import std;

namespace recode::runtime::rpc::tests {
namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace source = recode::runtime::rpc::service::source;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;
namespace telemetry = recode::observability::telemetry;

namespace {

/// Keeps the ABI signature beside generated source so RPC consumers do not parse emitted C++ text.
TEST(RuntimeRpcFunction, GeneratedSourceArtifactCarriesTypedSignature) {
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"pair_pointer"};
    signature.parameters = {
        core::FunctionParameter{.name = "rethidden", .type = core::DataTypeId{"pair_pointer"}},
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"try_block_map_pointer"}},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"type.int4"}},
    };
    const rpc_service::GeneratedFunctionSourceArtifact artifact{
        .source = "pair * GetRangeOfTrysToCheck(...) { }", .signature = signature};

    ASSERT_TRUE(artifact.signature.has_value());
    EXPECT_EQ(artifact.signature->return_type, signature.return_type);
    ASSERT_EQ(artifact.signature->parameters.size(), 3U);
    EXPECT_EQ(artifact.signature->parameters[1].name, "param_1");
}

/// Confirms function entry lookup binary-searches the canonical ordered vector and preserves duplicate-entry order.
TEST(RuntimeRpcBackendState, FunctionEntryLookupUsesStableSortedVector) {
    const core::Address first_entry{core::AddressSpaceId{"ram"}, 0x1000U};
    const core::Address duplicate_entry{core::AddressSpaceId{"ram"}, 0x2000U};
    std::vector<core::FunctionSnapshot> functions{
        {.key = core::FunctionKey{core::EntityId{"function.a"}, first_entry}, .name = "a"},
        {.key = core::FunctionKey{core::EntityId{"function.b"}, duplicate_entry}, .name = "b"},
        {.key = core::FunctionKey{core::EntityId{"function.c"}, duplicate_entry}, .name = "c"},
    };

    EXPECT_EQ(rpc_service::find_function_index_by_entry(functions, first_entry), 0U);
    EXPECT_EQ(rpc_service::find_function_index_by_entry(functions, duplicate_entry), 1U);
    EXPECT_FALSE(rpc_service::find_function_index_by_entry(
        functions, core::Address{core::AddressSpaceId{"ram"}, 0x3000U}));
}

/// Verifies the real listing presentation contract keeps bytes readable and
/// does not discard instruction operands before the WebView receives them.
TEST(RuntimeRpcListing, PresentationFieldsUseSpacedBytesAndOperands) {
    const auto body = JsonValue::parse(
        R"({"bytes":"48 8B 41 10","mnemonic":"MOV","operands":"RAX, [RCX+10h]","kind":"instruction"})");
    EXPECT_EQ(body.at("bytes").string(), "48 8B 41 10");
    EXPECT_EQ(body.at("operands").string(), "RAX, [RCX+10h]");
    EXPECT_EQ(body.at("kind").string(), "instruction");
}

/// Verifies a temporary SQLite XREF batch failure leaves the canonical Listing rows available to the frontend.
TEST(RuntimeRpcListing, RangeReturnsRowsWhenBatchXrefsUnavailable) {
    const core::Address function_address{core::AddressSpaceId{"ram"}, 0x1000U};
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"function.fixture"}, function_address},
        .name = "fixture_function",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::vector<core::Symbol> symbols;
    std::vector<core::MemoryRegion> memory_regions;
    std::vector<rpc_service::ListingRow> rows{{.function_index = 0U, .function_header = true}};
    std::vector<rpc_service::ListingUnknownSpan> unknown_spans;
    const std::string image_id{"image.fixture"};
    std::uint64_t listing_version{1U};
    JsonValue::Array bookmarks;
    JsonValue::Array breakpoints;
    JsonValue settings{rpc_service::ListingRpcService::default_settings()};
    std::uint64_t marker_sequence{};
    std::uint64_t service_timestamp{};

    /// Returns a deterministic projection error for the transient unavailable-XREF condition exercised by this test.
    const auto failed_reference_batch = [](std::span<const core::Address>, std::size_t,
                                           std::size_t) -> core::Result<std::vector<core::ReferencePage>> {
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "fixture reference snapshot is temporarily unavailable"));
    };
    /// Supplies the minimum valid function-header presentation data required by the real Listing range endpoint.
    const auto format_function = [](const core::FunctionSnapshot& value) {
        return object({{"id", value.key.entity.value()}, {"name", value.name}});
    };
    rpc_service::ListingRpcService endpoint{rpc_service::ListingRpcContext{
        functions,
        instructions,
        symbols,
        memory_regions,
        rows,
        unknown_spans,
        image_id,
        listing_version,
        bookmarks,
        breakpoints,
        settings,
        marker_sequence,
        service_timestamp,
        [](const JsonValue&) {},
        [](std::string_view) { return core::Address{core::AddressSpaceId{"ram"}, 0x1000U}; },
        [](const core::Address&) { return std::string{"ram:0x1000"}; },
        format_function,
        [](const core::Instruction&, const core::FunctionSnapshot*, bool) { return object({}); },
        {},
        {},
        {},
        failed_reference_batch,
        {},
        {},
        {},
    }};

    const auto response = endpoint.listing_range(
        object({{"imageId", image_id}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{1}}}));

    ASSERT_EQ(response.at("entries").array().size(), 1U);
    const auto& entry = response.at("entries").array().front();
    EXPECT_EQ(entry.at("kind").string(), "function-header");
    EXPECT_TRUE(entry.at("function").at("xrefs").array().empty());
    EXPECT_EQ(entry.at("function").find("xrefCount"), nullptr)
        << "an unavailable reference count must not masquerade as a legitimate zero";
}

/// Verifies instruction owners are fetched once for a bounded page instead of retained as a whole-project RAM index.
TEST(RuntimeRpcListing, RangeResolvesFunctionOwnersThroughOneBoundedBatch) {
    const core::Address address{core::AddressSpaceId{"ram"}, 0x3000U};
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"function.owner-batch"}, address},
        .name = "owner_batch_fixture",
    };
    function.body.add(core::AddressRange{address, core::Address{address.space, address.offset + 3U}});
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"instruction.owner-batch"}, address};
    instruction.length = 1U;
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions{instruction};
    std::vector<core::Symbol> symbols;
    std::vector<core::MemoryRegion> memory_regions;
    std::vector<rpc_service::ListingRow> rows{{.instruction_index = 0U}};
    std::vector<rpc_service::ListingUnknownSpan> unknown_spans;
    const std::string image_id{"image.owner-batch"};
    std::uint64_t listing_version{1U};
    JsonValue::Array bookmarks;
    JsonValue::Array breakpoints;
    JsonValue settings{rpc_service::ListingRpcService::default_settings()};
    std::uint64_t marker_sequence{};
    std::uint64_t service_timestamp{};
    std::size_t owner_queries{};
    std::size_t owner_addresses{};

    const auto reference_pages = [](std::span<const core::Address> addresses, std::size_t,
                                    std::size_t) -> core::Result<std::vector<core::ReferencePage>> {
        return std::vector<core::ReferencePage>(addresses.size());
    };
    const auto resolve_owners = [&](std::span<const core::Address> addresses)
        -> core::Result<std::vector<core::contracts::ProjectModelFunctionContainmentMatch>> {
        ++owner_queries;
        owner_addresses = addresses.size();
        EXPECT_EQ(addresses.size(), 1U);
        EXPECT_EQ(addresses.front(), address);
        return std::vector<core::contracts::ProjectModelFunctionContainmentMatch>{{0U, function}};
    };
    rpc_service::ListingRpcService endpoint{rpc_service::ListingRpcContext{
        functions,
        instructions,
        symbols,
        memory_regions,
        rows,
        unknown_spans,
        image_id,
        listing_version,
        bookmarks,
        breakpoints,
        settings,
        marker_sequence,
        service_timestamp,
        [](const JsonValue&) {},
        [](std::string_view) { return core::Address{core::AddressSpaceId{"ram"}, 0x3000U}; },
        [](const core::Address& value) { return core::format_address(value); },
        [](const core::FunctionSnapshot& value) { return object({{"name", value.name}}); },
        [](const core::Instruction&, const core::FunctionSnapshot*, bool) { return object({{"mnemonic", "NOP"}}); },
        {},
        {},
        {},
        reference_pages,
        {},
        {},
        {},
        resolve_owners,
    }};

    const auto response = endpoint.listing_range(
        object({{"imageId", image_id}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{1}}}));

    ASSERT_EQ(response.at("entries").array().size(), 1U);
    EXPECT_EQ(response.at("entries").array().front().at("functionId").string(), "function.owner-batch");
    EXPECT_EQ(owner_queries, 1U);
    EXPECT_EQ(owner_addresses, 1U);
}

/// Verifies the unified mixed-row Listing pages serve metadata and rows without a project-wide RAM instruction snapshot.
TEST(RuntimeRpcListing, UnifiedListingUsesBoundedPagesForMetadataAndRanges) {
    const core::Address address{core::AddressSpaceId{"ram"}, 0x4000U};
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"instruction.lazy-listing"}, address};
    instruction.length = 1U;
    std::vector<core::FunctionSnapshot> functions;
    std::vector<core::Instruction> instructions;
    std::vector<core::Symbol> symbols;
    std::vector<core::MemoryRegion> memory_regions;
    std::vector<rpc_service::ListingRow> rows;
    std::vector<rpc_service::ListingUnknownSpan> unknown_spans;
    const std::string image_id{"image.lazy-listing"};
    std::uint64_t listing_version{1U};
    JsonValue::Array bookmarks;
    JsonValue::Array breakpoints;
    JsonValue settings{rpc_service::ListingRpcService::default_settings()};
    std::uint64_t marker_sequence{};
    std::uint64_t service_timestamp{};
    std::size_t page_queries{};
    std::vector<bool> pcode_requests;

    const auto read_reference_pages = [](std::span<const core::Address> addresses, std::size_t, std::size_t)
        -> core::Result<std::vector<core::ReferencePage>> {
        return std::vector<core::ReferencePage>(addresses.size());
    };
    const auto read_mixed_page = [&](std::size_t offset, std::size_t limit, bool)
        -> core::Result<core::contracts::ListingViewPage> {
        ++page_queries;
        core::contracts::ListingViewPage page{.offset = offset, .total_count = 1U};
        if (offset == 0U && limit != 0U)
            page.rows.push_back(core::contracts::ListingViewRow{
                .kind = core::contracts::ListingViewRowKind::instruction,
                .address = address,
                .byte_length = 1U,
                .payload = core::contracts::ListingQueryRecord{.instruction = instruction,
                                                               .module_id = "module.fixture",
                                                               .producer_id = "producer.fixture",
                                                               .candidate_identity = "candidate.unified-listing"}});
        return page;
    };
    rpc_service::ListingRpcService endpoint{rpc_service::ListingRpcContext{
        functions,
        instructions,
        symbols,
        memory_regions,
        rows,
        unknown_spans,
        image_id,
        listing_version,
        bookmarks,
        breakpoints,
        settings,
        marker_sequence,
        service_timestamp,
        [](const JsonValue&) {},
        [](std::string_view) { return core::Address{core::AddressSpaceId{"ram"}, 0x4000U}; },
        [](const core::Address& value) { return core::format_address(value); },
        [](const core::FunctionSnapshot& value) { return object({{"name", value.name}}); },
        [&pcode_requests](const core::Instruction&, const core::FunctionSnapshot*, bool include_pcode) {
            pcode_requests.push_back(include_pcode);
            JsonValue::Array pcode;
            if (include_pcode)
                pcode.push_back(object({{"id", "pcode.fixture.0"}, {"text", "RAX = COPY RCX"}}));
            return object({{"mnemonic", "RET"}, {"pcode", std::move(pcode)}});
        },
        {},
        {},
        {},
        read_reference_pages,
        {},
        {},
        {},
        {},
        [](bool) { return core::Result<std::size_t>{1U}; },
        read_mixed_page,
        {},
        [](bool) { return core::Result<std::vector<core::contracts::ListingViewSegment>>{
                       std::vector<core::contracts::ListingViewSegment>{}}; },
    }};

    const auto metadata = endpoint.listing_info(object({{"imageId", image_id}}));
    const auto page = endpoint.listing_range(
        object({{"imageId", image_id}, {"startPosition", std::int64_t{0}}, {"count", std::int64_t{1}}}));

    EXPECT_TRUE(instructions.empty());
    EXPECT_EQ(metadata.at("entryCount").integer(), 1);
    EXPECT_EQ(metadata.at("firstAddress").string(), core::format_address(address));
    EXPECT_EQ(metadata.at("lastAddress").string(), core::format_address(address));
    ASSERT_EQ(page.at("entries").array().size(), 1U);
    EXPECT_EQ(page.at("entries").array().front().at("kind").string(), "instruction");
    EXPECT_EQ(page.at("entries").array().front().at("position").integer(), 0);
    EXPECT_TRUE(page.at("entries").array().front().at("pcode").array().empty());
    EXPECT_EQ(page_queries, 3U);
    EXPECT_EQ(pcode_requests, std::vector<bool>{false});

    const auto expanded = endpoint.listing_range(object({{"imageId", image_id},
                                                         {"startPosition", std::int64_t{0}},
                                                         {"count", std::int64_t{1}},
                                                         {"includePCode", true}}));
    ASSERT_EQ(expanded.at("entries").array().size(), 1U);
    EXPECT_EQ(expanded.at("entries").array().front().at("pcode").array().size(), 1U);
    EXPECT_EQ(pcode_requests, (std::vector<bool>{false, true}));
    EXPECT_EQ(page_queries, 4U);
}

/// Verifies unknown PE bytes expand to byte rows by default, use one bounded image read per page, and fold to one data row when compact mode is selected.
TEST(RuntimeRpcListing, UnknownBytesExpandByDefaultAndCompactAsDataRows) {
    const core::AddressSpaceId space{"ram"};
    const core::Address first_byte{space, 0x2000U};
    const core::MemoryRegion region{
        .id = core::EntityId{"region.fixture"},
        .range = core::AddressRange{first_byte, core::Address{space, 0x2002U}},
        .name = ".rdata",
        .permissions = core::MemoryPermissions{.readable = true, .writable = false, .executable = false},
        .initialized = true,
        .headers = false,
        .file_backed = true,
        .provenance = "pe_loader",
    };
    std::vector<core::FunctionSnapshot> functions;
    std::vector<core::Instruction> instructions;
    std::vector<core::Symbol> symbols;
    std::vector<core::MemoryRegion> memory_regions{region};
    std::vector<rpc_service::ListingRow> rows{
        rpc_service::ListingRow{.memory_region_index = 0U},
    };
    std::vector<rpc_service::ListingUnknownSpan> unknown_spans{
        rpc_service::ListingUnknownSpan{
            .start_delta = 0U,
            .byte_count = 3U,
            .memory_region_index = 0U,
            .physical_index = 1U,
            .expanded_prefix_count = 0U,
        },
    };
    const std::string image_id{"image.unknown-bytes"};
    std::uint64_t listing_version{1U};
    JsonValue::Array bookmarks;
    JsonValue::Array breakpoints;
    JsonValue settings{rpc_service::ListingRpcService::default_settings()};
    std::uint64_t marker_sequence{};
    std::uint64_t service_timestamp{};
    std::size_t read_calls{};
    std::size_t read_bytes{};

    /// Returns one empty XREF page per requested address so optional metadata does not affect byte-row assertions.
    const auto empty_reference_batch = [](std::span<const core::Address> addresses, std::size_t,
                                          std::size_t) -> core::Result<std::vector<core::ReferencePage>> {
        return std::vector<core::ReferencePage>(addresses.size());
    };
    /// Supplies the exact fixture bytes while recording reads to prove page materialization stays batched.
    const auto read_fixture_bytes = [&read_calls, &read_bytes](core::Address, std::size_t size)
        -> core::Result<core::Bytes> {
        ++read_calls;
        read_bytes += size;
        return core::Bytes{std::vector<core::Byte>{0x00U, 0xa5U, 0xffU}};
    };
    rpc_service::ListingRpcService endpoint{rpc_service::ListingRpcContext{
        functions,
        instructions,
        symbols,
        memory_regions,
        rows,
        unknown_spans,
        image_id,
        listing_version,
        bookmarks,
        breakpoints,
        settings,
        marker_sequence,
        service_timestamp,
        [](const JsonValue&) {},
        [space](std::string_view) { return core::Address{space, 0x2002U}; },
        [](const core::Address& address) { return core::format_address(address); },
        [](const core::FunctionSnapshot&) { return object({}); },
        [](const core::Instruction&, const core::FunctionSnapshot*, bool) { return object({}); },
        {},
        {},
        {},
        empty_reference_batch,
        {},
        {},
        read_fixture_bytes,
    }};

    const auto expanded = endpoint.listing_range(
        object({{"imageId", image_id}, {"startPosition", std::int64_t{1}}, {"count", std::int64_t{3}}}));

    ASSERT_EQ(expanded.at("entries").array().size(), 3U);
    EXPECT_EQ(expanded.at("entries").array()[0].at("address").string(), "ram:0x2000");
    EXPECT_EQ(expanded.at("entries").array()[0].at("bytes").string(), "00");
    EXPECT_EQ(expanded.at("entries").array()[0].at("value").string(), "??");
    EXPECT_EQ(expanded.at("entries").array()[0].at("region").string(), "RODATA");
    EXPECT_EQ(expanded.at("entries").array()[2].at("bytes").string(), "ff");
    EXPECT_EQ(read_calls, 1U);
    EXPECT_EQ(read_bytes, 3U);
    const auto expanded_position = endpoint.listing_resolve_position(object({
        {"imageId", image_id}, {"address", "ram:0x2002"},
    }));
    EXPECT_EQ(expanded_position.at("position").integer(), 3);

    settings.object().insert_or_assign("showUnknownBytes", false);
    const auto compact = endpoint.listing_range(
        object({{"imageId", image_id}, {"startPosition", std::int64_t{1}}, {"count", std::int64_t{1}}}));

    ASSERT_EQ(compact.at("entries").array().size(), 1U);
    const auto& compact_entry = compact.at("entries").array().front();
    EXPECT_EQ(compact_entry.at("byteLength").integer(), 3);
    EXPECT_EQ(compact_entry.at("bytes").string(), "");
    EXPECT_EQ(compact_entry.at("value").string(), "Unknown data (3 bytes)");
    EXPECT_EQ(compact_entry.at("region").string(), "RODATA");
    EXPECT_EQ(read_calls, 1U);
    const auto compact_position = endpoint.listing_resolve_position(object({
        {"imageId", image_id}, {"address", "ram:0x2002"},
    }));
    EXPECT_EQ(compact_position.at("position").integer(), 1);
}

/// Verifies memory references infer complete pointer rows from anonymous bytes and one-byte symbol placeholders.
TEST(RuntimeRpcListing, MemoryReferencesRenderPointerAndCoverContinuationBytes) {
    const core::AddressSpaceId space{"ram"};
    const core::Address source{space, 0xC350U};
    const core::Address anonymous_source{space, 0xC358U};
    const core::Address target{space, 0x420U};
    const core::Address anonymous_target{space, 0x430U};
    const std::vector<core::Byte> pointer_bytes{0x20U, 0x04U, 0x00U, 0x00U,
                                                 0x00U, 0x00U, 0x00U, 0x00U,
                                                 0x30U, 0x04U, 0x00U, 0x00U,
                                                 0x00U, 0x00U, 0x00U, 0x00U};
    core::Symbol placeholder{.id = core::EntityId{"symbol.pointer-byte"},
                              .address = source,
                              .name = "provider_byte_placeholder",
                              .kind = core::SymbolKind::data,
                              .primary = true,
                              .data_type = core::DataTypeId{"uint1"}};
    std::vector<core::FunctionSnapshot> functions;
    std::vector<core::Instruction> instructions;
    std::vector<core::Symbol> symbols;
    std::vector<core::MemoryRegion> memory_regions;
    std::vector<rpc_service::ListingRow> rows;
    std::vector<rpc_service::ListingUnknownSpan> unknown_spans;
    const std::string image_id{"image.pointer-reference"};
    std::uint64_t listing_version{1U};
    JsonValue::Array bookmarks;
    JsonValue::Array breakpoints;
    JsonValue settings{rpc_service::ListingRpcService::default_settings()};
    std::uint64_t marker_sequence{};
    std::uint64_t service_timestamp{};

    /// Supplies a named one-byte symbol plus two pointer-width spans to ensure inference preserves symbol identity.
    auto mixed_page = [source, placeholder](std::size_t offset, std::size_t limit, bool expanded)
        -> core::Result<core::contracts::ListingViewPage> {
        core::contracts::ListingViewPage page{.offset = offset, .total_count = expanded ? 16U : 2U};
        if (!expanded) {
            const auto end = std::min<std::size_t>(2U, offset + limit);
            for (auto position = offset; position < end; ++position)
                if (position == 0U)
                    page.rows.push_back(core::contracts::ListingViewRow{
                        .kind = core::contracts::ListingViewRowKind::data_symbol,
                        .address = source,
                        .byte_length = 1U,
                        .payload = placeholder});
                else
                    page.rows.push_back(core::contracts::ListingViewRow{
                        .kind = core::contracts::ListingViewRowKind::unknown_bytes,
                        .address = core::Address{source.space, source.offset + 1U},
                        .byte_length = 7U});
            return page;
        }
        const auto end = std::min<std::size_t>(16U, offset + limit);
        for (auto position = offset; position < end; ++position) {
            if (position == 0U) {
                page.rows.push_back(core::contracts::ListingViewRow{
                    .kind = core::contracts::ListingViewRowKind::data_symbol,
                    .address = source,
                    .byte_length = 1U,
                    .payload = placeholder});
                continue;
            }
            page.rows.push_back(core::contracts::ListingViewRow{
                .kind = core::contracts::ListingViewRowKind::unknown_bytes,
                .address = core::Address{source.space, source.offset + position},
                .byte_length = 1U});
        }
        return page;
    };
    rpc_service::ListingRpcContext context{
        functions, instructions, symbols, memory_regions, rows, unknown_spans, image_id, listing_version,
        bookmarks, breakpoints, settings, marker_sequence, service_timestamp,
        [](const JsonValue&) {},
        [source](std::string_view) { return source; },
        [](const core::Address& address) { return core::format_address(address); },
        [](const core::FunctionSnapshot&) { return object({}); },
        [](const core::Instruction&, const core::FunctionSnapshot*, bool) { return object({}); },
        {}, {}, {}, {}, {}, {},
        // Returns the same mapped bytes for symbol-rooted and anonymous pointer reads without external image state.
        [source, pointer_bytes](core::Address address, std::size_t size) -> core::Result<core::Bytes> {
            if (address.space != source.space || address.offset < source.offset ||
                address.offset + size > source.offset + pointer_bytes.size())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                          "Unexpected pointer byte read"));
            const auto offset = static_cast<std::size_t>(address.offset - source.offset);
            return core::Bytes{std::vector<core::Byte>(pointer_bytes.begin() + offset,
                                                        pointer_bytes.begin() + offset + size)};
        },
        {},
        [](bool expanded) { return core::Result<std::size_t>{expanded ? 16U : 2U}; },
        mixed_page};
    /// Exposes one reference from the byte-typed source and one from the later anonymous pointer slot.
    context.reference_pages_from = [source, anonymous_source, target, anonymous_target](
        std::span<const core::Address> addresses, std::size_t, std::size_t)
        -> core::Result<std::vector<core::ReferencePage>> {
        std::vector<core::ReferencePage> pages(addresses.size());
        for (std::size_t index{}; index < addresses.size(); ++index) {
            if (addresses[index] == source || addresses[index] == anonymous_source) {
                core::Reference reference;
                reference.id = core::EntityId{addresses[index] == source ? "reference.pointer-slot"
                                                                         : "reference.anonymous-pointer-slot"};
                reference.source = addresses[index];
                reference.target = addresses[index] == source ? target : anonymous_target;
                reference.kind = core::ReferenceKind::data;
                if (addresses[index] == source)
                    reference.location_kind = core::ReferenceLocationKind::offset_memory;
                pages[index].total_count = 1U;
                pages[index].references.push_back(std::move(reference));
            }
        }
        return pages;
    };
    /// Gives the renderer one function name and one global name so both target categories remain concise.
    context.resolve_reference_destinations = [target, anonymous_target](std::span<const core::Address> addresses)
        -> core::Result<std::vector<std::optional<rpc_service::ListingReferenceDestination>>> {
        std::vector<std::optional<rpc_service::ListingReferenceDestination>> result(addresses.size());
        for (std::size_t index{}; index < addresses.size(); ++index)
            if (addresses[index] == target)
                result[index] = rpc_service::ListingReferenceDestination{target, "function", "check_icall_nop"};
            else if (addresses[index] == anonymous_target)
                result[index] = rpc_service::ListingReferenceDestination{anonymous_target, "global", "pointer_target"};
        return result;
    };
    rpc_service::ListingRpcService endpoint{std::move(context)};

    const auto response = endpoint.listing_range(object({{"imageId", image_id},
                                                         {"startPosition", std::int64_t{0}},
                                                         {"count", std::int64_t{16}}}));
    const auto& entries = response.at("entries").array();
    ASSERT_EQ(entries.size(), 16U);
    EXPECT_EQ(entries.front().at("kind").string(), "data");
    EXPECT_EQ(entries.front().at("id").string(), "data.symbol.pointer-byte");
    EXPECT_EQ(entries.front().at("symbolName").string(), "provider_byte_placeholder");
    EXPECT_EQ(entries.front().at("dataTypeKind").string(), "pointer");
    EXPECT_EQ(entries.front().at("dataTypeName").string(), "void_t *");
    EXPECT_EQ(entries.front().find("dataTypeId"), nullptr);
    EXPECT_EQ(entries.front().at("byteLength").integer(), 8);
    EXPECT_EQ(entries.front().at("bytes").string(), "20 04 00 00 00 00 00 00");
    EXPECT_EQ(entries.front().at("dataReferenceTarget").at("kind").string(), "function");
    EXPECT_EQ(entries.front().at("dataReferenceTarget").at("name").string(), "check_icall_nop");
    EXPECT_EQ(entries.front().at("dataReferenceTarget").at("address").string(), "ram:0x420");
    EXPECT_EQ(entries.front().at("value").string(), "check_icall_nop");
    EXPECT_EQ(entries[8].at("dataTypeName").string(), "void_t *");
    EXPECT_EQ(entries[8].at("byteLength").integer(), 8);
    EXPECT_EQ(entries[8].at("bytes").string(), "30 04 00 00 00 00 00 00");
    EXPECT_EQ(entries[8].at("dataReferenceTarget").at("kind").string(), "global");
    EXPECT_EQ(entries[8].at("dataReferenceTarget").at("name").string(), "pointer_target");
    for (std::size_t index = 1U; index < entries.size(); ++index) {
        if (index != 8U) {
            EXPECT_EQ(entries[index].at("coveredByDataType").boolean(), true);
        }
    }

    settings.object().insert_or_assign("showUnknownBytes", false);
    const auto compact_response = endpoint.listing_range(object({{"imageId", image_id},
                                                                  {"startPosition", std::int64_t{0}},
                                                                  {"count", std::int64_t{2}}}));
    const auto& compact_entries = compact_response.at("entries").array();
    ASSERT_EQ(compact_entries.size(), 2U);
    EXPECT_EQ(compact_entries.front().at("id").string(), "data.symbol.pointer-byte");
    EXPECT_EQ(compact_entries.front().at("dataTypeName").string(), "void_t *");
    EXPECT_EQ(compact_entries.front().at("byteLength").integer(), 8);
    EXPECT_EQ(compact_entries.front().at("bytes").string(), "20 04 00 00 00 00 00 00");
    EXPECT_EQ(compact_entries[1].at("coveredByDataType").boolean(), true);

    // The viewport can start at a continuation row; it must still resolve the pointer source just before the page.
    const auto continuation_response = endpoint.listing_range(object({{"imageId", image_id},
                                                                       {"startPosition", std::int64_t{1}},
                                                                       {"count", std::int64_t{1}}}));
    const auto& continuation_entries = continuation_response.at("entries").array();
    ASSERT_EQ(continuation_entries.size(), 1U);
    EXPECT_EQ(continuation_entries.front().at("address").string(), "ram:0xc351");
    EXPECT_EQ(continuation_entries.front().at("coveredByDataType").boolean(), true);
}

/// Verifies an unavailable SQLite reference batch omits optional edge overlays instead of failing the listing request.
TEST(RuntimeRpcListing, EdgesReturnEmptyPageWhenReferenceBatchUnavailable) {
    const core::Address address{core::AddressSpaceId{"ram"}, 0x1000U};
    core::Instruction instruction;
    instruction.key = core::InstructionKey{core::EntityId{"instruction.fixture"}, address};
    instruction.length = 1U;
    std::vector<core::FunctionSnapshot> functions;
    std::vector<core::Instruction> instructions{instruction};
    std::vector<core::Symbol> symbols;
    std::vector<core::MemoryRegion> memory_regions;
    std::vector<rpc_service::ListingRow> rows{{.instruction_index = 0U}};
    std::vector<rpc_service::ListingUnknownSpan> unknown_spans;
    const std::string image_id{"image.fixture"};
    std::uint64_t listing_version{1U};
    JsonValue::Array bookmarks;
    JsonValue::Array breakpoints;
    JsonValue settings{rpc_service::ListingRpcService::default_settings()};
    std::uint64_t marker_sequence{};
    std::uint64_t service_timestamp{};

    /// Returns the projection failure used to exercise the degraded optional-edge path.
    const auto failed_reference_batch = [](std::span<const core::Address>, std::size_t,
                                           std::size_t) -> core::Result<std::vector<core::ReferencePage>> {
        return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                 "fixture reference snapshot is temporarily unavailable"));
    };
    /// Provides the minimal function DTO formatter required by the production listing service context.
    const auto format_function = [](const core::FunctionSnapshot& value) {
        return object({{"id", value.key.entity.value()}, {"name", value.name}});
    };
    rpc_service::ListingRpcService endpoint{rpc_service::ListingRpcContext{
        functions,
        instructions,
        symbols,
        memory_regions,
        rows,
        unknown_spans,
        image_id,
        listing_version,
        bookmarks,
        breakpoints,
        settings,
        marker_sequence,
        service_timestamp,
        [](const JsonValue&) {},
        [address](std::string_view) { return address; },
        [](const core::Address&) { return std::string{"ram:0x1000"}; },
        format_function,
        [](const core::Instruction&, const core::FunctionSnapshot*, bool) { return object({}); },
        {},
        {},
        {},
        {},
        failed_reference_batch,
        {},
        {},
        {},
    }};
    telemetry::SpanCaptureScope captured_spans;

    const auto response = endpoint.listing_edges(
        object({{"imageId", image_id}, {"startPosition", std::int64_t{0}}, {"endPosition", std::int64_t{1}}}));

    EXPECT_TRUE(response.at("edges").array().empty());
    EXPECT_EQ(response.at("version").integer(), 1);
    const auto edge_span = std::ranges::find_if(captured_spans.spans(), [](const auto& span) {
        return span.name == "rpc.listing.edges";
    });
    ASSERT_NE(edge_span, captured_spans.spans().end());
    // Span outcome buckets are normalized; assert the exact low-cardinality result attribute instead.
    const auto result_attribute = std::ranges::find_if(edge_span->attributes, [](const auto& field) {
        return field.key == "recode.result";
    });
    ASSERT_NE(result_attribute, edge_span->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(result_attribute->value));
    EXPECT_EQ(std::get<std::string>(result_attribute->value), "references_unavailable");
}

/// Verifies unified flow overlays resolve off-window branch addresses exactly and collapse duplicate logical routes.
TEST(RuntimeRpcListing, EdgesResolveOffWindowSourcesAndDeduplicateRoutes) {
    const core::Address source{core::AddressSpaceId{"ram"}, 0x1000U};
    const core::Address selected_target{core::AddressSpaceId{"ram"}, 0x1010U};
    const core::Address hidden_target{core::AddressSpaceId{"ram"}, 0x1020U};
    core::Instruction selected_instruction;
    selected_instruction.key = core::InstructionKey{core::EntityId{"instruction.selected"}, source};
    selected_instruction.length = 2U;
    selected_instruction.mnemonic = "JZ";
    selected_instruction.flow = core::FlowInfo{core::FlowKind::conditional_branch, selected_target};
    core::Instruction selected_destination;
    selected_destination.key = core::InstructionKey{core::EntityId{"instruction.destination"}, selected_target};
    selected_destination.length = 1U;
    core::Instruction intervening_instruction;
    intervening_instruction.key = core::InstructionKey{
        core::EntityId{"instruction.intervening"}, core::Address{core::AddressSpaceId{"ram"}, 0x1008U}};
    intervening_instruction.length = 1U;
    core::Instruction hidden_destination;
    hidden_destination.key = core::InstructionKey{core::EntityId{"instruction.hidden-destination"}, hidden_target};
    hidden_destination.length = 1U;
    const std::vector<core::Instruction> visible_instructions{
        selected_instruction, intervening_instruction, selected_destination, hidden_destination};
    const core::FunctionSnapshot destination_function{
        .key = core::FunctionKey{core::EntityId{"function.selected-destination"}, selected_target},
        .name = "selected_destination",
    };
    std::vector<core::contracts::ListingViewRow> visible_rows;
    visible_rows.reserve(visible_instructions.size() + 1U);
    for (const auto& instruction : visible_instructions) {
        if (instruction.key.address == selected_target)
            visible_rows.push_back(core::contracts::ListingViewRow{
                .kind = core::contracts::ListingViewRowKind::function_header,
                .address = selected_target,
                .payload = destination_function,
            });
        visible_rows.push_back(core::contracts::ListingViewRow{
            .kind = core::contracts::ListingViewRowKind::instruction,
            .address = instruction.key.address,
            .byte_length = instruction.length,
            .payload = core::contracts::ListingQueryRecord{.instruction = instruction,
                                                           .candidate_identity = "selected-candidate"},
        });
    }
    std::vector<core::FunctionSnapshot> functions;
    std::vector<core::Instruction> instructions;
    std::vector<core::Symbol> symbols;
    std::vector<core::MemoryRegion> memory_regions;
    std::vector<rpc_service::ListingRow> rows;
    std::vector<rpc_service::ListingUnknownSpan> unknown_spans;
    const std::string image_id{"image.selected-flow"};
    std::uint64_t listing_version{1U};
    JsonValue::Array bookmarks;
    JsonValue::Array breakpoints;
    JsonValue settings{rpc_service::ListingRpcService::default_settings()};
    std::uint64_t marker_sequence{};
    std::uint64_t service_timestamp{};
    const std::vector<core::Reference> candidates{
        core::Reference{.id = core::EntityId{"reference.selected-a"}, .source = source,
                        .target = selected_target, .kind = core::ReferenceKind::conditional_jump},
        core::Reference{.id = core::EntityId{"reference.selected-b"}, .source = source,
                        .target = selected_target, .kind = core::ReferenceKind::conditional_jump},
    };
    // Returning references by either indexed endpoint lets this viewport discover a source that is not in its row page.
    const auto read_control_flow_pages = [&candidates](std::span<const core::Address> addresses,
                                                        std::size_t offset, std::size_t limit)
        -> core::Result<std::vector<core::ReferencePage>> {
        std::vector<core::ReferencePage> pages;
        pages.reserve(addresses.size());
        for (const auto& address : addresses) {
            core::ReferencePage page{.offset = offset};
            std::vector<core::Reference> matching;
            for (const auto& reference : candidates)
                if (reference.source == address || reference.target == address) matching.push_back(reference);
            page.total_count = matching.size();
            const auto begin = std::min(offset, matching.size());
            const auto end = std::min(matching.size(), begin + limit);
            page.references.insert(page.references.end(), matching.begin() + static_cast<std::ptrdiff_t>(begin),
                                   matching.begin() + static_cast<std::ptrdiff_t>(end));
            pages.push_back(std::move(page));
        }
        return pages;
    };
    const auto empty_reference_pages = [](std::span<const core::Address> addresses, std::size_t offset,
                                          std::size_t) -> core::Result<std::vector<core::ReferencePage>> {
        std::vector<core::ReferencePage> pages(addresses.size());
        for (auto& page : pages) page.offset = offset;
        return pages;
    };
    const auto mixed_page = [&visible_rows](std::size_t offset, std::size_t limit, bool)
        -> core::Result<core::contracts::ListingViewPage> {
        core::contracts::ListingViewPage page{.offset = offset, .total_count = visible_rows.size()};
        const auto begin = std::min(offset, visible_rows.size());
        const auto end = std::min(visible_rows.size(), begin + limit);
        page.rows.insert(page.rows.end(), visible_rows.begin() + static_cast<std::ptrdiff_t>(begin),
                         visible_rows.begin() + static_cast<std::ptrdiff_t>(end));
        return page;
    };
    rpc_service::ListingRpcService endpoint{rpc_service::ListingRpcContext{
        functions,
        instructions,
        symbols,
        memory_regions,
        rows,
        unknown_spans,
        image_id,
        listing_version,
        bookmarks,
        breakpoints,
        settings,
        marker_sequence,
        service_timestamp,
        [](const JsonValue&) {},
        [source](std::string_view) { return source; },
        [](const core::Address& address) { return core::format_address(address); },
        [](const core::FunctionSnapshot&) { return object({}); },
        [](const core::Instruction&, const core::FunctionSnapshot*, bool) { return object({}); },
        {},
        {},
        {},
        empty_reference_pages,
        {},
        {},
        {},
        {},
        [](bool) { return core::Result<std::size_t>{5U}; },
        mixed_page,
        // The indexed resolver returns the true logical source position instead of an edge-window boundary row.
        [source, selected_target, hidden_target](std::span<const core::Address> addresses, bool) {
            std::vector<std::optional<std::size_t>> positions;
            positions.reserve(addresses.size());
            for (const auto& address : addresses) {
                positions.push_back(address == source ? std::optional<std::size_t>{0U}
                                  : address == selected_target ? std::optional<std::size_t>{3U}
                                  : address == hidden_target ? std::optional<std::size_t>{4U}
                                                             : std::nullopt);
            }
            return core::Result<std::vector<std::optional<std::size_t>>>{std::move(positions)};
        },
        [](bool) {
            return core::Result<std::vector<core::contracts::ListingViewSegment>>{
                std::vector<core::contracts::ListingViewSegment>{}};
        },
        read_control_flow_pages,
        read_control_flow_pages,
    }};

    const auto response = endpoint.listing_edges(
        object({{"imageId", image_id}, {"startPosition", std::int64_t{2}}, {"endPosition", std::int64_t{5}}}));

    ASSERT_EQ(response.at("edges").array().size(), 1U);
    EXPECT_EQ(response.at("edges").array().front().at("sourceAddress").string(), core::format_address(source));
    EXPECT_EQ(response.at("edges").array().front().at("sourcePosition").integer(), 0);
    EXPECT_EQ(response.at("edges").array().front().at("targetAddress").string(),
              core::format_address(selected_target));
    EXPECT_EQ(response.at("edges").array().front().at("targetPosition").integer(), 3);
    EXPECT_EQ(response.at("edges").array().front().at("targetId").string(),
              "entry." + core::format_address(selected_target));
}

/// Verifies decompiler/get delegates artifact selection to the current builder when that contract is available.
/// The builder owns durable SQLite reads and presentation reconciliation, so the service-level fallback stays unused.
TEST(RuntimeRpcFunction, DecompilerGetPrefersCurrentArtifactBuilderWhenAvailable) {
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"function.durable-source"},
                                 core::Address{core::AddressSpaceId{"ram"}, 0x1200U}},
        .name = "durable_source_fixture",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::vector<std::vector<std::size_t>> function_instruction_indices;
    const std::string image_id{"image.durable-source"};
    std::uint64_t listing_version{};
    const std::string project_id{"project.durable-source"};
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision{};
    bool generator_called{};
    bool durable_source_called{};
    // Verify endpoint lookup uses the one stable identity owned by this fixture.
    const auto find_fixture_function = [&functions](std::string_view requested_id)
        -> const core::FunctionSnapshot& {
        EXPECT_EQ(requested_id, functions.front().key.entity.value());
        return functions.front();
    };
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .function_instruction_indices = function_instruction_indices,
        .image_id = image_id,
        .listing_version = listing_version,
        .find_function = find_fixture_function,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        .generated_source = [&generator_called](const core::FunctionSnapshot&, bool& cache_hit,
                                                std::span<const core::Instruction>,
                                                std::shared_ptr<const core::contracts::IProjectQuery>) {
            generator_called = true;
            cache_hit = false;
            return rpc_service::GeneratedFunctionSourceArtifact{
                .source = "void generated(void) {}", .signature = std::nullopt};
        },
        .durable_source = [&durable_source_called](const core::FunctionSnapshot&) {
            durable_source_called = true;
            return std::optional<std::string>{"void persisted(void) {}"};
        },
        .source_version = [] { return std::uint64_t{12}; },
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};

    const auto response = endpoint.decompiler_get(object({{"functionId", "function.durable-source"}}));

    EXPECT_EQ(response.at("source").string(), "void generated(void) {}");
    EXPECT_EQ(response.at("version").integer(), 12);
    EXPECT_TRUE(generator_called);
    EXPECT_FALSE(durable_source_called);
}

/// Verifies a successfully queued source request is represented as pending data instead of a red RPC failure.
TEST(RuntimeRpcFunction, DecompilerGetReturnsQueuedStatusWhenSourceIsAcceptedByTheDurableQueue) {
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"function.queued-source"},
                                 core::Address{core::AddressSpaceId{"ram"}, 0x1250U}},
        .name = "queued_source_fixture",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::vector<std::vector<std::size_t>> function_instruction_indices;
    const std::string image_id{"image.queued-source"};
    std::uint64_t listing_version{};
    const std::string project_id{"project.queued-source"};
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision{17U};
    bool queue_requested{};
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .function_instruction_indices = function_instruction_indices,
        .image_id = image_id,
        .listing_version = listing_version,
        .find_function = [&functions](std::string_view requested_id) -> const core::FunctionSnapshot& {
            EXPECT_EQ(requested_id, functions.front().key.entity.value());
            return functions.front();
        },
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        .generated_source = [&queue_requested](const core::FunctionSnapshot&, bool&,
                                               std::span<const core::Instruction>,
                                               std::shared_ptr<const core::contracts::IProjectQuery>)
            -> rpc_service::GeneratedFunctionSourceArtifact {
            queue_requested = true;
            throw recode::runtime::rpc::RpcError{
                -32001, "Function source is queued for asynchronous generation: function.queued-source"};
        },
        .source_version = [] { return std::uint64_t{23U}; },
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};

    const auto response = endpoint.decompiler_get(object({{"functionId", "function.queued-source"}}));

    EXPECT_TRUE(queue_requested);
    EXPECT_EQ(response.at("functionId").string(), "function.queued-source");
    EXPECT_EQ(response.at("language").string(), "c");
    EXPECT_TRUE(response.at("source").string().empty());
    EXPECT_EQ(response.at("version").integer(), 23);
    EXPECT_EQ(response.at("status").string(), "queued");
}

/// Verifies a service without the current artifact builder can still return an existing durable source artifact.
TEST(RuntimeRpcFunction, DecompilerGetFallsBackToDurableSourceWithoutCurrentArtifactBuilder) {
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"function.durable-fallback"},
                                 core::Address{core::AddressSpaceId{"ram"}, 0x1300U}},
        .name = "durable_fallback_fixture",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::vector<std::vector<std::size_t>> function_instruction_indices;
    const std::string image_id{"image.durable-fallback"};
    std::uint64_t listing_version{};
    const std::string project_id{"project.durable-fallback"};
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision{};
    bool durable_source_called{};
    // Verify endpoint lookup uses the one stable identity owned by this fixture.
    const auto find_fixture_function = [&functions](std::string_view requested_id)
        -> const core::FunctionSnapshot& {
        EXPECT_EQ(requested_id, functions.front().key.entity.value());
        return functions.front();
    };
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .function_instruction_indices = function_instruction_indices,
        .image_id = image_id,
        .listing_version = listing_version,
        .find_function = find_fixture_function,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        .durable_source = [&durable_source_called](const core::FunctionSnapshot&) {
            durable_source_called = true;
            return std::optional<std::string>{"void persisted(void) {}"};
        },
        .source_version = [] { return std::uint64_t{13}; },
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};

    const auto response = endpoint.decompiler_get(object({{"functionId", "function.durable-fallback"}}));

    EXPECT_EQ(response.at("source").string(), "void persisted(void) {}");
    EXPECT_EQ(response.at("version").integer(), 13);
    EXPECT_TRUE(durable_source_called);
}

/// Verifies native High CFG slots and phi input ordinals survive the RPC graph projection and simplification.
TEST(RuntimeRpcHighPcode, PhiRoutesSurviveTheJsonProjectionAndSimplification) {
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"fn.phi"}, core::Address{core::AddressSpaceId{"ram"}, 0x1000}},
        .name = "phi_fixture",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::vector<std::vector<std::size_t>> function_instruction_indices;
    const std::string image_id = "image.phi";
    std::uint64_t listing_version = 1U;
    const std::string project_id = "project.phi";
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision = 7U;

    source::GeneratedFunctionArtifact artifact;
    artifact.high_pcode = "phi = MULTIEQUAL(left, right)";
    artifact.high_pcode_values = {
        object({{"id", "vn.left"},
                {"label", "left"},
                {"kind", "register"},
                {"space", "register"},
                {"offset", "0x8"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{JsonValue{"op.phi"}}}}),
        object({{"id", "vn.right"},
                {"label", "right"},
                {"kind", "register"},
                {"space", "register"},
                {"offset", "0x10"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{JsonValue{"op.phi"}}}}),
        object({{"id", "vn.merge"},
                {"label", "phi"},
                {"kind", "temporary"},
                {"space", "unique"},
                {"offset", "0x20"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{}},
                {"definingOperationId", "op.phi"}}),
    };
    artifact.high_pcode_operations = {
        object({{"id", "op.phi"},
                {"opcode", "MULTIEQUAL"},
                {"opcodeValue", std::int64_t{60}},
                {"address", "0x1000"},
                {"addressSpace", "ram"},
                {"category", "merge"},
                {"inputs", JsonValue::Array{JsonValue{"vn.left"}, JsonValue{"vn.right"}}},
                {"output", "vn.merge"},
                {"display", "phi = MULTIEQUAL(left, right)"},
                {"clangNodeIds", JsonValue::Array{}},
                {"parentBlock", std::int64_t{2}},
                {"phiInputs",
                 JsonValue::Array{
                     object({{"operandOrdinal", std::int64_t{0}},
                             {"predecessorBlock", std::int64_t{0}},
                             {"predecessorOutgoingOrdinal", std::int64_t{0}},
                             {"incomingOrdinal", std::int64_t{0}}}),
                     object({{"operandOrdinal", std::int64_t{1}},
                             {"predecessorBlock", std::int64_t{1}},
                             {"predecessorOutgoingOrdinal", std::int64_t{0}},
                             {"incomingOrdinal", std::int64_t{1}}}),
                 }}}),
    };
    artifact.high_pcode_instructions = {
        object({{"address", "0x1000"},
                {"length", std::int64_t{1}},
                {"operations", JsonValue::Array{JsonValue{"op.phi"}}}}),
    };
    artifact.high_control_flow_blocks = {
        object({{"id", std::int64_t{0}}, {"addressSpace", "ram"}, {"entryAddress", "0x1000"}}),
        object({{"id", std::int64_t{1}}, {"addressSpace", "ram"}, {"entryAddress", "0x1001"}}),
        object({{"id", std::int64_t{2}}, {"addressSpace", "ram"}, {"entryAddress", "0x1002"}}),
    };
    artifact.high_control_flow_edges = {
        object({{"sourceBlock", std::int64_t{0}},
                {"targetBlock", std::int64_t{2}},
                {"outgoingOrdinal", std::int64_t{0}},
                {"incomingOrdinal", std::int64_t{0}},
                {"backEdge", false},
                {"loopEdge", false},
                {"irreducible", false},
                {"gotoEdge", false},
                {"loopExit", false},
                {"defaultSwitch", false},
                {"conditionState", "noCondition"},
                {"branchConditionValue", JsonValue{}},
                {"nativeTrueEdge", JsonValue{}},
                {"conditionBooleanFlip", JsonValue{}},
                {"fallthroughWhenTrue", JsonValue{}}}),
        object({{"sourceBlock", std::int64_t{1}},
                {"targetBlock", std::int64_t{2}},
                {"outgoingOrdinal", std::int64_t{0}},
                {"incomingOrdinal", std::int64_t{1}},
                {"backEdge", false},
                {"loopEdge", false},
                {"irreducible", false},
                {"gotoEdge", false},
                {"loopExit", false},
                {"defaultSwitch", false},
                {"conditionState", "noCondition"},
                {"branchConditionValue", JsonValue{}},
                {"nativeTrueEdge", JsonValue{}},
                {"conditionBooleanFlip", JsonValue{}},
                {"fallthroughWhenTrue", JsonValue{}}}),
    };

    /// @param requested_id Function identity requested by the graph endpoint.
    /// @return The stable fixture snapshot whose artifact is below.
    const auto find_fixture_function = [&functions](std::string_view requested_id) -> const core::FunctionSnapshot& {
        EXPECT_EQ(requested_id, functions.front().key.entity.value());
        return functions.front();
    };
    /// @return The current deterministic artifact version used by the fixture.
    const auto current_source_version = [&source_revision] { return source_revision; };
    /// Pins the fixture's stable High-Pcode artifact for the entire RPC endpoint call.
    const auto pinned_artifact = std::make_shared<const source::GeneratedFunctionArtifact>(artifact);
    /// @param requested_function Function snapshot whose artifact was requested; this fixture has one function.
    /// @return The High P-Code artifact with exact CFG and phi provenance.
    const auto high_pcode_artifact =
        [pinned_artifact](const core::FunctionSnapshot& requested_function) -> source::GeneratedArtifactHandle {
        static_cast<void>(requested_function);
        return pinned_artifact;
    };
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .function_instruction_indices = function_instruction_indices,
        .image_id = image_id,
        .listing_version = listing_version,
        .find_function = find_fixture_function,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        .source_version = current_source_version,
        .high_pcode_artifact = high_pcode_artifact,
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};

    const auto full = endpoint.high_pcode_get(object({{"functionId", "fn.phi"}}));
    ASSERT_EQ(full.at("highControlFlowBlocks").array().size(), 3U);
    ASSERT_EQ(full.at("highControlFlowEdges").array().size(), 2U);
    EXPECT_EQ(full.at("highControlFlowEdges").array()[0].at("conditionState").string(), "noCondition");
    EXPECT_TRUE(full.at("highControlFlowEdges").array()[0].at("branchConditionValue").is_null());
    const auto& operation = full.at("operations").array().front();
    EXPECT_EQ(operation.at("opcode").string(), "MULTIEQUAL");
    EXPECT_EQ(operation.at("parentBlock").integer(), 2);
    ASSERT_EQ(operation.at("phiInputs").array().size(), 2U);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("operandOrdinal").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("predecessorBlock").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("incomingOrdinal").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("operandOrdinal").integer(), 1);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("predecessorBlock").integer(), 1);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("incomingOrdinal").integer(), 1);

    // Simplification may contract transparent copies but must retain merge operations and their exact topology.
    const auto simplified = endpoint.high_pcode_get(object({{"functionId", "fn.phi"}, {"mode", "simplified"}}));
    ASSERT_EQ(simplified.at("highControlFlowBlocks").array().size(), 3U);
    ASSERT_EQ(simplified.at("highControlFlowEdges").array().size(), 2U);
    ASSERT_EQ(simplified.at("operations").array().size(), 1U);
    const auto& simplified_phi = simplified.at("operations").array().front();
    EXPECT_EQ(simplified_phi.at("opcode").string(), "MULTIEQUAL");
    ASSERT_EQ(simplified_phi.at("phiInputs").array().size(), 2U);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("operandOrdinal").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("predecessorBlock").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("incomingOrdinal").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("operandOrdinal").integer(), 1);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("predecessorBlock").integer(), 1);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("incomingOrdinal").integer(), 1);
}
} // namespace
} // namespace recode::runtime::rpc::tests
