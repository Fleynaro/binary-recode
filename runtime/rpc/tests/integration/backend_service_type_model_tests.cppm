// Module purpose: Covers data-type CRUD, layout validation, bit fields, and generated ABI compilation.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.type_model_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.observability.telemetry;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
namespace telemetry = recode::observability::telemetry;

/// Verifies catalog reads honor the bounded stable-ID pagination contract.
TEST_F(BackendServiceIntegrationTest, TypeCatalogReadsBoundedPages) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const auto started_at = std::chrono::steady_clock::now();
    const auto first = service().handle("types/get", object({{"offset", std::int64_t{0}}, {"limit", std::int64_t{2}}}));
    const auto elapsed = std::chrono::steady_clock::now() - started_at;
    ASSERT_LE(first.array().size(), 2U);
    EXPECT_LT(elapsed, std::chrono::seconds{3}) << "A two-type catalog page must stay within the RPC latency limit";
    ASSERT_FALSE(first.array().empty());
    const auto selected_type_id = first.array().front().at("id").string();
    const auto expected_last_modified = first.array().front().at("lastModified").integer();
    JsonValue selected_detail;
    std::size_t detail_timestamp_batch_count{};
    std::size_t detail_untyped_timestamp_query_count{};
    {
        telemetry::SpanCaptureScope captured_detail;
        selected_detail = service().handle("type/get", object({{"typeId", selected_type_id}}));
        detail_timestamp_batch_count = std::ranges::count_if(captured_detail.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.last_modified_at_batch" &&
                   std::ranges::any_of(span.attributes, [](const auto& attribute) {
                       return attribute.key == "recode.storage.sqlite.aggregate_kind" &&
                              std::holds_alternative<std::string>(attribute.value) &&
                              std::get<std::string>(attribute.value) == "type";
                   });
        });
        detail_untyped_timestamp_query_count = std::ranges::count_if(captured_detail.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.last_modified_at";
        });
    }
    EXPECT_EQ(selected_detail.at("lastModified").integer(), expected_last_modified);
    EXPECT_EQ(detail_timestamp_batch_count, 1U);
    EXPECT_EQ(detail_untyped_timestamp_query_count, 0U)
        << "Type detail must use the aggregate-kind index instead of scanning all event history by identity";
    if (first.array().size() == 2U) {
        EXPECT_LT(first.array()[0].at("id").string(), first.array()[1].at("id").string());
        const auto second = service().handle(
            "types/get", object({{"offset", std::int64_t{2}}, {"limit", std::int64_t{2}}}));
        ASSERT_LE(second.array().size(), 2U);
        if (!second.array().empty())
            EXPECT_GT(second.array().front().at("id").string(), first.array().back().at("id").string());
    }
    expect_rpc_error(
        [&] { return service().handle("types/get", object({{"limit", std::int64_t{65}}})); },
        -32602, "limit");
}

/// Verifies assigning a type to a shared generated-source file returns a bounded mutation contract.
TEST_F(BackendServiceIntegrationTest, TypeLocationMutationKeepsTheResponseBounded) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    constexpr std::string_view type_id{"type.rpc.location-response"};
    constexpr std::string_view original_path{"types/rpc-location-response.h"};
    // Attach the RPC stage to any unexpected dispatcher exception so the regression shows its failing mutation.
    const auto invoke = [&](std::string_view stage, std::string_view method, const JsonValue& params) {
        try {
            return service().handle(method, params);
        } catch (const std::exception& exception) {
            ADD_FAILURE() << stage << " threw: " << exception.what();
            throw;
        }
    };
    SCOPED_TRACE("type/create");
    const auto created = invoke("type/create", "type/create",
                                object({{"type", object({{"id", std::string{type_id}},
                                                  {"name", "RpcLocationResponse"},
                                                  {"kind", "struct"},
                                                  {"size", std::int64_t{8}},
                                                  {"alignment", std::int64_t{8}},
                                                  {"fields", JsonValue::Array{}}})}}));
    ASSERT_TRUE(created.at("type").at("sourceFile").is_null());

    const auto assigned = invoke("source/entity/location/set initial", "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", std::string{type_id}}, {"role", "declaration"},
                {"relativePath", std::string{original_path}}}));
    EXPECT_EQ(assigned.at("entityId").string(), std::string{type_id});
    EXPECT_EQ(assigned.find("type"), nullptr);
    EXPECT_EQ(assigned.find("sourceFile"), nullptr);
    EXPECT_LT(assigned.stringify().size(), 4U * 1024U)
        << "The location mutation result contains paths and revision only, not a project-wide type list";
    SCOPED_TRACE("type/get after assignment");
    EXPECT_EQ(invoke("type/get after assignment", "type/get", object({{"typeId", std::string{type_id}}}))
                  .at("sourceFile").at("relativePath").string(),
              std::string{original_path});
    SCOPED_TRACE("type/delete cleanup");
    EXPECT_EQ(invoke("type/delete cleanup", "type/delete", object({{"typeId", std::string{type_id}}}))
                  .at("entityId").string(),
              std::string{type_id});
}

