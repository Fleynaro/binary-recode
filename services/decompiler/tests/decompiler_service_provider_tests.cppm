// Module purpose: This test module verifies that project, memory, and decoder contracts are adapted into the native
// decompiler without losing ABI storage order or call-target identity. It also checks that each production service
// request shares one revision-pinned project query across metadata providers, preventing per-lookup snapshot churn.
module;

#include <gtest/gtest.h>

export module recode.service.decompiler.tests.provider;

import std;
import recode.core;
import recode.core.contracts.memory_provider;
import recode.core.contracts.pcode_decoder;
import recode.observability.telemetry;
import recode.runtime.event_store.log;
import recode.runtime.event_bus;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.projection;
import recode.service.decompiler;

namespace recode::services::decompiler::tests {

namespace telemetry = recode::observability::telemetry;
namespace event_store = recode::runtime::event_store;
namespace storage = recode::runtime::storage;

/// Supplies unused provider contracts so service setup can reach a deliberately invalid architecture snapshot.
class SetupFailurePcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Returns one stable identity for the fixture decoder.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"setup-failure-decoder-v1"};
    }

    /// Rejects instruction decoding because the architecture constructor must fail before this contract is consulted.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        static_cast<void>(request);
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                 "Setup-failure decoder must not be called"));
    }

    /// Returns an empty batch because decoding is outside this synchronous setup test.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return core::contracts::DecodeBatchResult{};
    }
};

/// Supplies a mapped-memory contract that remains unused until native architecture initialization succeeds.
class SetupFailureMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Returns a resource error to make any premature read visible to the owning test.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        static_cast<void>(address);
        static_cast<void>(size);
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Setup-failure memory must not be read"));
    }

    /// Returns no mapped region because architecture initialization stops before memory discovery.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns an empty map because no native load image should be constructed for this failure.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        return {};
    }
};

/// Supplies test code bytes while recording decoder requests that cross the gap between owned body ranges.
class DisjointBodyMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    /// Returns bytes only for the two one-byte body ranges used by the regression fixture.
    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        if (address.space.name() != "ram" || size == 0U || address.offset < 0x1000U || address.offset > 0x1002U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Disjoint-body fixture read escaped its bounded image"));
        std::vector<std::uint8_t> bytes(size, 0xC3U);
        return core::Bytes{std::move(bytes)};
    }

    /// The tiny fixture has no section metadata beyond direct bounded reads.
    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        static_cast<void>(address);
        return std::nullopt;
    }

    /// Returns no mapped ranges; the test exercises provider decoding rather than PE section discovery.
    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override { return {}; }
};

/// Decodes RET only at the two declared body starts and records every queried code address.
class DisjointBodyPcodeDecoder final : public core::contracts::IPCodeDecoder {
public:
    /// Returns a stable fixture identity for request-cache construction.
    [[nodiscard]] core::Result<std::string> configuration_fingerprint() const override {
        return std::string{"disjoint-body-decoder-v1"};
    }

    /// Supplies one RET instruction at each declared body range and rejects the intervening gap.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode(const core::contracts::DecodeRequest& request) const override {
        requested_addresses.push_back(request.address.offset);
        if (request.address.space.name() != "ram" ||
            (request.address.offset != 0x1000U && request.address.offset != 0x1002U))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Decoder was asked to cross a disjoint body gap"));
        core::DecodedInstruction decoded;
        decoded.address = request.address.offset;
        decoded.length = 1U;
        decoded.bytes = {0xC3U};
        decoded.mnemonic = "RET";
        decoded.assembly = "RET";
        decoded.is_x86 = true;
        decoded.pcode.push_back(core::PcodeOp{
            core::PcodeOpcode::return_op, std::nullopt, {core::StorageLocation{"const", 0U, 8U}}});
        return decoded;
    }

    /// The fixture uses only synchronous single-instruction requests.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult>
    decode_batch(const core::contracts::DecodeBatchRequest& request,
                 core::contracts::OperationContext context) const override {
        static_cast<void>(request);
        static_cast<void>(context);
        return core::contracts::DecodeBatchResult{};
    }

    /// Decoder entry points are synchronous in this test, so no additional locking is required.
    mutable std::vector<std::uint64_t> requested_addresses;
};

/// Verifies the service passes discontiguous ownership ranges to the native root before sequential decode begins.
TEST(DecompilerServiceProvider, RootDecodeSkipsLargeGapsBetweenBodyRanges) {
    auto memory = std::make_shared<DisjointBodyMemoryProvider>();
    auto decoder = std::make_shared<DisjointBodyPcodeDecoder>();
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"disjoint-body-root"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    request.function.name = "disjoint_body_root";
    request.function.body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x1000U},
                                                 core::Address{core::AddressSpaceId{"ram"}, 0x1000U}});
    request.function.body.add(core::AddressRange{core::Address{core::AddressSpaceId{"ram"}, 0x1002U},
                                                 core::Address{core::AddressSpaceId{"ram"}, 0x1002U}});
    request.providers.memory = memory;
    request.providers.pcode = decoder;

    DecompilerService service({}, nullptr, memory);
    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value())
        << (result.has_value() || result.error().message.empty() ? "decompilation failed" : result.error().message);
    EXPECT_FALSE(decoder->requested_addresses.empty());
    EXPECT_EQ(std::ranges::find(decoder->requested_addresses, 0x1001U), decoder->requested_addresses.end());
    EXPECT_NE(std::ranges::find(decoder->requested_addresses, 0x1000U), decoder->requested_addresses.end());
    EXPECT_NE(std::ranges::find(decoder->requested_addresses, 0x1002U), decoder->requested_addresses.end());
}

/// Verifies one decompiler operation reuses its pinned project revision and separates provider setup from architecture selection.
TEST(DecompilerServiceProvider, PinsOneProjectQueryForAllRequestProviders) {
    telemetry::SpanCaptureScope spans;
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-provider-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);
    const core::ProjectId project_id{"decompiler-pinned-query"};
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    storage::SqliteConnectionOptions connection_options;
    connection_options.memory_database = true;
    auto reference_store = std::make_shared<storage::SqliteProjectionStore>(
        "decompiler-provider-test", connection_options, nullptr, *event_log);
    ASSERT_TRUE(reference_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project_id, reference_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, reference_store, bus};
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"decompiler-pinned-function"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    request.function.name = "empty_pinned_function";
    request.providers.pcode = std::make_shared<SetupFailurePcodeDecoder>();
    request.providers.memory = std::make_shared<SetupFailureMemoryProvider>();
    request.providers.project = query;
    DecompilerService service({}, query, request.providers.memory);

    // Empty body exits after the symbol and type providers run, avoiding unrelated native decode setup.
    const auto result = service.decompile_now(request);

    ASSERT_FALSE(result.has_value())
        << (result.has_value() && !result->diagnostics.empty() ? result->diagnostics.front().message
                                                                : result.has_value() ? "fallback without diagnostic"
                                                                                     : result.error().message);
    EXPECT_EQ(result.error().code, core::DiagnosticCode::invalid_argument);

    // A function publication advances the global projection revision but leaves the type-family watermark intact.
    // The shared type cache should survive it, while the pinned SQLite reader from the first request is released.
    core::FunctionSnapshot unrelated_function;
    unrelated_function.key = core::FunctionKey{core::EntityId{"unrelated-function"},
                                                core::Address{core::AddressSpaceId{"ram"}, 0x2000U}};
    unrelated_function.name = "unrelated_function";
    unrelated_function.source = "test";
    unrelated_function.analysis_status = "ready";
    const std::array unrelated_event{core::events::function_state_changed(
        project_id, unrelated_function, core::CorrelationId{"unrelated-function-publication"})};
    const auto committed = coordinator.commit(project_id, unrelated_event);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    const auto repeated_result = service.decompile_now(request);
    ASSERT_FALSE(repeated_result.has_value());
    EXPECT_EQ(repeated_result.error().code, core::DiagnosticCode::invalid_argument);

    const auto projection_snapshot_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "projection.query_snapshot";
    });
    EXPECT_EQ(projection_snapshot_count, 2U);
    const auto architecture_span =
        std::ranges::find(spans.spans(), "decompiler.architecture.prepare", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(architecture_span, spans.spans().end());
    const auto architecture_result =
        std::ranges::find(architecture_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(architecture_result, architecture_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&architecture_result->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&architecture_result->value), "default_selected");
    const auto project_context_span =
        std::ranges::find(spans.spans(), "decompiler.project_context.prepare", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(project_context_span, spans.spans().end());
    const auto project_context_result =
        std::ranges::find(project_context_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(project_context_result, project_context_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&project_context_result->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&project_context_result->value), "providers_ready");
    const auto type_page_scan_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        if (span.name != "storage.sqlite_entity_query.page")
            return false;
        const auto enumeration = std::ranges::find(span.attributes, "recode.project.model_enumeration.kind",
                                                   &telemetry::Field::key);
        const auto* kind = enumeration == span.attributes.end() ? nullptr
                                                                 : std::get_if<std::int64_t>(&enumeration->value);
        return kind != nullptr && *kind ==
                                     static_cast<std::int64_t>(
                                         core::contracts::ProjectModelEnumerationKind::data_types);
    });
    EXPECT_EQ(type_page_scan_count, 0U);
    const auto maximum_type_size_count = std::ranges::count_if(spans.spans(), [](const auto& span) {
        return span.name == "storage.sqlite_entity_query.maximum_data_type_size";
    });
    EXPECT_EQ(maximum_type_size_count, 1U);
    std::vector<std::string> type_snapshot_results;
    for (const auto& span : spans.spans()) {
        if (span.name != "decompiler.provider.types.snapshot")
            continue;
        const auto result_field = std::ranges::find(span.attributes, "recode.result", &telemetry::Field::key);
        if (result_field != span.attributes.end())
            if (const auto* value = std::get_if<std::string>(&result_field->value))
                type_snapshot_results.push_back(*value);
    }
    ASSERT_EQ(type_snapshot_results.size(), 2U);
    EXPECT_EQ(type_snapshot_results[0], "resolver_ready");
    EXPECT_EQ(type_snapshot_results[1], "cache_hit");
    EXPECT_EQ(spans.truncated_span_count(), 0U);
}

