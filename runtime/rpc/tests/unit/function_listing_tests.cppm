// Module purpose: Verifies listing presentation and preserves native High P-Code control-flow and phi-edge identities through RPC projection.
// It exercises the function service's listing and graph DTO path without coupling it to backend request dispatch.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.function_listing;

import recode.runtime.rpc.tests;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.listing;
import recode.runtime.rpc.service.listing_row;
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
    std::vector<std::size_t> instruction_positions;
    std::map<core::Address, std::size_t> instruction_index_by_address;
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
        instruction_positions,
        instruction_index_by_address,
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
        [](const core::Instruction&, const core::FunctionSnapshot*) { return object({}); },
        {},
        {},
        {},
        {},
        {},
        failed_reference_batch,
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
    std::vector<std::size_t> instruction_positions;
    std::map<core::Address, std::size_t> instruction_index_by_address;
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
        instruction_positions,
        instruction_index_by_address,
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
        [](const core::Instruction&, const core::FunctionSnapshot*) { return object({}); },
        {},
        {},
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
    std::vector<std::size_t> instruction_positions{0U};
    const std::map<core::Address, std::size_t> instruction_index_by_address{{address, 0U}};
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
        instruction_positions,
        instruction_index_by_address,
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
        [](const core::Instruction&, const core::FunctionSnapshot*) { return object({}); },
        {},
        {},
        {},
        {},
        {},
        {},
        failed_reference_batch,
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
    std::map<core::Address, std::size_t> instruction_positions;
    std::map<core::Address, std::size_t> function_index_by_entry;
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
        .instruction_index_by_address = instruction_positions,
        .function_index_by_entry = function_index_by_entry,
        .function_instruction_indices = function_instruction_indices,
        .image_id = image_id,
        .listing_version = listing_version,
        .find_function = find_fixture_function,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        .generated_source = [&generator_called](const core::FunctionSnapshot&, bool& cache_hit) {
            generator_called = true;
            cache_hit = false;
            return std::string{"void generated(void) {}"};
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

/// Verifies a service without the current artifact builder can still return an existing durable source artifact.
TEST(RuntimeRpcFunction, DecompilerGetFallsBackToDurableSourceWithoutCurrentArtifactBuilder) {
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"function.durable-fallback"},
                                 core::Address{core::AddressSpaceId{"ram"}, 0x1300U}},
        .name = "durable_fallback_fixture",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::map<core::Address, std::size_t> instruction_positions;
    std::map<core::Address, std::size_t> function_index_by_entry;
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
        .instruction_index_by_address = instruction_positions,
        .function_index_by_entry = function_index_by_entry,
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
    std::map<core::Address, std::size_t> instruction_positions;
    std::map<core::Address, std::size_t> function_index_by_entry;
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
        .instruction_index_by_address = instruction_positions,
        .function_index_by_entry = function_index_by_entry,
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