/// Verifies a type rename reserves its one generated header before mutation work can race queued regeneration.
TEST_F(BackendServiceIntegrationTest, TypeRenameReservesItsHeaderBeforePublishing) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    constexpr std::string_view type_id{"type.rpc.rename-path-reservation"};
    constexpr std::string_view relative_path{"types/rpc-rename-path-reservation.h"};
    static_cast<void>(service().handle(
        "type/create",
        object({{"type", object({{"id", std::string{type_id}},
                                 {"name", "RpcRenamePathReservation"},
                                 {"kind", "struct"},
                                 {"size", std::int64_t{8}},
                                 {"alignment", std::int64_t{8}},
                                 {"fields", JsonValue::Array{}}})}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", std::string{type_id}}, {"role", "declaration"},
                {"relativePath", std::string{relative_path}}})));
    const auto selected_file = service().handle("source/file/get", object({{"relativePath", std::string{relative_path}}}));
    ASSERT_FALSE(selected_file.at("fileId").string().empty());

    telemetry::SpanCaptureScope captured_rename;
    const auto rename_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                              std::chrono::system_clock::now().time_since_epoch())
                                              .count();
    const auto started_at = std::chrono::steady_clock::now();
    const auto renamed = service().handle(
        "source/renameSymbol",
        object({{"symbolId", std::string{type_id}}, {"newName", "RpcRenamePathReservationUpdated"}}));
    const auto elapsed = std::chrono::steady_clock::now() - started_at;
    EXPECT_LT(elapsed, std::chrono::seconds{3}) << "A one-header type rename must stay within the RPC latency budget";
    EXPECT_EQ(renamed.at("entityId").string(), std::string{type_id});
    EXPECT_TRUE(renamed.at("changedFiles").array().empty())
        << "Type edits queue publication and return before materialization";
    ASSERT_EQ(renamed.at("invalidatedFiles").array().size(), 1U);
    EXPECT_EQ(renamed.at("invalidatedFiles").array().front().string(), std::string{relative_path});
    static_cast<void>(wait_for_source_file_regeneration(
        service(), selected_file.at("fileId").string(), rename_requested_unix_ms));

    const auto reservation = std::ranges::find_if(captured_rename.spans(), [](const auto& span) {
        return span.name == "source.mutation.header_path_reservation";
    });
    ASSERT_NE(reservation, captured_rename.spans().end());
    const auto reserved_path = std::ranges::find_if(reservation->attributes, [](const auto& attribute) {
        return attribute.key == "recode.source.file.relative_path";
    });
    ASSERT_NE(reserved_path, reservation->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::string>(reserved_path->value));
    EXPECT_EQ(std::get<std::string>(reserved_path->value), std::string{relative_path});

    const auto restored = service().handle(
        "source/renameSymbol", object({{"symbolId", std::string{type_id}}, {"newName", "RpcRenamePathReservation"}}));
    EXPECT_EQ(restored.at("entityId").string(), std::string{type_id});
    EXPECT_EQ(service().handle("type/delete", object({{"typeId", std::string{type_id}}})).at("entityId").string(),
              std::string{type_id});
}

/// Verifies an existing field can be edited when its referenced type omits size but its layout remains known.
TEST_F(BackendServiceIntegrationTest, ExistingFieldKeepsStorageSizeWhenReferencedTypeSizeIsUnknown) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    const std::string pointer_id{"type.rpc.unknown_storage.pointer"};
    const std::string structure_id{"type.rpc.unknown_storage.structure"};
    const std::string field_id{"field.rpc.unknown_storage.member"};
    const auto pointer_created = service().handle(
        "type/create", object({{"type", object({{"id", pointer_id},
                                                 {"name", "UnknownStoragePointer"},
                                                 {"kind", "pointer"},
                                                 {"size", std::int64_t{8}},
                                                 {"alignment", std::int64_t{8}},
                                                 {"targetTypeId", "type.uint32"}})}}));
    ASSERT_NE(pointer_created.find("type"), nullptr);

    const auto field = object({{"id", field_id},
                               {"name", "member"},
                               {"typeId", pointer_id},
                               {"offset", std::int64_t{0}},
                               {"length", std::int64_t{8}},
                               {"ordinal", std::int64_t{0}}});
    const auto structure = object({{"id", structure_id},
                                   {"name", "UnknownStorage"},
                                   {"kind", "struct"},
                                   {"size", std::int64_t{8}},
                                   {"alignment", std::int64_t{8}},
                                   {"fields", JsonValue{JsonValue::Array{field}}}});
    const auto structure_created = service().handle("type/create", object({{"type", structure}}));
    ASSERT_NE(structure_created.find("type"), nullptr);

    const auto unknown_size = service().handle(
        "type/update", object({{"typeId", pointer_id},
                                {"expectedRevision", pointer_created.at("type").at("revision")},
                                {"size", std::int64_t{0}}}));
    ASSERT_NE(unknown_size.find("type"), nullptr);
    EXPECT_EQ(unknown_size.at("type").at("size").integer(), 0);

    const auto current_structure = service().handle("type/get", object({{"typeId", structure_id}}));
    const auto renamed_field = object({{"id", field_id},
                                       {"name", "renamed_member"},
                                       {"typeId", pointer_id},
                                       {"offset", std::int64_t{0}},
                                       {"length", std::int64_t{8}},
                                       {"ordinal", std::int64_t{0}}});
    const auto updated = service().handle(
        "type/update", object({{"typeId", structure_id},
                                {"expectedRevision", current_structure.at("revision")},
                                {"name", "UnknownStorage"},
                                {"kind", "struct"},
                                {"size", std::int64_t{8}},
                                {"alignment", std::int64_t{8}},
                                {"fields", JsonValue{JsonValue::Array{renamed_field}}}}));
    ASSERT_NE(updated.find("type"), nullptr);
    ASSERT_EQ(updated.at("type").at("fields").array().size(), 1U);
    EXPECT_EQ(updated.at("type").at("fields").array().front().at("name").string(), "renamed_member");
    EXPECT_EQ(updated.at("type").at("fields").array().front().at("length").integer(), 8);
}