/// Falls back to a failed listing when invalid provider architecture metadata aborts native initialization.
TEST(DecompilerServiceProvider, ArchitectureInitializationFailureHasFallbackOutcomeAndError) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    struct TemporaryDirectory final {
        std::filesystem::path path;
        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(path, error);
        }
    };
    TemporaryDirectory temporary_directory{
        std::filesystem::temp_directory_path() /
        ("recode-decompiler-listing-fallback-" +
         std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))};
    std::filesystem::create_directories(temporary_directory.path);
    const core::ProjectId project_id{"decompiler-listing-fallback"};
    const core::CorrelationId correlation{"decompiler-listing-fallback-correlation"};
    auto event_log = event_store::AppendOnlyLog::open(temporary_directory.path / "events.log");
    ASSERT_TRUE(event_log);
    auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
        temporary_directory.path / "projection.sqlite", storage::SqliteConnectionOptions{}, nullptr, *event_log);
    ASSERT_TRUE(projection_store->open(project_id));
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(project_id, projection_store);
    auto bus = std::make_shared<recode::runtime::event_bus::EventBus>();
    auto coordinator = recode::runtime::projections::ProjectionCoordinator{
        *event_log, query, projection_store, bus};
    std::vector<core::events::EventDraft> drafts;
    for (const auto& [offset, assembly] :
         std::array<std::pair<std::uint64_t, std::string_view>, 3>{{{0x2000U, "in_body_a"},
                                                                    {0x2002U, "in_body_b"},
                                                                    {0x3000U, "outside_body"}}}) {
        core::Instruction instruction;
        instruction.key = core::InstructionKey{
            core::EntityId{"fallback-instruction-" + std::to_string(offset)},
            core::Address{core::AddressSpaceId{"ram"}, offset}};
        instruction.length = 1U;
        instruction.bytes = core::Bytes{std::vector<std::uint8_t>{0x90U}};
        instruction.mnemonic = "NOP";
        instruction.assembly = std::string{assembly};
        instruction.provenance = "fallback-test";
        drafts.push_back(core::events::listing_state_changed(project_id, instruction, correlation));
    }
    const auto committed = coordinator.commit(project_id, drafts);
    ASSERT_TRUE(committed) << (committed ? "" : committed.error().message);

    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"invalid-provider-architecture"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x2000U};
    request.function.name = "invalid_provider_architecture";
    request.function.body.add(core::AddressRange{request.function.key.entry,
                                                   core::Address{core::AddressSpaceId{"ram"}, 0x2002U}});
    request.providers.pcode = std::make_shared<SetupFailurePcodeDecoder>();
    request.providers.memory = std::make_shared<SetupFailureMemoryProvider>();
    request.providers.project = query;
    auto architecture = std::make_shared<core::ArchitectureDescription>();
    architecture->pointer_size = 0;
    architecture->registers.push_back(
        core::RegisterDescriptor{"RSP", core::StorageLocation{"register", 0, 8}});
    request.providers.architecture = std::move(architecture);
    DecompilerService service({}, nullptr, nullptr);

    const auto result = service.decompile_now(request);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->status, core::DecompilationStatus::failed);
    EXPECT_FALSE(result->c_source.empty());
    ASSERT_EQ(result->raw_instructions.size(), 2U);
    EXPECT_NE(result->c_source.find("in_body_a"), std::string::npos);
    EXPECT_NE(result->c_source.find("in_body_b"), std::string::npos);
    EXPECT_EQ(result->c_source.find("outside_body"), std::string::npos);
    EXPECT_EQ(std::ranges::count_if(spans.spans(), [](const auto& span) {
                  return span.name == "projection.listing.compatibility_materialize";
              }),
              0U);
    const auto error_count = std::ranges::count_if(diagnostics.logs(), [](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   const auto* code = std::get_if<std::string>(&field.value);
                   return field.key == "recode.diagnostic.code" && code != nullptr &&
                          *code == "native_decompilation_failed_with_fallback";
               });
    });
    EXPECT_EQ(error_count, 1);
    const auto request_span = std::ranges::find(spans.spans(), "decompiler.request", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(request_span, spans.spans().end());
    EXPECT_EQ(request_span->outcome, "partial");
    const auto result_category =
        std::ranges::find(request_span->attributes, "recode.result", &telemetry::Field::key);
    ASSERT_NE(result_category, request_span->attributes.end());
    ASSERT_NE(std::get_if<std::string>(&result_category->value), nullptr);
    EXPECT_EQ(*std::get_if<std::string>(&result_category->value), "fallback");
    const auto initialize_span =
        std::ranges::find(spans.spans(), "decompiler.architecture.initialize", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(initialize_span, spans.spans().end());
    EXPECT_EQ(initialize_span->outcome, "error");
}

/// Reports a missing memory provider as one typed ERROR and marks the owning synchronous request span as failed.
TEST(DecompilerServiceProvider, MissingMemoryProviderHasSingleRequiredErrorAndFailedSpan) {
    telemetry::DiagnosticCaptureScope diagnostics;
    telemetry::SpanCaptureScope spans;
    core::contracts::DecompileRequest request;
    request.function.key.entity = core::EntityId{"missing-memory-provider"};
    request.function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0x1000U};
    request.function.name = "missing_memory_provider";
    DecompilerService service({}, nullptr, nullptr);

    const auto result = service.decompile_now(request);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().code, core::DiagnosticCode::resource_unavailable);
    EXPECT_EQ(result.error().message, "Decompiler requires an IMemoryProvider contract");
    const auto error_count = std::ranges::count_if(diagnostics.logs(), [](const auto& log) {
        return log.component == "decompiler" && log.severity == telemetry::Severity::error &&
               std::ranges::any_of(log.fields, [](const telemetry::Field& field) {
                   const auto* code = std::get_if<std::string>(&field.value);
                   return field.key == "recode.diagnostic.code" && code != nullptr &&
                          *code == "memory_provider_unavailable";
               });
    });
    EXPECT_EQ(error_count, 1);
    const auto request_span = std::ranges::find(spans.spans(), "decompiler.request", &telemetry::CapturedSpanRecord::name);
    ASSERT_NE(request_span, spans.spans().end());
    EXPECT_EQ(request_span->outcome, "error");
}

/// Prefers primary user names, retains secondary semantic names, and accepts named exports marked as defaults.
TEST(DecompilerServiceSymbolProvider, PreservesPrimaryNamedProjectDataSymbols) {
    const core::AddressSpaceId ram{"ram"};
    const core::Address global_address{ram, 0x140017ab4U};
    const core::Address secondary_address{ram, global_address.offset + 8U};

    core::Symbol pdb_global;
    pdb_global.id = core::EntityId{"pdb-engine-state"};
    pdb_global.address = global_address;
    pdb_global.name = "engine_state";
    pdb_global.kind = core::SymbolKind::data;
    pdb_global.primary = false;
    pdb_global.source = core::SymbolSource::pdb;
    pdb_global.source_priority = 3;

    core::Symbol user_global = pdb_global;
    user_global.id = core::EntityId{"user-engine-state"};
    user_global.name = "renamed_engine_state";
    user_global.primary = true;
    user_global.source = core::SymbolSource::user;
    user_global.source_priority = 4;

    core::Symbol generated_default = pdb_global;
    generated_default.id = core::EntityId{"default-engine-state"};
    generated_default.name = "DAT_140017ab4";
    generated_default.source = core::SymbolSource::default_name;
    generated_default.source_priority = 1;

    core::Symbol non_primary = pdb_global;
    non_primary.id = core::EntityId{"secondary-engine-state"};
    non_primary.name = "secondary_engine_state";
    non_primary.primary = false;
    non_primary.source_priority = 3;

    core::Symbol secondary_fallback = pdb_global;
    secondary_fallback.id = core::EntityId{"secondary-fallback-global"};
    secondary_fallback.address = secondary_address;
    secondary_fallback.name = "secondary_fallback_global";

    core::Symbol secondary_default = secondary_fallback;
    secondary_default.id = core::EntityId{"default-fallback-global"};
    secondary_default.name = "DAT_140017abc";
    secondary_default.primary = true;
    secondary_default.source = core::SymbolSource::default_name;
    secondary_default.source_priority = 1;

    core::Symbol named_export = pdb_global;
    named_export.id = core::EntityId{"export-26"};
    named_export.address = core::Address{ram, global_address.offset + 0x10U};
    named_export.name = "engine_state_export";
    named_export.primary = true;
    named_export.source = core::SymbolSource::default_name;
    named_export.source_priority = 1;

    core::Symbol function_symbol = pdb_global;
    function_symbol.id = core::EntityId{"function-at-global-address"};
    function_symbol.name = "unrelated_function";
    function_symbol.kind = core::SymbolKind::function;
    function_symbol.source_priority = 5;

    core::Symbol foreign_space = pdb_global;
    foreign_space.id = core::EntityId{"foreign-engine-state"};
    foreign_space.address = core::Address{core::AddressSpaceId{"overlay"}, global_address.offset};
    foreign_space.name = "foreign_engine_state";
    foreign_space.source_priority = 5;

    core::DataObject data_object;
    data_object.id = core::EntityId{"engine-state-storage"};
    data_object.range = core::AddressRange{global_address, core::Address{ram, global_address.offset + 3U}};
    core::DataObject secondary_data_object;
    secondary_data_object.id = core::EntityId{"secondary-global-storage"};
    secondary_data_object.range = core::AddressRange{secondary_address,
                                                    core::Address{ram, secondary_address.offset + 3U}};
    const std::array symbols{pdb_global, user_global, generated_default, non_primary, secondary_fallback,
                             secondary_default, named_export, function_symbol, foreign_space};
    const std::array data_objects{data_object, secondary_data_object};
    const ProjectTypeSnapshot data_types{};

    const auto descriptions = project_data_symbol_descriptions(symbols, data_types, nullptr, data_objects, ram);

    ASSERT_EQ(descriptions.size(), 3U);
    EXPECT_EQ(descriptions.front().address, global_address.offset);
    EXPECT_EQ(descriptions.front().space, "ram");
    EXPECT_EQ(descriptions.front().kind, recode::decompiler::SymbolKind::data);
    EXPECT_EQ(descriptions.front().name, "renamed_engine_state");
    EXPECT_EQ(descriptions.front().size, 4U);
    EXPECT_TRUE(descriptions.front().type_name.empty());
    EXPECT_EQ(descriptions[1].address, secondary_address.offset);
    EXPECT_EQ(descriptions[1].name, "secondary_fallback_global");
    EXPECT_EQ(descriptions[2].address, named_export.address->offset);
    EXPECT_EQ(descriptions[2].name, "engine_state_export");
}

/// Keeps offcut globals available while excluding unrelated globals from one native request's symbol installation.
TEST(DecompilerServiceSymbolProvider, ScopesProjectGlobalsToOverlappingPcodeAccesses) {
    const core::AddressSpaceId ram{"ram"};
    auto catalog = std::make_shared<ProjectSymbolCatalogSnapshot>();
    catalog->named_data_symbols = {
        recode::decompiler::SymbolDescription{.address = 0x1000U,
                                             .name = "engine_state",
                                             .kind = recode::decompiler::SymbolKind::data,
                                             .size = 8U,
                                             .space = "ram"},
        recode::decompiler::SymbolDescription{.address = 0x1000U,
                                             .name = "overlay_state",
                                             .kind = recode::decompiler::SymbolKind::data,
                                             .size = 8U,
                                             .space = "overlay"},
        recode::decompiler::SymbolDescription{.address = 0x2000U,
                                             .name = "unrelated_state",
                                             .kind = recode::decompiler::SymbolKind::data,
                                             .size = 4U,
                                             .space = "ram"},
    };
    catalog->named_data_symbol_prefix_max_end = {0x1007U, 0x1007U, 0x2003U};
    core::Symbol child_function;
    child_function.id = core::EntityId{"access-scoped-child-function"};
    child_function.address = core::Address{ram, 0x3000U};
    child_function.name = "engine_child";
    child_function.namespace_name = "engine";
    child_function.kind = core::SymbolKind::function;
    catalog->symbols.push_back(child_function);
    catalog->named_function_symbol_indices_by_address.push_back(0U);
    auto query = std::make_shared<recode::runtime::projections::SoftwareModelProjection>(
        core::ProjectId{"access-scoped-symbols"});
    core::FunctionSnapshot root;
    root.key.entity = core::EntityId{"access-scoped-symbols-root"};
    root.key.entry = core::Address{ram, 0x3000U};
    std::string exception_stage;
    QueryImportedTailCallProvider provider{query, catalog, nullptr, ram, root, exception_stage};
    const std::array offcut_access{recode::decompiler::DataAccessDescription{"ram", 0x1006U, 0x1006U}};

    const auto selected = provider.symbols_for_data_accesses(offcut_access);
    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected.front().name, "engine_state");
    EXPECT_EQ(provider.symbols().size(), 3U);

    // The pointer base can survive only as a const-space input after address arithmetic, not as a RAM varnode.
    const std::array unresolved_address_candidate{
        recode::decompiler::DataAccessDescription{"", 0x1000U, 0x1000U, true}};
    const auto unresolved_selected = provider.symbols_for_data_accesses(unresolved_address_candidate);
    ASSERT_EQ(unresolved_selected.size(), 1U);
    EXPECT_EQ(unresolved_selected.front().name, "engine_state");

    // Child bodies are not represented by the root's direct-callee edge list; the revision index supplies their names.
    const auto child_symbol = provider.symbol_at(0x3000U);
    ASSERT_TRUE(child_symbol);
    EXPECT_EQ(child_symbol->name, "engine_child");
    EXPECT_EQ(child_symbol->namespace_name, "engine");

    const std::array one_past_access{recode::decompiler::DataAccessDescription{"ram", 0x1008U, 0x1008U}};
    EXPECT_TRUE(provider.symbols_for_data_accesses(one_past_access).empty());
}

/// Preserves all ABI inputs represented by a root signature and records a separate miss without a project query.
TEST(DecompilerServicePrototypeProvider, PreservesRootSignatureStorageAndBehaviorFlags) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"prototype-provider-root"}, core::Address{code_space, 0x1000U}};
    root.name = "aggregate_call";
    root.no_return = true;

    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"Pair"};
    signature.return_storage = {core::StorageLocation{"register", 0x10U, 8U},
                                core::StorageLocation{"register", 0U, 8U}};
    signature.calling_convention = core::CallingConvention{"windows-x64", "x64-test"};
    signature.no_return = true;
    signature.inline_hint = true;
    signature.variadic = true;

    core::FunctionParameter split_parameter;
    split_parameter.name = "split_value";
    split_parameter.type = core::DataTypeId{"Pair"};
    split_parameter.storage = {core::StorageLocation{"register", 0x20U, 8U}, core::StorageLocation{"stack", 0x28U, 8U}};
    split_parameter.ordinal = 0U;
    signature.parameters.push_back(split_parameter);

    core::FunctionParameter scalar_parameter;
    scalar_parameter.name = "count";
    scalar_parameter.type = core::DataTypeId{"uint32_t"};
    scalar_parameter.storage = {core::StorageLocation{"register", 0x30U, 4U}};
    scalar_parameter.ordinal = 1U;
    scalar_parameter.indirect = true;
    signature.parameters.push_back(scalar_parameter);
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->calling_convention, "windows-x64");
    EXPECT_EQ(projected->return_type, "Pair");
    EXPECT_FALSE(projected->return_storage);
    EXPECT_EQ(projected->return_storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x10U, 8U}, {"register", 0U, 8U}}));
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].storage_pieces,
              (std::vector<recode::decompiler::Storage>{{"register", 0x20U, 8U}, {"stack", 0x28U, 8U}}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x30U, 4U}));
    EXPECT_TRUE(projected->parameters[1].indirect_storage);
    EXPECT_TRUE(projected->no_return);
    EXPECT_TRUE(projected->inline_function);
    EXPECT_TRUE(projected->variadic);

    EXPECT_FALSE(provider.prototype_at(0x2000U));
    const auto captured = provider.captured_prototype_assumptions();
    ASSERT_TRUE(captured);
    ASSERT_EQ(captured->size(), 2U);
    EXPECT_EQ((*captured)[0].function_address, root.key.entry);
    ASSERT_TRUE((*captured)[0].prototype);
    EXPECT_EQ((*captured)[0].prototype->parameters[0].storage_pieces, signature.parameters[0].storage);
    EXPECT_FALSE((*captured)[1].prototype);
    EXPECT_EQ((*captured)[1].function_address.offset, 0x2000U);
}