/// Verifies all editable type families, complete details, stale revisions, impact, and deletion dependencies.
TEST_F(BackendServiceIntegrationTest, DataTypeFamiliesCrudAndImpact) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    auto struct_descriptor = structure_descriptor("type.rpc.struct", "RpcStruct");
    struct_descriptor.object()["name"] = "Rpc<Struct>";
    const auto struct_create = service().handle("type/create", object({{"type", std::move(struct_descriptor)}}));
    EXPECT_EQ(struct_create.at("entityId").string(), "type.rpc.struct");
    EXPECT_EQ(struct_create.at("type").at("name").string(), "Rpc_Struct");
    EXPECT_EQ(struct_create.stringify().find("Rpc<Struct>"), std::string::npos)
        << "The original spelling is retained in event provenance, not returned by ordinary type RPCs";
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", "type.rpc.struct"}, {"role", "declaration"},
                {"relativePath", "types/rpc-struct.h"}})));
    const auto struct_detail = service().handle("type/get", object({{"typeId", "type.rpc.struct"}}));
    EXPECT_EQ(struct_detail.at("name").string(), "Rpc_Struct");
    EXPECT_EQ(struct_detail.at("fields").array().size(), 2U);
    EXPECT_EQ(struct_detail.at("fields").array().front().at("typeName").string(), "uint32_t");
    // Opening one type resolves its generic source file without loading the project file catalog.
    EXPECT_EQ(struct_detail.at("sourceFile").at("fileId").string(), "generated-source:types/rpc-struct.h");
    EXPECT_EQ(struct_detail.at("sourceFile").at("relativePath").string(), "types/rpc-struct.h");

    const auto enum_create = service().handle(
        "type/create", object({{"type", enum_descriptor("type.rpc.enum", "RpcMode")}}));
    EXPECT_EQ(enum_create.at("type").at("enumValues").array().size(), 2U);
    const auto typedef_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.typedef"},
                                                                 {"name", "RpcAlias"},
                                                                 {"kind", "typedef"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"targetTypeId", "type.uint32"}})}}));
    EXPECT_EQ(typedef_create.at("type").at("targetTypeId").string(), "type.uint32");
    const auto signature_create = service().handle(
        "type/create", object({{"type", signature_descriptor("type.rpc.signature", "RpcCallback")}}));
    EXPECT_EQ(signature_create.at("type").at("functionSignature").at("parameters").array().size(), 1U);

    const auto pointer_create =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.pointer"},
                                                                 {"name", "RpcStructPtr"},
                                                                 {"kind", "pointer"},
                                                                 {"size", std::int64_t{8}},
                                                                 {"alignment", std::int64_t{8}},
                                                                 {"targetTypeId", "type.rpc.struct"}})}}));
    EXPECT_EQ(pointer_create.at("type").at("targetTypeId").string(), "type.rpc.struct");
    const auto array_descriptor = object({{"id", "type.rpc.array"},
                                          {"name", "RpcStructArray"},
                                          {"kind", "array"},
                                          {"size", std::int64_t{16}},
                                          {"alignment", std::int64_t{4}},
                                          {"elementTypeId", "type.uint32"},
                                          {"elementCount", std::int64_t{4}}});
    const auto array_create = service().handle("type/create", object({{"type", array_descriptor}}));
    EXPECT_EQ(array_create.at("type").at("elementCount").integer(), 4);
    const auto overlay_field = object({{"id", "field.rpc.overlay"},
                                      {"name", "value"},
                                      {"typeId", "type.uint32"},
                                      {"offset", std::int64_t{0}},
                                      {"length", std::int64_t{4}}});
    const auto overlay_descriptor = object({{"id", "type.rpc.overlay"},
                                            {"name", "RpcOverlay"},
                                            {"kind", "struct"},
                                            {"size", std::int64_t{4}},
                                            {"alignment", std::int64_t{4}},
                                            {"fields", JsonValue{JsonValue::Array{overlay_field}}}});
    const auto overlay_create = service().handle("type/create", object({{"type", overlay_descriptor}}));
    EXPECT_EQ(overlay_create.at("type").at("kind").string(), "struct");

    const auto old_revision = struct_detail.at("revision").integer();
    expect_rpc_error(
        [&] {
            return service().handle("type/update",
                                    object({{"typeId", "type.rpc.struct"}, {"expectedRevision", old_revision + 1}}));
        },
        -32602, "Stale data type revision");
    const auto updated = service().handle(
        "type/update", object({{"typeId", "type.rpc.struct"},
                               {"expectedRevision", old_revision},
                               {"type", object({{"name", "RpcStructRenamed"}, {"comment", "Updated structure"}})}}));
    EXPECT_EQ(updated.at("type").at("name").string(), "RpcStructRenamed");
    const auto impact = service().handle("type/impact", object({{"typeId", "type.rpc.struct"}}));
    EXPECT_NE(std::ranges::find(impact.at("affectedTypeIds").array(), "type.rpc.pointer",
                                [](const auto& value) { return value.string(); }),
              impact.at("affectedTypeIds").array().end());

    JsonValue types{JsonValue::Array{}};
    std::size_t type_timestamp_batch_count{};
    std::size_t type_snapshot_count{};
    std::size_t individual_type_event_read_count{};
    {
        telemetry::SpanCaptureScope captured_spans;
        types = service().handle("types/get", object({}));
        type_timestamp_batch_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_entity_query.last_modified_at_batch";
        });
        type_snapshot_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "storage.sqlite_projection.query_snapshot";
        });
        individual_type_event_read_count = std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
            return span.name == "event_store.read_event";
        });
        EXPECT_EQ(captured_spans.truncated_span_count(), 0U);
    }
    EXPECT_FALSE(types.array().empty());
    EXPECT_EQ(type_timestamp_batch_count,
              (types.array().size() + core::contracts::maximum_entity_last_modified_batch_size - 1U) /
                  core::contracts::maximum_entity_last_modified_batch_size);
    EXPECT_EQ(type_snapshot_count, 1U);
    EXPECT_EQ(individual_type_event_read_count, 0U);
    // Earlier scenarios in the shared RPC fixture may import more than one page of PDB types. Query the known ID
    // directly instead of assuming this user-created type remains inside the first stable-order page.
    const auto updated_struct_summary = service().handle(
        "types/get", object({{"typeIds", JsonValue{JsonValue::Array{JsonValue{"type.rpc.struct"}}}}}));
    ASSERT_EQ(updated_struct_summary.array().size(), 1U);
    EXPECT_EQ(updated_struct_summary.array().front().at("name").string(), "RpcStructRenamed");
    expect_rpc_error([&] { return service().handle("type/delete", object({{"typeId", "type.rpc.struct"}})); }, -32602,
                     "dependents");
    const auto orphan = service().handle("type/create", object({{"type", object({{"id", "type.rpc.orphan"},
                                                                                 {"name", "RpcOrphan"},
                                                                                 {"kind", "struct"},
                                                                                 {"size", std::int64_t{1}},
                                                                                 {"alignment", std::int64_t{1}}})}}));
    EXPECT_EQ(service().handle("type/delete", object({{"typeId", orphan.at("entityId")}})).at("entityId").string(),
              orphan.at("entityId").string());
    expect_rpc_error([&] { return service().handle("type/get", object({{"typeId", "type.rpc.orphan"}})); }, -32602,
                     "Unknown data type");
}