/// Reconstructs the GZF receiver when a namespaced `__thiscall` signature has no ordinary saved parameters.
TEST(DecompilerServicePrototypeProvider, SynthesizesMissingNamespacedThisPointerBeforeExplicitParameters) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"missing-this-prototype"}, core::Address{code_space, 0x1000U}};
    root.name = "Object";
    root.namespace_name = "engine::Object";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention = core::CallingConvention{"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "value", .type = core::DataTypeId{"int32"}, .ordinal = 0U});
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 2U);
    EXPECT_EQ(projected->parameters[0].name, "this");
    EXPECT_EQ(projected->parameters[0].type_name, "engine::Object *");
    EXPECT_TRUE(projected->parameters[0].this_pointer);
    EXPECT_EQ(projected->parameters[1].name, "value");
    EXPECT_FALSE(projected->parameters[1].this_pointer);
}

/// Associates the Ghidra Windows CFG fixup only with the exact named dispatcher function in an enabled request.
TEST(DecompilerServicePrototypeProvider, AppliesGuardDispatchFixupToExactWindowsTarget) {
    const core::AddressSpaceId code_space{"ram"};
    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"guard-dispatch-root"}, core::Address{code_space, 0x1000U}};
    root.name = "_guard_dispatch_icall";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention = core::CallingConvention{"__cdecl", "windows"};
    root.signature = signature;

    const auto architecture = recode::decompiler::make_x86_64_architecture();
    QueryPrototypeProvider enabled{nullptr, code_space, root, {}, architecture, {}, true};
    const auto target_prototype = enabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(target_prototype);
    EXPECT_EQ(target_prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});

    root.name = "_guard_dispatch_icall_nop";
    QueryPrototypeProvider noop_enabled{nullptr, code_space, root, {}, architecture, {}, true};
    const auto noop_prototype = noop_enabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(noop_prototype);
    EXPECT_EQ(noop_prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});

    root.name = "guard_dispatch_lookalike";
    QueryPrototypeProvider lookalike{nullptr, code_space, root, {}, architecture, {}, true};
    const auto lookalike_prototype = lookalike.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(lookalike_prototype);
    EXPECT_FALSE(lookalike_prototype->call_fixup);

    root.name = "_guard_dispatch_icall";
    QueryPrototypeProvider disabled{nullptr, code_space, root, {}, architecture, {}, false};
    const auto disabled_prototype = disabled.prototype_at(root.key.entry.offset);
    ASSERT_TRUE(disabled_prototype);
    EXPECT_FALSE(disabled_prototype->call_fixup);
}

/// Resolves the CFG call-fixup identity from an exact code function symbol when its function snapshot is default-named.
TEST(DecompilerServicePrototypeProvider, FindsGuardDispatchEntryByExactFunctionSymbol) {
    const core::AddressSpaceId code_space{"ram"};
    const core::AddressSpaceId foreign_space{"other"};
    core::Symbol exact_target;
    exact_target.address = core::Address{code_space, 0xB3E0U};
    exact_target.name = "_guard_dispatch_icall";
    exact_target.kind = core::SymbolKind::function;
    core::Symbol wrong_name = exact_target;
    wrong_name.address = core::Address{code_space, 0xB400U};
    wrong_name.name = "guard_dispatch_lookalike";
    core::Symbol exact_noop_target = exact_target;
    exact_noop_target.address = core::Address{code_space, 0xB400U};
    exact_noop_target.name = "_guard_dispatch_icall_nop";
    core::Symbol wrong_kind = exact_target;
    wrong_kind.address = core::Address{code_space, 0xB420U};
    wrong_kind.kind = core::SymbolKind::data;
    core::Symbol wrong_space = exact_target;
    wrong_space.address = core::Address{foreign_space, 0xB3E0U};
    const std::array symbols{exact_target, exact_noop_target, wrong_name, wrong_kind, wrong_space};

    const auto entries = guard_dispatch_function_entries(symbols, code_space);

    EXPECT_EQ(entries, (std::set<std::uint64_t>{0xB3E0U, 0xB400U}));
}

/// Keeps call-fixup metadata available without a signature and leaves forwarded arguments unconstrained.
TEST(DecompilerServicePrototypeProvider, BuildsVariadicFixupOnlyPrototypeForMissingDispatcherSnapshot) {
    const auto prototype = make_guard_dispatch_fixup_only_prototype(true, true);
    ASSERT_TRUE(prototype);
    EXPECT_EQ(prototype->call_fixup, std::optional<std::string>{"guard_dispatch_icall"});
    EXPECT_TRUE(prototype->variadic);
    EXPECT_TRUE(prototype->parameters.empty());

    EXPECT_FALSE(make_guard_dispatch_fixup_only_prototype(false, true));
    EXPECT_FALSE(make_guard_dispatch_fixup_only_prototype(true, false));
}

/// Builds the x86-64 Windows `call [RAX]` payload and rejects incomplete or mismatched processor contracts.
TEST(DecompilerServicePrototypeProvider, BuildsGuardDispatchPcodeOnlyForWindowsX64Rax) {
    core::ArchitectureDescription source_architecture;
    source_architecture.language_id = "x86:LE:64:default";
    source_architecture.compiler_spec_id = "windows";
    source_architecture.pointer_size = 8U;
    auto native_architecture = recode::decompiler::make_x86_64_architecture();

    const auto fixup = make_guard_dispatch_call_fixup(&source_architecture, native_architecture);
    ASSERT_TRUE(fixup);
    EXPECT_EQ(fixup->name, "guard_dispatch_icall");
    ASSERT_EQ(fixup->operations.size(), 1U);
    EXPECT_EQ(fixup->operations.front().opcode, std::to_underlying(core::PcodeOpcode::call_ind));
    ASSERT_EQ(fixup->operations.front().inputs.size(), 1U);
    const auto rax = std::ranges::find(native_architecture.registers, "RAX",
                                       &recode::decompiler::RegisterDescription::name);
    ASSERT_NE(rax, native_architecture.registers.end());
    EXPECT_EQ(fixup->operations.front().inputs.front().storage, rax->location);

    source_architecture.compiler_spec_id = "gcc";
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
    source_architecture.compiler_spec_id = "windows";
    source_architecture.language_id = "x86:LE:32:default";
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
    source_architecture.language_id = "x86:LE:64:default";
    native_architecture.registers.erase(
        std::ranges::find(native_architecture.registers, "RAX", &recode::decompiler::RegisterDescription::name));
    EXPECT_FALSE(make_guard_dispatch_call_fixup(&source_architecture, native_architecture));
}

/// Recovers scalar float register slots from the Windows x64 positional ABI when the PDB signature omits storage.
TEST(DecompilerServicePrototypeProvider, InfersWindowsX64FloatParameterStorage) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::string_view float_id{"type.test.float"};
    constexpr std::string_view integer_id{"type.test.uint32"};
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = float_id;
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);
    core::DataTypeDescriptor integer_type;
    integer_type.id = integer_id;
    integer_type.name = "uint32_t";
    integer_type.kind = core::DataTypeKind::unsigned_integer;
    integer_type.size = 4U;
    types->by_id.emplace(integer_type.id, integer_type);

    core::FunctionSnapshot root;
    root.key = core::FunctionKey{core::EntityId{"windows-float-prototype"}, core::Address{code_space, 0x3000U}};
    root.name = "combine_float";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{std::string{float_id}};
    signature.calling_convention = core::CallingConvention{"__cdecl", "windows"};
    signature.parameters = {
        core::FunctionParameter{"left", core::DataTypeId{std::string{float_id}}, {}, 0U},
        core::FunctionParameter{"right", core::DataTypeId{std::string{float_id}}, {}, 1U},
        core::FunctionParameter{"count", core::DataTypeId{std::string{integer_id}}, {}, 2U},
    };
    root.signature = signature;

    QueryPrototypeProvider provider{nullptr, code_space, root, {}, recode::decompiler::make_x86_64_architecture(),
                                    types};
    const auto projected = provider.prototype_at(root.key.entry.offset);

    ASSERT_TRUE(projected);
    ASSERT_EQ(projected->parameters.size(), 3U);
    EXPECT_EQ(projected->parameters[0].storage, (recode::decompiler::Storage{"register", 0x1200U, 4U}));
    EXPECT_EQ(projected->parameters[1].storage, (recode::decompiler::Storage{"register", 0x1240U, 4U}));
    EXPECT_FALSE(projected->parameters[2].storage);
    EXPECT_EQ(provider.inferred_float_parameter_storage_count(), 2U);
}

/// Uses the native scalar floating identity so PDB spellings do not introduce redundant casts in arithmetic output.
TEST(DecompilerServiceTypeProvider, MapsFloatingTypesToNativeScalarIdentity) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor float_type;
    float_type.id = "type.test.source_float";
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::floating_point;
    float_type.size = 4U;
    types->by_id.emplace(float_type.id, float_type);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(float_type.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "float4");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::floating_point);
    EXPECT_EQ(projected->size, 4U);
}

/// Resolves a synthesized qualified receiver pointer through the shared type snapshot without a stored pointer row.
TEST(DecompilerServiceTypeProvider, ResolvesSyntheticQualifiedReceiverPointer) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor object_type;
    object_type.id = "type.test.engine_object";
    object_type.name = "Object";
    object_type.namespace_name = "engine";
    object_type.kind = core::DataTypeKind::structure;
    object_type.size = 16U;
    object_type.alignment = 8U;
    types->by_id.emplace(object_type.id, object_type);
    types->id_by_name.emplace("engine::Object", object_type.id);

    QueryTypeProvider provider{types, {}, 8U};
    const auto projected = provider.type_named("engine::Object *");

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "engine::Object *");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::pointer);
    EXPECT_EQ(projected->size, 8U);
    EXPECT_EQ(projected->element_type, "engine::Object");
}

/// Prevents flattened PDB union alternatives from invalidating prototypes that merely point at the containing type.
TEST(DecompilerServiceTypeProvider, KeepsOverlappingPdbAggregateOpaqueForNativeLayout) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor context_type;
    context_type.id = "type.test.context";
    context_type.name = "_CONTEXT";
    context_type.kind = core::DataTypeKind::structure;
    context_type.size = 32U;
    context_type.alignment = 8U;
    context_type.source_archive = "PDB Universal";
    context_type.fields = {{"context.legacy", "Legacy", "type.uint8", 0U, 16U},
                           {"context.vector", "Vector", "type.uint8", 0U, 16U},
                           {"context.tail", "Tail", "type.uint8", 16U, 8U}};
    types->by_id.emplace(context_type.id, context_type);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(context_type.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->name, "_CONTEXT");
    EXPECT_EQ(projected->kind, recode::decompiler::TypeKind::structure);
    EXPECT_EQ(projected->size, 32U);
    EXPECT_TRUE(projected->explicit_layout);
    EXPECT_TRUE(projected->fields.empty());
    EXPECT_TRUE(projected->bitfields.empty());
}

/// Retains declared CodeView field offsets and aggregate size for a PDB structure with reduced tail alignment.
TEST(DecompilerServiceTypeProvider, PreservesPdbStructureOffsetsAndDeclaredSize) {
    auto types = std::make_shared<ProjectTypeSnapshot>();
    core::DataTypeDescriptor record;
    record.id = "type.test.pdb_tail_record";
    record.name = "PdbTailRecord";
    record.kind = core::DataTypeKind::structure;
    record.size = 12U;
    record.alignment = 4U;
    record.source_archive = "PDB Universal";
    record.fields = {{"type.test.pdb_tail_record.field.wide", "wide_value", "type.int8", 0U, 8U},
                     {"type.test.pdb_tail_record.field.tail", "tail_value", "type.int4", 8U, 4U}};
    types->by_id.emplace(record.id, record);

    QueryTypeProvider provider{types, {}};
    const auto projected = provider.type_named(record.id);

    ASSERT_TRUE(projected);
    EXPECT_EQ(projected->size, 12U);
    EXPECT_EQ(projected->alignment, 4U);
    EXPECT_TRUE(projected->explicit_layout);
    ASSERT_EQ(projected->fields.size(), 2U);
    EXPECT_EQ(projected->fields[1].offset, 8U);
}

/// Preserves fixed Windows API argument and return contracts for IAT calls without project function snapshots.
TEST(DecompilerServicePrototypeProvider, BuildsFixedWindowsApiPrototypesForImportedCalls) {
    const auto load_string = imported_windows_api_prototype("LoadStringW");
    ASSERT_TRUE(load_string);
    EXPECT_EQ(load_string->return_type, "type.int4");
    ASSERT_EQ(load_string->parameters.size(), 4U);
    EXPECT_EQ(load_string->parameters[3].name, "cchBufferMax");
    EXPECT_EQ(load_string->parameters[3].type_name, "type.int4");

    const auto get_filetime = imported_windows_api_prototype("GetSystemTimeAsFileTime");
    ASSERT_TRUE(get_filetime);
    EXPECT_EQ(get_filetime->return_type, "type.void");
    ASSERT_EQ(get_filetime->parameters.size(), 1U);
    EXPECT_EQ(get_filetime->parameters.front().name, "lpSystemTimeAsFileTime");

    const auto local_alloc = imported_windows_api_prototype("LocalAlloc");
    ASSERT_TRUE(local_alloc);
    EXPECT_EQ(local_alloc->return_type, "type.pdb.primitive.void_pointer");
    ASSERT_EQ(local_alloc->parameters.size(), 2U);
    EXPECT_EQ(local_alloc->parameters[1].name, "uBytes");
    EXPECT_EQ(local_alloc->parameters[1].type_name, "type.uint8");

    const auto virtual_unwind = imported_windows_api_prototype("RtlVirtualUnwind");
    ASSERT_TRUE(virtual_unwind);
    ASSERT_EQ(virtual_unwind->parameters.size(), 8U);
    EXPECT_EQ(virtual_unwind->parameters[7].name, "ContextPointers");

    const auto write_file = imported_windows_api_prototype("WriteFile");
    ASSERT_TRUE(write_file);
    ASSERT_EQ(write_file->parameters.size(), 5U);
    EXPECT_EQ(write_file->parameters[4].name, "lpOverlapped");
    EXPECT_EQ(imported_windows_api_prototype("CloseHandle")->parameters.size(), 1U);
    const auto multi_byte = imported_windows_api_prototype("MultiByteToWideChar");
    ASSERT_TRUE(multi_byte);
    ASSERT_EQ(multi_byte->parameters.size(), 6U);
    EXPECT_EQ(multi_byte->parameters[5].name, "cchWideChar");
    const auto wide_byte = imported_windows_api_prototype("WideCharToMultiByte");
    ASSERT_TRUE(wide_byte);
    ASSERT_EQ(wide_byte->parameters.size(), 8U);
    EXPECT_EQ(wide_byte->parameters[7].name, "lpUsedDefaultChar");
    EXPECT_FALSE(imported_windows_api_prototype("UnknownImport"));
}

/// Keeps import recovery restricted to an unconditional indirect jump through an exact imported IAT slot.
TEST(DecompilerServicePrototypeProvider, IdentifiesOnlyExactImportedIndirectTailJumps) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x140003C8CU;
    constexpr std::uint64_t iat_slot = 0x14000C0D8U;

    core::DecodedInstruction jump;
    jump.address = call_site;
    // Durable listing snapshots can omit both fields even though provider decoding still yields exact BRANCHIND.
    jump.flow.kind = core::FlowKind::none;
    jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                       {core::StorageLocation{"ram", iat_slot, 8U}}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "FlsGetValue";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::DecodedInstruction, 1> instructions{jump};
    const std::array<core::Symbol, 1> imports{import};
    const auto targets = identify_imported_tail_calls(instructions, imports, code_space);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().call_address, call_site);
    ASSERT_TRUE(targets.front().imported_symbol.address);
    EXPECT_EQ(targets.front().imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(targets.front().imported_symbol.name, "FlsGetValue");

    // Real project listings store the full assembly operands in mnemonic, so only the first token identifies JMP.
    auto formatted_jump = jump;
    formatted_jump.mnemonic = "JMP qword ptr [0x14000C0D8]";
    formatted_jump.flow.kind = core::FlowKind::indirect_branch;
    const auto formatted_targets = identify_imported_tail_calls(std::array{formatted_jump}, imports, code_space);
    ASSERT_EQ(formatted_targets.size(), 1U);
    EXPECT_EQ(formatted_targets.front().imported_symbol.name, "FlsGetValue");

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_TRUE(identify_imported_tail_calls(instructions, std::array{non_import}, code_space).empty());

    auto indirect_call = jump;
    indirect_call.mnemonic = "CALL";
    indirect_call.flow.kind = core::FlowKind::indirect_call;
    indirect_call.pcode.front().opcode = core::PcodeOpcode::call_ind;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{indirect_call}, imports, code_space).empty());

    auto conditional_jump = jump;
    conditional_jump.mnemonic = "JNE";
    conditional_jump.flow.kind = core::FlowKind::conditional_branch;
    conditional_jump.pcode.front().opcode = core::PcodeOpcode::cbranch;
    EXPECT_TRUE(identify_imported_tail_calls(std::array{conditional_jump}, imports, code_space).empty());

    auto other_space_jump = jump;
    other_space_jump.pcode.front().inputs.front().space = core::AddressSpaceId{"other"};
    EXPECT_TRUE(identify_imported_tail_calls(std::array{other_space_jump}, imports, code_space).empty());
}