/// Verifies contradictory field storage and enum representations fail while overlapping structure layouts are accepted.
TEST_F(BackendServiceIntegrationTest, TypeMutationRejectsContradictoryLayoutsAndDerivesFieldStorage) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Creates a uniquely identified test type through the same descriptor path used by the editor.
    const auto create_type = [this](JsonValue type, std::string path) {
        auto created = service().handle("type/create", object({{"type", std::move(type)}}));
        static_cast<void>(service().handle(
            "source/entity/location/set",
            object({{"entityKind", "type"}, {"entityId", created.at("entityId")}, {"role", "declaration"},
                    {"relativePath", std::move(path)}})));
        return created;
    };
    const auto normalized =
        create_type(object({{"id", "type.rpc.layout-normalized"},
                            {"name", "RpcLayoutNormalized"},
                            {"kind", "struct"},
                            {"size", std::int64_t{8}},
                            {"alignment", std::int64_t{4}},
                            {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.layout-normalized.value"},
                                                                          {"name", "value"},
                                                                          {"typeId", "type.uint32"},
                                                                          {"offset", std::int64_t{4}},
                                                                          {"length", std::int64_t{1}}})}}}}),
                    "types/rpc-layout-normalized.h");
    const auto normalized_detail = service().handle("type/get", object({{"typeId", normalized.at("entityId")}}));
    EXPECT_EQ(normalized_detail.at("computedSize").integer(), 8);
    ASSERT_EQ(normalized_detail.at("fields").array().size(), 1U);
    EXPECT_EQ(normalized_detail.at("fields").array().front().at("length").integer(), 4);

    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.self-by-value"},
                        {"name", "RpcSelfByValue"},
                        {"kind", "struct"},
                        {"size", std::int64_t{4}},
                        {"alignment", std::int64_t{4}},
                        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.self-by-value"},
                                                                      {"name", "self"},
                                                                      {"typeId", "type.rpc.self-by-value"},
                                                                      {"offset", std::int64_t{0}}})}}}}),
                "types/rpc-self-by-value.h");
        },
        -32602, "cannot contain itself by value");

    const auto overlap = create_type(
        object({{"id", "type.rpc.overlap"},
                {"name", "RpcOverlap"},
                {"kind", "struct"},
                {"size", std::int64_t{8}},
                {"alignment", std::int64_t{4}},
                {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.overlap.wide"},
                                                               {"name", "wide"},
                                                               {"typeId", "type.uint32"},
                                                               {"offset", std::int64_t{0}}}),
                                                    object({{"id", "field.rpc.overlap.narrow"},
                                                            {"name", "narrow"},
                                                            {"typeId", "type.uint2"},
                                                            {"offset", std::int64_t{0}}})}}}}),
        "types/rpc-overlap.h");
    EXPECT_EQ(overlap.at("type").at("kind").string(), "struct");

    expect_rpc_error(
        [&] {
            return create_type(object({{"id", "type.rpc.bad-enum-width"},
                                       {"name", "RpcBadEnumWidth"},
                                       {"kind", "enum"},
                                       {"size", std::int64_t{3}},
                                       {"alignment", std::int64_t{1}}}),
                               "types/rpc-bad-enum-width.h");
        },
        -32602, "size must be 1, 2, 4, or 8");
    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.duplicate-enum-names"},
                        {"name", "RpcDuplicateEnumNames"},
                        {"kind", "enum"},
                        {"size", std::int64_t{1}},
                        {"alignment", std::int64_t{1}},
                        {"enumValues",
                         JsonValue{JsonValue::Array{
                             object({{"id", "enum.rpc.duplicate.first"}, {"name", "Same"}, {"value", "0"}}),
                             object({{"id", "enum.rpc.duplicate.second"}, {"name", "Same"}, {"value", "1"}})}}}}),
                "types/rpc-duplicate-enum-names.h");
        },
        -32602, "duplicated");
    expect_rpc_error(
        [&] {
            return create_type(
                object({{"id", "type.rpc.unsigned-enum-overflow"},
                        {"name", "RpcUnsignedEnumOverflow"},
                        {"kind", "enum"},
                        {"size", std::int64_t{1}},
                        {"alignment", std::int64_t{1}},
                        {"enumValues", JsonValue{JsonValue::Array{object(
                                           {{"id", "enum.rpc.overflow"}, {"name", "TooLarge"}, {"value", "256"}})}}}}),
                "types/rpc-unsigned-enum-overflow.h");
        },
        -32602, "unsigned underlying type range");
}