/// Identifies imported BRANCHIND calls inside larger functions without borrowing their enclosing function signature.
TEST(DecompilerServicePrototypeProvider, IdentifiesImportedBranchCallsInMultiInstructionBodies) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x140004F25U;
    constexpr std::uint64_t iat_slot = 0x14000C130U;

    core::Instruction jump;
    jump.key.address = core::Address{code_space, call_site};
    jump.mnemonic = "JMP qword ptr [0x14000C130]";
    jump.flow.kind = core::FlowKind::indirect_branch;
    const std::array<const core::Instruction*, 1> instructions{&jump};

    core::DecodedInstruction decoded_jump;
    decoded_jump.address = call_site;
    decoded_jump.mnemonic = jump.mnemonic;
    decoded_jump.flow.kind = core::FlowKind::indirect_branch;
    decoded_jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                               {core::StorageLocation{code_space, iat_slot, 8U}}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "MultiByteToWideChar";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;
    const std::array<core::Symbol, 1> imports{import};

    // Persisted listings may not retain p-code, so exercise the same explicit decode callback used by the provider.
    const auto decode = [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
        EXPECT_EQ(instruction.key.address.offset, call_site);
        return &decoded_jump;
    };
    const auto targets = identify_imported_branch_calls(instructions, imports, code_space, decode);
    ASSERT_EQ(targets.size(), 1U);
    EXPECT_EQ(targets.front().call_address, call_site);
    EXPECT_EQ(targets.front().imported_symbol.name, "MultiByteToWideChar");

    auto computed_target = decoded_jump;
    computed_target.pcode.front().inputs.front().space = core::AddressSpaceId{"unique"};
    const auto decode_computed_target = [&](const core::Instruction&) { return &computed_target; };
    EXPECT_TRUE(identify_imported_branch_calls(instructions, imports, code_space, decode_computed_target).empty());

    auto conditional_jump = decoded_jump;
    conditional_jump.flow.kind = core::FlowKind::conditional_branch;
    const auto decode_conditional_jump = [&](const core::Instruction&) { return &conditional_jump; };
    EXPECT_TRUE(identify_imported_branch_calls(instructions, imports, code_space, decode_conditional_jump).empty());
}

/// Names a CALLIND only when its pointer is copied from an exact imported slot and honors its persisted no-return edge.
TEST(DecompilerServicePrototypeProvider, IdentifiesImportedIndirectCallsAndNoReturnReferences) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t call_site = 0x14000189AU;
    constexpr std::uint64_t iat_slot = 0x14000C028U;
    const core::StorageLocation target_value{"unique", 0x75000U, 8U};

    core::DecodedInstruction call;
    call.address = call_site;
    call.mnemonic = "CALL";
    call.flow.kind = core::FlowKind::indirect_call;
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, target_value,
                                       {core::StorageLocation{code_space, iat_slot, 8U}}});
    call.pcode.push_back(core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt, {target_value}});

    core::Symbol import;
    import.address = core::Address{code_space, iat_slot};
    import.name = "ExitProcess";
    import.kind = core::SymbolKind::external;
    import.source = core::SymbolSource::import;

    const std::array<core::Symbol, 1> imports{import};
    const auto target = identify_imported_indirect_call(call, imports, code_space);
    ASSERT_TRUE(target);
    EXPECT_EQ(target->call_address, call_site);
    ASSERT_TRUE(target->imported_symbol.address);
    EXPECT_EQ(target->imported_symbol.address->offset, iat_slot);
    EXPECT_EQ(target->imported_symbol.name, "ExitProcess");

    core::Reference no_return_reference;
    no_return_reference.source = core::Address{code_space, call_site};
    no_return_reference.target = core::Address{code_space, iat_slot};
    no_return_reference.kind = core::ReferenceKind::computed_call;
    no_return_reference.flow_override =
        core::FlowOverride{core::Address{code_space, call_site}, "call_return", core::Address{code_space, iat_slot}};
    const std::array<core::Reference, 1> no_return_references{no_return_reference};
    EXPECT_TRUE(imported_call_is_non_returning(no_return_references, call_site, iat_slot, code_space, false,
                                               std::nullopt));

    auto returning_reference = no_return_reference;
    returning_reference.flow_override.reset();
    EXPECT_FALSE(imported_call_is_non_returning(std::array{returning_reference}, call_site, iat_slot, code_space, false,
                                                std::nullopt));
    auto wrong_target_reference = no_return_reference;
    wrong_target_reference.target = core::Address{code_space, iat_slot + 8U};
    EXPECT_FALSE(imported_call_is_non_returning(std::array{wrong_target_reference}, call_site, iat_slot, code_space,
                                                false, std::nullopt));
    EXPECT_TRUE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                               call_site));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, true,
                                                call_site + 1U));
    EXPECT_FALSE(imported_call_is_non_returning(std::span<const core::Reference>{}, call_site, iat_slot, code_space, false,
                                                call_site));

    auto non_import = import;
    non_import.source = core::SymbolSource::analysis;
    EXPECT_FALSE(identify_imported_indirect_call(call, std::array{non_import}, code_space));
    auto register_indirect_call = call;
    register_indirect_call.pcode.front().inputs.front().space = core::AddressSpaceId{"register"};
    EXPECT_FALSE(identify_imported_indirect_call(register_indirect_call, imports, code_space));
}

/// Uses exact function-entry evidence when flow kind is missing while rejecting indirect and unresolved targets.
TEST(DecompilerServiceSymbolProvider, NamesDirectCalleesWithoutAcceptingIndirectOrUnresolvedTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t named_target = 0x140001290U;
    constexpr std::uint64_t unnamed_target = 0x1400012A0U;
    constexpr std::uint64_t unrelated_space_target = 0x1400012B0U;

    core::FunctionSnapshot named_function;
    named_function.key.entry = core::Address{code_space, named_target};
    named_function.name = "invoke_callback";
    named_function.namespace_name = "engine";
    core::FunctionSnapshot unnamed_function;
    unnamed_function.key.entry = core::Address{code_space, unnamed_target};

    std::array<core::Instruction, 6> instructions{};
    instructions[0].flow.kind = core::FlowKind::none;
    instructions[0].flow.target = named_function.key.entry;
    instructions[1].flow.kind = core::FlowKind::conditional_call;
    instructions[1].flow.target = named_function.key.entry;
    instructions[2].flow.kind = core::FlowKind::indirect_call;
    instructions[2].flow.target = named_function.key.entry;
    instructions[3].flow.kind = core::FlowKind::call;
    instructions[3].flow.target = core::Address{core::AddressSpaceId{"other"}, unrelated_space_target};
    instructions[4].flow.kind = core::FlowKind::call;
    instructions[4].flow.target = unnamed_function.key.entry;
    instructions[5].mnemonic = "JMP";
    instructions[5].flow.kind = core::FlowKind::indirect_branch;
    std::array<const core::Instruction*, 6> instruction_pointers{};
    for (std::size_t index = 0; index < instructions.size(); ++index)
        instruction_pointers[index] = std::addressof(instructions[index]);

    std::size_t lookup_count{};
    const auto symbols = direct_callee_symbol_descriptions(
        std::span<const core::Instruction* const>{instruction_pointers}, code_space,
        [&](core::Address target) -> std::optional<core::FunctionSnapshot> {
            ++lookup_count;
            if (target.offset == named_target)
                return named_function;
            if (target.offset == unnamed_target)
                return unnamed_function;
            return std::nullopt;
        },
        [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
        [](core::Address) -> std::optional<recode::decompiler::SymbolDescription> { return std::nullopt; });

    // The same callee can be reached by several instructions; query its indexed function row once.
    EXPECT_EQ(lookup_count, 2U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, named_target);
    EXPECT_EQ(symbols.front().name, "invoke_callback");
    EXPECT_EQ(symbols.front().namespace_name, "engine");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Loads target bodies only for control-flow edges; direct-call ABI data comes from symbol/prototype providers.
TEST(DecompilerServiceFunctionProvider, DiscoversControlFlowBodiesWithoutLoadingDirectCalleeBodies) {
    core::Instruction instruction;
    instruction.flow.target = core::Address{core::AddressSpaceId{"ram"}, 0x140001290U};

    instruction.flow.kind = core::FlowKind::call;
    instruction.mnemonic = "CALL";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::conditional_call;
    instruction.mnemonic = "CALLCC";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::none;
    instruction.mnemonic = "CALL qword ptr [rax]";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::branch;
    instruction.mnemonic = "JMP";
    EXPECT_TRUE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::conditional_branch;
    instruction.mnemonic = "JZ";
    EXPECT_TRUE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::indirect_branch;
    instruction.mnemonic = "JMP qword ptr [rax]";
    EXPECT_TRUE(is_function_body_transfer_candidate(instruction));

    instruction.flow.kind = core::FlowKind::indirect_call;
    instruction.mnemonic = "CALL qword ptr [rax]";
    EXPECT_FALSE(is_function_body_transfer_candidate(instruction));
}

/// Recovers a direct call symbol from Sleigh P-code when the persisted listing flow omitted its target.
TEST(DecompilerServiceSymbolProvider, NamesDirectCalleesFromDecodedCallPcodeWhenListingTargetIsMissing) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t instruction_address = 0x140001C98U;
    constexpr std::uint64_t named_target = 0x140001290U;

    core::FunctionSnapshot named_function;
    named_function.key.entry = core::Address{code_space, named_target};
    named_function.name = "invoke_callback";

    core::Instruction call_instruction;
    call_instruction.key.address = core::Address{code_space, instruction_address};
    call_instruction.mnemonic = "CALL";
    call_instruction.flow.kind = core::FlowKind::none;
    std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(call_instruction)};

    core::DecodedInstruction decoded_call;
    decoded_call.address = instruction_address;
    decoded_call.mnemonic = "CALL";
    decoded_call.pcode.push_back(core::PcodeOp{
        core::PcodeOpcode::call, std::nullopt, {core::StorageLocation{"const", named_target, 8U}}});

    std::size_t decoded_instruction_count{};
    const auto symbols = direct_callee_symbol_descriptions(
        std::span<const core::Instruction* const>{instruction_pointers}, code_space,
        [&](core::Address target) -> std::optional<core::FunctionSnapshot> {
            return target == named_function.key.entry ? std::optional{named_function} : std::nullopt;
        },
        [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
            ++decoded_instruction_count;
            return instruction.key.address.offset == instruction_address ? std::addressof(decoded_call) : nullptr;
        },
        [](core::Address) -> std::optional<recode::decompiler::SymbolDescription> { return std::nullopt; });

    EXPECT_EQ(decoded_instruction_count, 1U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, named_target);
    EXPECT_EQ(symbols.front().name, "invoke_callback");
}

/// Names a direct tail transfer from the pinned symbol snapshot when its target has no named function row.
TEST(DecompilerServiceSymbolProvider, NamesDirectTargetsFromExactProjectFunctionSymbols) {
    const core::AddressSpaceId code_space{"ram"};
    const core::AddressSpaceId foreign_space{"other"};
    constexpr std::uint64_t dispatcher_entry = 0x14000B3E0U;
    core::Instruction tail_jump;
    tail_jump.key.address = core::Address{code_space, 0x140003C7CU};
    tail_jump.mnemonic = "JMP";
    tail_jump.flow.kind = core::FlowKind::branch;
    tail_jump.flow.target = core::Address{code_space, dispatcher_entry};
    const std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(tail_jump)};
    core::Symbol dispatcher;
    dispatcher.address = core::Address{code_space, dispatcher_entry};
    dispatcher.name = "_guard_dispatch_icall";
    dispatcher.kind = core::SymbolKind::function;
    dispatcher.primary = true;
    core::Symbol foreign_dispatcher = dispatcher;
    foreign_dispatcher.address = core::Address{foreign_space, dispatcher_entry};
    core::Symbol data_alias = dispatcher;
    data_alias.kind = core::SymbolKind::data;
    const std::array project_symbols{dispatcher, foreign_dispatcher, data_alias};

    const auto symbols = direct_callee_symbol_descriptions(
        instruction_pointers, code_space,
        [](core::Address) -> std::optional<core::FunctionSnapshot> { return std::nullopt; },
        [](const core::Instruction&) -> const core::DecodedInstruction* { return nullptr; },
        [&](core::Address target) { return project_function_symbol_description(project_symbols, target); });

    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, dispatcher_entry);
    EXPECT_EQ(symbols.front().name, "_guard_dispatch_icall");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Recovers a direct JMP target from Sleigh BRANCH p-code and durable identity when listing flow is incomplete.
TEST(DecompilerServiceSymbolProvider, NamesDirectTailTargetsFromRawFunctionIdentity) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t dispatcher_entry = 0x14000B3E0U;
    core::FunctionSnapshot raw_dispatcher;
    raw_dispatcher.key.entry = core::Address{code_space, dispatcher_entry};
    raw_dispatcher.name = "_guard_dispatch_icall";
    core::Instruction tail_jump;
    tail_jump.key.address = core::Address{code_space, 0x140003C7CU};
    tail_jump.mnemonic = "JMP";
    tail_jump.flow.kind = core::FlowKind::branch;
    const std::array<const core::Instruction*, 1> instruction_pointers{std::addressof(tail_jump)};
    core::DecodedInstruction decoded_jump;
    decoded_jump.address = tail_jump.key.address.offset;
    decoded_jump.mnemonic = "JMP";
    decoded_jump.pcode.push_back(
        core::PcodeOp{core::PcodeOpcode::branch, std::nullopt,
                      {core::StorageLocation{code_space.name(), dispatcher_entry, 8U}}});
    std::size_t decode_count{};

    const auto symbols = direct_callee_symbol_descriptions(
        instruction_pointers, code_space,
        [](core::Address) -> std::optional<core::FunctionSnapshot> { return std::nullopt; },
        [&](const core::Instruction& instruction) -> const core::DecodedInstruction* {
            ++decode_count;
            return instruction.key.address == tail_jump.key.address ? std::addressof(decoded_jump) : nullptr;
        },
        [&](core::Address target) {
            return project_function_identity_symbol_description(std::optional{raw_dispatcher}, target);
        });

    EXPECT_EQ(decode_count, 1U);
    ASSERT_EQ(symbols.size(), 1U);
    EXPECT_EQ(symbols.front().address, dispatcher_entry);
    EXPECT_EQ(symbols.front().name, "_guard_dispatch_icall");
    EXPECT_EQ(symbols.front().space, "ram");
    EXPECT_EQ(symbols.front().kind, recode::decompiler::SymbolKind::function);
}

/// Keeps conditional jumps out of call-return rewriting even when a conditional target is another function entry.
TEST(DecompilerServiceFlowProvider, RewritesOnlyUnconditionalDirectBranchesAsTailCalls) {
    EXPECT_TRUE(can_apply_direct_tail_call_override(core::FlowKind::branch));

    // A conditional target may coincide with a known function, but the fallthrough path means it remains Jcc.
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::conditional_branch));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::conditional_call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::indirect_branch));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::indirect_call));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::return_op));
    EXPECT_FALSE(can_apply_direct_tail_call_override(core::FlowKind::none));
}

/// Restricts the CFG dispatcher call conversion to the named no-op target and an indirect unconditional JMP.
TEST(DecompilerServiceFlowProvider, RecognizesOnlyExactGuardDispatchNoopTransfers) {
    core::FunctionSnapshot target;
    target.name = "_guard_dispatch_icall_nop";
    core::Instruction transfer;
    transfer.mnemonic = "JMP qword ptr [0x14000C1E8]";
    transfer.flow.kind = core::FlowKind::indirect_branch;

    EXPECT_TRUE(is_guard_dispatch_noop_transfer(transfer, target));

    target.name = "guard_dispatch_lookalike";
    EXPECT_FALSE(is_guard_dispatch_noop_transfer(transfer, target));
    target.name = "_guard_dispatch_icall_nop";
    transfer.flow.kind = core::FlowKind::branch;
    EXPECT_FALSE(is_guard_dispatch_noop_transfer(transfer, target));
    transfer.flow.kind = core::FlowKind::indirect_branch;
    transfer.mnemonic = "CALL qword ptr [0x14000C1E8]";
    EXPECT_FALSE(is_guard_dispatch_noop_transfer(transfer, target));
}