/// Verifies RPC bit-field creation, width/layout edits, persistence, generated alternatives, and invalid-width diagnostics.
TEST_F(BackendServiceIntegrationTest, BitFieldTypesRoundTripAndRegenerateHeaders) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Builds one stable, explicit field record for the RPC create/update requests below.
    const auto bitfield = [](std::string id, std::string name, std::int64_t bit_offset, std::int64_t bit_size,
                             std::string comment) {
        return object({{"id", std::move(id)},
                       {"name", std::move(name)},
                       {"typeId", "type.uint32"},
                       {"offset", std::int64_t{0}},
                       {"length", std::int64_t{4}},
                       {"bitOffset", bit_offset},
                       {"bitSize", bit_size},
                       {"comment", std::move(comment)}});
    };
    const auto initial_fields = JsonValue::Array{
        bitfield("field.rpc.flags.ready", "ready", 0, 1, "Ready flag"),
        bitfield("field.rpc.flags.mode", "mode", 1, 3, "Mode bits"),
    };
    const auto created =
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.flags"},
                                                                 {"name", "RpcFlags"},
                                                                 {"kind", "struct"},
                                                                 {"size", std::int64_t{4}},
                                                                 {"alignment", std::int64_t{4}},
                                                                 {"fields", JsonValue{initial_fields}}})}}));
    ASSERT_FALSE(created.at("type").is_null());
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", "type.rpc.flags"}, {"role", "declaration"},
                {"relativePath", "types/rpc-flags.h"}})));
    const auto flags_file = service().handle("source/file/get", object({{"relativePath", "types/rpc-flags.h"}}));
    ASSERT_FALSE(flags_file.at("fileId").string().empty());
    const auto detail = service().handle("type/get", object({{"typeId", "type.rpc.flags"}}));
    ASSERT_EQ(detail.at("fields").array().size(), 2U);
    EXPECT_EQ(detail.at("fields").array()[1].at("bitOffset").integer(), 1);
    EXPECT_EQ(detail.at("fields").array()[1].at("bitSize").integer(), 3);

    const auto source_tree = service().handle("source/tree", object({}));
    const auto header_path = std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "rpc-flags.h";
    /// Reads the regenerated type header so each mutation is checked against persisted source output.
    const auto read_header = [&header_path]() {
        std::ifstream file(header_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated bit-field header: " + header_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };
    /// Waits until asynchronous publication writes the requested declaration into the selected generated header.
    /// @param marker A unique source fragment that proves the expected layout was published.
    /// @return The newly published header contents.
    const auto wait_for_header_marker = [&read_header](std::string_view marker) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds{60};
        std::string content;
        do {
            content = read_header();
            if (content.find(marker) != std::string::npos)
                return content;
            std::this_thread::sleep_for(std::chrono::milliseconds{25});
        } while (std::chrono::steady_clock::now() < deadline);
        throw std::runtime_error("Timed out waiting for generated bit-field header marker: " + std::string{marker} +
                                 "\nLast header contents:\n" + content);
    };
    const auto initial_header = read_header();
    EXPECT_NE(initial_header.find("uint32_t ready : 1;"), std::string::npos) << initial_header;
    EXPECT_NE(initial_header.find("uint32_t mode : 3;"), std::string::npos) << initial_header;
    EXPECT_NE(initial_header.find("bit offset 1 | Mode bits"), std::string::npos) << initial_header;

    const auto overlapping_width_requested_at = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                     std::chrono::system_clock::now().time_since_epoch())
                                                     .count();
    const auto overlapping_width = service().handle(
        "source/setBitFieldSize", object({{"symbolId", "field.rpc.flags.ready"},
                                           {"ownerTypeId", "type.rpc.flags"}, {"bitSize", std::int64_t{2}}}));
    EXPECT_EQ(overlapping_width.at("entityId").string(), "field.rpc.flags.ready");
    EXPECT_TRUE(std::ranges::find(overlapping_width.at("invalidatedFiles").array(), "types/rpc-flags.h",
                                  [](const auto& path) { return path.string(); }) !=
                overlapping_width.at("invalidatedFiles").array().end());
    static_cast<void>(wait_for_source_file_regeneration(
        service(), flags_file.at("fileId").string(), overlapping_width_requested_at));
    EXPECT_NE(wait_for_header_marker("union alignas(4) RpcFlags {").find("union alignas(4) RpcFlags {"),
              std::string::npos);

    const auto width_edit_requested_at = std::chrono::duration_cast<std::chrono::milliseconds>(
                                             std::chrono::system_clock::now().time_since_epoch())
                                             .count();
    const auto width_edit = service().handle(
        "source/setBitFieldSize", object({{"symbolId", "field.rpc.flags.mode"},
                                           {"ownerTypeId", "type.rpc.flags"}, {"bitSize", std::int64_t{2}}}));
    EXPECT_EQ(width_edit.at("entityId").string(), "field.rpc.flags.mode");
    EXPECT_TRUE(std::ranges::find(width_edit.at("invalidatedFiles").array(), "types/rpc-flags.h",
                                  [](const auto& path) { return path.string(); }) !=
                width_edit.at("invalidatedFiles").array().end());
    static_cast<void>(wait_for_source_file_regeneration(
        service(), flags_file.at("fileId").string(), width_edit_requested_at));
    const auto width_edited_detail = service().handle("type/get", object({{"typeId", "type.rpc.flags"}}));
    EXPECT_EQ(width_edited_detail.at("fields").array()[1].at("bitSize").integer(), 2);
    const auto width_edited_header = wait_for_header_marker("uint32_t mode : 2;");
    EXPECT_NE(width_edited_header.find("uint32_t mode : 2;"), std::string::npos) << width_edited_header;
    EXPECT_EQ(width_edited_header.find("uint32_t mode : 3;"), std::string::npos) << width_edited_header;

    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"},
                                            {"ownerTypeId", "type.rpc.flags"}, {"bitSize", std::int64_t{0}}}));
        },
        -32602, "positive");
    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "field.rpc.flags.ready"},
                                            {"ownerTypeId", "type.rpc.flags"}, {"bitSize", std::int64_t{33}}}));
        },
        -32602, "exceeds its integer storage range");
    expect_rpc_error(
        [&] {
            return service().handle("source/setBitFieldSize",
                                    object({{"symbolId", "type.player.field.id"},
                                            {"ownerTypeId", "type.player"}, {"bitSize", std::int64_t{2}}}));
        },
        -32602, "not a bit-field");

    auto edited_fields = initial_fields;
    edited_fields[1] = bitfield("field.rpc.flags.mode", "mode", 4, 5, "Mode bits");
    const auto type_update_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                   std::chrono::system_clock::now().time_since_epoch())
                                                   .count();
    const auto updated =
        service().handle("type/update", object({{"typeId", "type.rpc.flags"},
                                                {"expectedRevision", width_edited_detail.at("revision").integer()},
                                                {"type", object({{"fields", JsonValue{edited_fields}}})}}));
    EXPECT_EQ(updated.at("type").at("fields").array()[1].at("bitOffset").integer(), 4);
    EXPECT_EQ(updated.at("type").at("fields").array()[1].at("bitSize").integer(), 5);
    EXPECT_TRUE(std::ranges::find(updated.at("invalidatedFiles").array(), "types/rpc-flags.h",
                                  [](const auto& path) { return path.string(); }) !=
                updated.at("invalidatedFiles").array().end());
    // Type updates enqueue the selected header and return before publication; wait on its durable task.
    static_cast<void>(wait_for_source_file_regeneration(service(), flags_file.at("fileId").string(),
                                                        type_update_requested_unix_ms));
    const auto edited_header = wait_for_header_marker("uint32_t mode : 5;");
    EXPECT_NE(edited_header.find("uint32_t mode : 5;"), std::string::npos) << edited_header;
    EXPECT_NE(edited_header.find("bit offset 4 | Mode bits"), std::string::npos) << edited_header;

    // Overlapping bit alternatives are valid composite-layout alternatives and materialize as a C++ union.
    const auto overlapping_fields = JsonValue::Array{
        bitfield("field.rpc.flags.bad.first", "first", 0, 3, ""),
        bitfield("field.rpc.flags.bad.second", "second", 2, 2, ""),
    };
    const auto overlapping_type = service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.flags.overlap"},
                                                  {"name", "OverlappingFlags"},
                                                  {"kind", "struct"},
                                                  {"size", std::int64_t{4}},
                                                  {"alignment", std::int64_t{4}},
                                                  {"fields", JsonValue{overlapping_fields}}})}}));
    EXPECT_EQ(overlapping_type.at("entityId").string(), "type.rpc.flags.overlap");
    const auto overlapping_detail =
        service().handle("type/get", object({{"typeId", "type.rpc.flags.overlap"}}));
    ASSERT_EQ(overlapping_detail.at("fields").array().size(), 2U);
    EXPECT_EQ(overlapping_detail.at("fields").array()[0].at("bitOffset").integer(), 0);
    EXPECT_EQ(overlapping_detail.at("fields").array()[1].at("bitOffset").integer(), 2);

    const auto out_of_storage_range = JsonValue::Array{bitfield("field.rpc.flags.bad.range", "range", 31, 2, "")};
    expect_rpc_error(
        [&] {
            return service().handle("type/create",
                                    object({{"type", object({{"id", "type.rpc.flags.bad-storage-range"},
                                                             {"name", "OutOfStorageRangeFlags"},
                                                             {"kind", "struct"},
                                                             {"size", std::int64_t{4}},
                                                             {"alignment", std::int64_t{4}},
                                                             {"fields", JsonValue{out_of_storage_range}}})}}));
        },
        -32602, "exceeds its storage length");
}