/// Allows CALL_RETURN only when every exact computed-jump edge names a compatible returning function outside the root.
TEST(DecompilerServiceFlowProvider, RequiresCompleteCompatibleIndirectTailTargets) {
    const core::AddressSpaceId code_space{"ram"};
    constexpr std::uint64_t root_entry = 0x140001290U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const std::array<std::uint64_t, 3> target_addresses{0x1400010E0U, 0x1400010F0U, 0x140001100U};

    core::FunctionSnapshot root;
    root.key.entry = core::Address{code_space, root_entry};
    root.body.add(core::AddressRange{core::Address{code_space, root_entry},
                                     core::Address{code_space, branch_address}});
    root.signature = core::FunctionSignature{};
    root.signature->return_type = core::DataTypeId{"type.test.uint"};

    core::Instruction branch;
    branch.key.address = core::Address{code_space, branch_address};
    branch.mnemonic = "JMP RAX";
    branch.flow.kind = core::FlowKind::indirect_branch;

    std::vector<core::Reference> references;
    std::vector<core::FunctionSnapshot> target_functions;
    for (const std::uint64_t target_address : target_addresses) {
        core::Reference reference;
        reference.source = branch.key.address;
        reference.target = core::Address{code_space, target_address};
        reference.kind = core::ReferenceKind::computed_jump;
        references.push_back(std::move(reference));

        core::FunctionSnapshot target;
        target.key.entry = core::Address{code_space, target_address};
        target.body.add(core::AddressRange{target.key.entry,
                                           core::Address{code_space, target_address + 2U}});
        target.signature = core::FunctionSignature{};
        target.signature->return_type = root.signature->return_type;
        target_functions.push_back(std::move(target));
    }

    EXPECT_TRUE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // An analyzer that missed any destination must not turn only a subset into a call-return edge.
    target_functions.pop_back();
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));
    target_functions.push_back(core::FunctionSnapshot{});
    target_functions.back().key.entry = core::Address{code_space, target_addresses.back()};
    target_functions.back().body.add(core::AddressRange{target_functions.back().key.entry,
                                                        core::Address{code_space, target_addresses.back() + 2U}});
    target_functions.back().signature = core::FunctionSignature{};
    target_functions.back().signature->return_type = core::DataTypeId{"type.test.pointer"};
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, references, target_functions, code_space));

    // A branch that remains inside its function is a local switch edge, not a tail transfer.
    auto local_branch_references = references;
    local_branch_references.front().target = root.key.entry;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, branch, local_branch_references, target_functions,
                                                      code_space));

    auto non_returning_root = root;
    non_returning_root.no_return = true;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(non_returning_root, branch, references, target_functions,
                                                      code_space));
    auto non_indirect_branch = branch;
    non_indirect_branch.flow.kind = core::FlowKind::branch;
    EXPECT_FALSE(has_compatible_indirect_tail_targets(root, non_indirect_branch, references, target_functions,
                                                      code_space));
}

/// Recovers an exact bounded function-pointer table only when its mask and loaded pointer reach one indirect jump.
TEST(DecompilerServiceFlowProvider, IdentifiesMaskedIndexedFunctionPointerTables) {
    constexpr std::uint64_t table_base = 0x140013A00U;
    constexpr std::uint64_t branch_address = 0x1400012A2U;
    const core::StorageLocation table_base_register{"register", 0x08U, 8U};
    const core::StorageLocation selector_register{"register", 0x00U, 4U};
    const core::StorageLocation scaled_selector{"unique", 0x100U, 8U};
    const core::StorageLocation indexed_address{"unique", 0x108U, 8U};
    const core::StorageLocation loaded_target{"unique", 0x110U, 8U};

    core::DecodedInstruction table_base_instruction;
    table_base_instruction.address = 0x140001292U;
    table_base_instruction.mnemonic = "LEA";
    table_base_instruction.assembly = "LEA RCX,[callback_table]";
    table_base_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy, table_base_register,
                                                         {core::StorageLocation{"const", table_base, 8U}}});

    core::DecodedInstruction selector_mask_instruction;
    selector_mask_instruction.address = 0x140001299U;
    selector_mask_instruction.mnemonic = "AND EAX,0x3";
    selector_mask_instruction.pcode.push_back(core::PcodeOp{
        core::PcodeOpcode::int_and, selector_register,
        {selector_register, core::StorageLocation{"const", 3U, 4U}}});

    core::DecodedInstruction indexed_load_instruction;
    indexed_load_instruction.address = 0x14000129CU;
    indexed_load_instruction.mnemonic = "MOV RAX,[RCX+RAX*8]";
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_mult, scaled_selector,
                                                           {selector_register, core::StorageLocation{"const", 8U, 8U}}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::int_add, indexed_address,
                                                           {table_base_register, scaled_selector}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::load, loaded_target, {indexed_address},
                                                           core::AddressSpaceId{"ram"}});
    indexed_load_instruction.pcode.push_back(core::PcodeOp{core::PcodeOpcode::copy,
                                                           core::StorageLocation{"register", 0x00U, 8U},
                                                           {loaded_target}});

    core::DecodedInstruction indirect_jump;
    indirect_jump.address = branch_address;
    indirect_jump.mnemonic = "JMP RAX";
    indirect_jump.pcode.push_back(core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt,
                                                {core::StorageLocation{"register", 0x00U, 8U}}});

    const std::array instructions{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                  indirect_jump};
    const auto table = identify_indexed_function_pointer_table(instructions);

    ASSERT_TRUE(table);
    EXPECT_EQ(table->base_address, table_base);
    EXPECT_EQ(table->entry_count, 4U);
    EXPECT_EQ(table->branch_address, branch_address);
    EXPECT_EQ(table->branch_mnemonic, "JMP RAX");

    auto unrelated_mask = selector_mask_instruction;
    unrelated_mask.pcode.front().output = core::StorageLocation{"register", 0x20U, 4U};
    const std::array missing_selector_dependency{table_base_instruction, unrelated_mask, indexed_load_instruction,
                                                 indirect_jump};
    EXPECT_FALSE(identify_indexed_function_pointer_table(missing_selector_dependency));

    // Stored low-p-code snapshots can omit flow metadata, but an ordinary BRANCH is still not an indirect jump.
    auto ordinary_branch = indirect_jump;
    ordinary_branch.pcode.front().opcode = core::PcodeOpcode::branch;
    const std::array direct_branch{table_base_instruction, selector_mask_instruction, indexed_load_instruction,
                                   ordinary_branch};
    EXPECT_FALSE(identify_indexed_function_pointer_table(direct_branch));
}

/// Keeps statically addressed indirect-branch operands dynamic so read-only folding cannot turn pointer cells into constants.
TEST(DecompilerServiceMemoryProvider, IdentifiesIndirectBranchStorageSlots) {
    const core::AddressSpaceId code_space{"ram"};
    core::Instruction first_jump;
    first_jump.flow.kind = core::FlowKind::indirect_branch;
    first_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction duplicate_jump;
    duplicate_jump.flow.kind = core::FlowKind::indirect_branch;
    duplicate_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C170U, 8U};
    core::Instruction repeated_jump;
    repeated_jump.flow.kind = core::FlowKind::indirect_branch;
    repeated_jump.flow.indirect_target = core::StorageLocation{"ram", 0x14000C1E8U, 8U};
    core::Instruction direct_branch;
    direct_branch.flow.kind = core::FlowKind::branch;
    direct_branch.flow.indirect_target = core::StorageLocation{"ram", 0x14000C100U, 8U};
    core::Instruction register_jump;
    register_jump.flow.kind = core::FlowKind::indirect_branch;
    register_jump.flow.indirect_target = core::StorageLocation{"register", 0x80U, 8U};
    core::Instruction unresolved_jump;
    unresolved_jump.flow.kind = core::FlowKind::indirect_branch;
    core::Instruction pcode_only_jump;
    pcode_only_jump.pcode.operations.push_back(core::PcodeOp{
        core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1A0U, 8U}}});
    core::Instruction persisted_jump;
    persisted_jump.flow.kind = core::FlowKind::indirect_branch;
    core::DecodedInstruction decoded_jump;
    decoded_jump.flow.kind = core::FlowKind::indirect_branch;
    decoded_jump.flow.target = core::StorageLocation{"ram", 0x14000C1B0U, 8U};
    decoded_jump.pcode.push_back(
        core::PcodeOp{core::PcodeOpcode::branch_ind, std::nullopt, {core::StorageLocation{"ram", 0x14000C1B0U, 8U}}});
    const auto redecoded_jump = core::materialize_decoded_instruction(
        decoded_jump, core::Address{code_space, 0x140008A4FU});

    const std::array instructions{first_jump, duplicate_jump, repeated_jump, direct_branch, register_jump,
                                  unresolved_jump, pcode_only_jump, persisted_jump, redecoded_jump};
    EXPECT_EQ(identify_indirect_branch_storage_slots(instructions, code_space),
              (std::vector<std::uint64_t>{0x14000C170U, 0x14000C1A0U, 0x14000C1B0U, 0x14000C1E8U}));
}

} // namespace recode::services::decompiler::tests