/// Compiles backend-generated aggregate headers and verifies exact native sizes, alignments, offsets, and bit values.
TEST_F(BackendServiceIntegrationTest, GeneratedAggregateLayoutsCompileAndMatchTheSupportedMsvcAbi) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    /// Creates one uniquely bound generated type through the production RPC validation and projection path.
    const auto create_type = [this](JsonValue type, std::string path) {
        auto created = service().handle("type/create", object({{"type", std::move(type)}}));
        static_cast<void>(service().handle(
            "source/entity/location/set",
            object({{"entityKind", "type"}, {"entityId", created.at("entityId")}, {"role", "declaration"},
                    {"relativePath", std::move(path)}})));
        return created;
    };
    /// Builds ordinary and bit-field records while omitting bit metadata for non-bit-field members.
    const auto make_field = [](std::string id, std::string name, std::string type_id, std::int64_t offset,
                               std::int64_t bit_offset = 0, std::int64_t bit_size = 0) {
        auto field =
            object(
                {{"id", std::move(id)}, {"name", std::move(name)}, {"typeId", std::move(type_id)}, {"offset", offset}})
                .object();
        if (bit_size != 0) {
            field.emplace("bitOffset", bit_offset);
            field.emplace("bitSize", bit_size);
        }
        return JsonValue{std::move(field)};
    };
    const auto inner =
        object({{"id", "type.rpc.layout.inner"},
                {"name", "RpcLayoutInner"},
                {"kind", "struct"},
                {"size", std::int64_t{4}},
                {"alignment", std::int64_t{4}},
                {"fields",
                 JsonValue{JsonValue::Array{make_field("field.rpc.layout.inner.value", "value", "type.uint4", 0)}}}});
    static_cast<void>(create_type(inner, "types/rpc-layout-inner.h"));
    const auto words = object({{"id", "type.rpc.layout.words"},
                               {"name", "RpcLayoutWords"},
                               {"kind", "array"},
                               {"size", std::int64_t{8}},
                               {"alignment", std::int64_t{4}},
                               {"elementTypeId", "type.uint4"},
                               {"elementCount", std::int64_t{2}}});
    static_cast<void>(create_type(words, "types/rpc-layout-words.h"));
    const auto outer = object(
        {{"id", "type.rpc.layout.outer"},
         {"name", "RpcLayoutOuter"},
         {"kind", "struct"},
         {"size", std::int64_t{28}},
         {"alignment", std::int64_t{4}},
         {"fields",
          JsonValue{JsonValue::Array{make_field("field.rpc.layout.outer.inner", "inner", "type.rpc.layout.inner", 0),
                                     make_field("field.rpc.layout.outer.words", "words", "type.rpc.layout.words", 8),
                                     make_field("field.rpc.layout.outer.tail", "tail", "type.uint4", 20)}}}});
    static_cast<void>(create_type(outer, "types/rpc-layout-outer.h"));
    const auto overlap_type =
        object({{"id", "type.rpc.layout.overlap"},
                {"name", "RpcLayoutOverlap"},
                {"kind", "struct"},
                {"size", std::int64_t{8}},
                {"alignment", std::int64_t{4}},
                {"fields",
                 JsonValue{JsonValue::Array{make_field("field.rpc.layout.overlap.wide", "wide", "type.uint4", 0),
                                            make_field("field.rpc.layout.overlap.narrow", "narrow", "type.uint2", 0)}}}});
    static_cast<void>(create_type(overlap_type, "types/rpc-layout-overlap.h"));
    const auto partial_overlap = object(
        {{"id", "type.rpc.layout.partial-overlap"},
         {"name", "RpcLayoutPartialOverlap"},
         {"kind", "struct"},
         {"size", std::int64_t{20}},
         {"alignment", std::int64_t{4}},
         {"fields", JsonValue{JsonValue::Array{make_field("field.rpc.layout.partial.low", "low", "type.int2", 16),
                                               make_field("field.rpc.layout.partial.high", "high", "type.uint2", 18),
                                               make_field("field.rpc.layout.partial.whole", "whole", "type.int4", 16)}}}});
    static_cast<void>(create_type(partial_overlap, "types/rpc-layout-partial-overlap.h"));
    const auto short_long_overlap = object(
        {{"id", "type.rpc.layout.short-long-overlap"},
         {"name", "RpcLayoutShortLongOverlap"},
         {"kind", "struct"},
         {"size", std::int64_t{20}},
         {"alignment", std::int64_t{4}},
         {"fields", JsonValue{JsonValue::Array{make_field("field.rpc.layout.short-long.short", "short_value",
                                                           "type.int2", 16),
                                               make_field("field.rpc.layout.short-long.long", "long_value",
                                                          "type.int4", 16)}}}});
    static_cast<void>(create_type(short_long_overlap, "types/rpc-layout-short-long-overlap.h"));
    const auto nested_overlap = object(
        {{"id", "type.rpc.layout.nested-overlap"},
         {"name", "RpcLayoutNestedOverlap"},
         {"kind", "struct"},
         {"size", std::int64_t{20}},
         {"alignment", std::int64_t{4}},
         {"fields", JsonValue{JsonValue::Array{make_field("field.rpc.layout.nested.inner", "inner",
                                                           "type.rpc.layout.short-long-overlap", 0),
                                               make_field("field.rpc.layout.nested.outer", "outer", "type.int4", 0)}}}});
    static_cast<void>(create_type(nested_overlap, "types/rpc-layout-nested-overlap.h"));
    const auto flags = object(
        {{"id", "type.rpc.layout.flags"},
         {"name", "RpcLayoutFlags"},
         {"kind", "struct"},
         {"size", std::int64_t{4}},
         {"alignment", std::int64_t{4}},
         {"fields",
          JsonValue{JsonValue::Array{make_field("field.rpc.layout.flags.ready", "ready", "type.uint4", 0, 0, 1),
                                     make_field("field.rpc.layout.flags.mode", "mode", "type.uint4", 0, 1, 3)}}}});
    static_cast<void>(create_type(flags, "types/rpc-layout-flags.h"));
    const auto enum_type = object(
        {{"id", "type.rpc.layout.mode"},
         {"name", "RpcLayoutMode"},
         {"kind", "enum"},
         {"size", std::int64_t{4}},
         {"alignment", std::int64_t{4}},
         {"signed", true},
         {"enumValues", JsonValue{JsonValue::Array{
                            object({{"id", "enum.rpc.layout.mode.negative"}, {"name", "Negative"}, {"value", "-1"}}),
                            object({{"id", "enum.rpc.layout.mode.active"}, {"name", "Active"}, {"value", "7"}})}}}});
    static_cast<void>(create_type(enum_type, "types/rpc-layout-mode.h"));
    constexpr std::string_view grown_tail_id{"type.rpc.layout.grown-tail"};
    constexpr std::string_view grown_tail_field_id{"field.rpc.layout.grown-tail.fuel"};
    const auto grown_tail = object(
        {{"id", std::string{grown_tail_id}},
         {"name", "RpcLayoutGrownTail"},
         {"kind", "struct"},
         {"size", std::int64_t{32}},
         {"alignment", std::int64_t{8}},
         {"fields", JsonValue{JsonValue::Array{object({{"id", std::string{grown_tail_field_id}},
                                                       {"name", "fuel"},
                                                       {"typeId", "type.uint4"},
                                                       {"offset", std::int64_t{24}},
                                                       {"length", std::int64_t{4}},
                                                       {"ordinal", std::int64_t{0}}})}}}});
    static_cast<void>(create_type(grown_tail, "types/rpc-layout-grown-tail.h"));
    const auto grown_tail_retype_requested_unix_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                                        std::chrono::system_clock::now().time_since_epoch())
                                                        .count();
    const auto grown_tail_retype = service().handle(
        "source/setSymbolType", object({{"symbolId", std::string{grown_tail_field_id}},
                                         {"ownerTypeId", std::string{grown_tail_id}},
                                         {"newTypeId", "type.uint8"}}));
    EXPECT_EQ(grown_tail_retype.at("entityId").string(), grown_tail_field_id);
    const auto grown_tail_file = service().handle(
        "source/file/get", object({{"relativePath", "types/rpc-layout-grown-tail.h"}}));
    static_cast<void>(wait_for_source_file_regeneration(
        service(), grown_tail_file.at("fileId").string(), grown_tail_retype_requested_unix_ms));

    const auto source_tree = service().handle("source/tree", object({}));
    const auto root = std::filesystem::path(source_tree.at("rootPath").string());
    const auto source_path = root / "verify-generated-type-layouts.cpp";
    const auto executable_path = root / "verify-generated-type-layouts.exe";
    const auto object_path = root / "verify-generated-type-layouts.obj";
    /// Writes compiler assertions and a runtime bit test beside the generated headers under test.
    {
        std::ofstream source(source_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(source) << "Unable to write generated-layout compiler fixture: " << source_path;
        source << R"cpp(#include <cstddef>
#include <cstdint>
#include "types/rpc-layout-outer.h"
#include "types/rpc-layout-overlap.h"
#include "types/rpc-layout-partial-overlap.h"
#include "types/rpc-layout-short-long-overlap.h"
#include "types/rpc-layout-nested-overlap.h"
#include "types/rpc-layout-flags.h"
#include "types/rpc-layout-mode.h"
#include "types/rpc-layout-grown-tail.h"

static_assert(sizeof(RpcLayoutInner) == 4);
static_assert(alignof(RpcLayoutInner) == 4);
static_assert(sizeof(RpcLayoutOuter) == 28);
static_assert(alignof(RpcLayoutOuter) == 4);
static_assert(offsetof(RpcLayoutOuter, inner) == 0);
static_assert(offsetof(RpcLayoutOuter, words) == 8);
static_assert(offsetof(RpcLayoutOuter, tail) == 20);
static_assert(sizeof(RpcLayoutOverlap) == 8);
static_assert(alignof(RpcLayoutOverlap) == 4);
static_assert(offsetof(RpcLayoutOverlap, wide) == 0);
static_assert(offsetof(RpcLayoutOverlap, narrow) == 0);
static_assert(sizeof(RpcLayoutPartialOverlap) == 20);
static_assert(alignof(RpcLayoutPartialOverlap) == 4);
static_assert(offsetof(RpcLayoutPartialOverlap, low) == 16);
static_assert(offsetof(RpcLayoutPartialOverlap, high) == 18);
static_assert(offsetof(RpcLayoutPartialOverlap, whole) == 16);
static_assert(sizeof(RpcLayoutShortLongOverlap) == 20);
static_assert(offsetof(RpcLayoutShortLongOverlap, short_value) == 16);
static_assert(offsetof(RpcLayoutShortLongOverlap, long_value) == 16);
static_assert(sizeof(RpcLayoutNestedOverlap) == 20);
static_assert(offsetof(RpcLayoutNestedOverlap, inner) == 0);
static_assert(offsetof(RpcLayoutNestedOverlap, outer) == 0);
static_assert(sizeof(RpcLayoutFlags) == 4);
static_assert(alignof(RpcLayoutFlags) == 4);
static_assert(sizeof(RpcLayoutMode) == 4);
static_assert(alignof(RpcLayoutMode) == 4);
static_assert(static_cast<std::int32_t>(RpcLayoutMode::Negative) == -1);
static_assert(static_cast<std::int32_t>(RpcLayoutMode::Active) == 7);
static_assert(sizeof(RpcLayoutGrownTail) == 32);
static_assert(alignof(RpcLayoutGrownTail) == 8);
static_assert(offsetof(RpcLayoutGrownTail, fuel) == 24);

int main() {
    RpcLayoutFlags flags{};
    flags.ready = 1;
    flags.mode = 5;
    return reinterpret_cast<const std::uint8_t*>(&flags)[0] == 0x0b ? 0 : 1;
}
)cpp";
        ASSERT_TRUE(source.good()) << "Unable to finish generated-layout compiler fixture: " << source_path;
    }
    const auto compiler_command = shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_CXX_COMPILER)) +
                                  " /nologo /std:c++latest /EHsc /I" + shell_path(root) + " " +
                                  shell_path(source_path) + " /Fo" + shell_path(object_path) + " /Fe" +
                                  shell_path(executable_path);
    const auto compile_command = "cmd.exe /d /s /c " + shell_path(compiler_command);
    ASSERT_EQ(std::system(compile_command.c_str()), 0)
        << "MSVC failed to compile generated type layouts: " << compile_command;
    const auto execution_command = "cmd.exe /d /s /c " + shell_path(shell_path(executable_path));
    ASSERT_EQ(std::system(execution_command.c_str()), 0)
        << "Generated native bit-fields did not occupy the expected low-order bits: " << execution_command;
}
} // namespace
} // namespace recode::runtime::rpc::tests
