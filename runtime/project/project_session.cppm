module;

#include <nlohmann/json.hpp>

export module recode.runtime.project.session;

// Module purpose: This module owns one project's event history, commit lane, projections, lock, and analysis lifecycle
// so mutations remain serialized. It commits direct project entities and schedules bounded native analysis waves from
// newly committed trigger events. Decompilation requests capture an immutable query revision so their function root
// and provider lookups remain consistent while queued native work runs.
import std;

import recode.core;
import analyzer;
import recode.runtime.event_bus;
import recode.runtime.analysis.registry;
import recode.runtime.analysis.scheduler;
import recode.runtime.analysis.trigger_index;
import recode.runtime.event_store.log;
import recode.runtime.projections.coordinator;
import recode.runtime.projections.software_model;
import recode.runtime.storage.projection;
import recode.runtime.storage.sqlite_connection;
import recode.runtime.storage.sqlite_runtime_configuration;
import recode.runtime.storage.objects.store;
import recode.runtime.storage.listing.instruction_chunk_publisher;
import recode.runtime.storage.listing.instruction_chunk;
import recode.runtime.workers.pool;
import recode.runtime.workers.task;
import recode.observability.telemetry;
import recode.service.decompiler;
import recode.service.pe_loader;
import recode.service.sleigh;
import recode.service.analyzers.entry_materialization;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.project.loading.primary_binary_loader;
import recode.runtime.project.analysis.coordinator;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.task_queue.dispatcher;
import recode.runtime.decompilation_index.index;
import recode.runtime.decompilation_index.snapshot;
import recode.core.digest;

namespace project_session_detail {

namespace core = recode::core;
namespace storage = recode::runtime::storage;
namespace task_queue = recode::runtime::task_queue;
namespace telemetry = recode::observability::telemetry;

/// Whitelists event families that leave function identity and input snapshots unchanged.
/// Function, instruction, memory, object, analysis, and migration events deliberately require backfill.
[[nodiscard]] bool preserves_function_registry_revision(std::span<const core::events::EventDraft> drafts) noexcept {
    return !drafts.empty() && std::ranges::all_of(drafts, [](const auto& draft) {
        return draft.event_type == "TypeStateChanged" || draft.event_type == "TypeRemoved" ||
               draft.event_type == "SymbolStateChanged" || draft.event_type == "SymbolRemoved" ||
               draft.event_type == "NamespaceCreated" || draft.event_type == "NamespaceRenamed" ||
               draft.event_type == "GeneratedSourceFileStateChanged" ||
               draft.event_type == "GeneratedSourceFileRemoved" ||
               draft.event_type == "GeneratedSourceMemberStateChanged" ||
               draft.event_type == "GeneratedSourceMemberRemoved";
    });
}

/// Restores SQLite's normal cache budget and WAL mode on every success and early-return path of a migration import.
class BulkProjectionBuildCacheScope final {
public:
    explicit BulkProjectionBuildCacheScope(storage::SqliteProjectionStore* store) : store_{store} {}

    BulkProjectionBuildCacheScope(const BulkProjectionBuildCacheScope&) = delete;
    BulkProjectionBuildCacheScope& operator=(const BulkProjectionBuildCacheScope&) = delete;

    ~BulkProjectionBuildCacheScope() {
        if (!active_ || store_ == nullptr)
            return;
        try {
            const auto restored = store_->finish_bulk_projection_build(true);
            if (!restored)
                telemetry::log(telemetry::Severity::warning, "storage",
                               "Unable to restore SQLite runtime settings after project migration",
                               std::array{telemetry::Field{"recode.error.message", restored.error().message}});
        } catch (...) {
            telemetry::log(telemetry::Severity::warning, "storage",
                           "Exception while releasing the SQLite bulk-build cache after project migration");
        }
    }

    [[nodiscard]] core::Result<void> finish() {
        if (!active_ || store_ == nullptr)
            return {};
        const auto restored = store_->finish_bulk_projection_build(true);
        if (restored)
            active_ = false;
        return restored;
    }

private:
    storage::SqliteProjectionStore* store_{};
    bool active_{true};
};

/// Creates an integrity diagnostic for malformed normalized records held only during project import.
/// @param message Explanation of the invalid record.
/// @return Event-corruption diagnostic returned by the import operation.
[[nodiscard]] core::Error migration_entity_error(std::string message) {
    return core::Error::make(core::DiagnosticCode::event_corrupt, std::move(message));
}

/// Parses a common source address without interpreting opaque external identities as program memory.
/// @param text Provider address from a normalized entity.
/// @return Typed address, or no value for opaque or invalid identities.
[[nodiscard]] std::optional<core::Address> migration_address(std::string_view text) {
    if (text.starts_with("ghidra-key:"))
        return std::nullopt;
    const auto marker = text.rfind("0x");
    if (marker == std::string_view::npos)
        return std::nullopt;
    const auto digits = text.substr(marker + 2U);
    std::uint64_t offset{};
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
    if (error != std::errc{} || end != digits.data() + digits.size())
        return std::nullopt;
    auto space = std::string{text.substr(0U, marker)};
    if (space.ends_with(':'))
        space.pop_back();
    if (space.empty())
        space = "ram";
    return core::Address{core::AddressSpaceId{std::move(space)}, offset};
}

/// Parses a function entry, retaining opaque external ProgramDB keys in a non-memory address space.
/// @param text Provider entry string.
/// @param external Whether the source marks this function external.
/// @return Function entry address or no value for an invalid identity.
[[nodiscard]] std::optional<core::Address> migration_function_address(std::string_view text, bool external) {
    if (const auto mapped = migration_address(text); mapped)
        return mapped;
    constexpr std::string_view prefix{"ghidra-key:0x"};
    if (!external || !text.starts_with(prefix))
        return std::nullopt;
    const auto digits = text.substr(prefix.size());
    std::uint64_t key{};
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), key, 16);
    if (error != std::errc{} || end != digits.data() + digits.size())
        return std::nullopt;
    return core::Address{core::AddressSpaceId{"ghidra-external"}, key};
}

/// Preserves opaque source address-map keys in a tagged non-memory address space for references.
/// @param text Address emitted for a source or target reference endpoint.
/// @return Mapped address or tagged opaque-key identity, when the source key is valid.
[[nodiscard]] std::optional<core::Address> migration_reference_address(std::string_view text) {
    if (const auto mapped = migration_address(text); mapped)
        return mapped;
    constexpr std::string_view prefix{"ghidra-key:0x"};
    if (!text.starts_with(prefix))
        return std::nullopt;
    const auto digits = text.substr(prefix.size());
    std::uint64_t key{};
    const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), key, 16);
    if (error != std::errc{} || end != digits.data() + digits.size())
        return std::nullopt;
    return core::Address{core::AddressSpaceId{"ghidra-key"}, key};
}

/// Parses a hex-encoded instruction byte string into a bounded owned vector.
/// @param text Even-length hexadecimal byte string.
/// @return Decoded bytes or no value for invalid input.
[[nodiscard]] std::optional<std::vector<std::uint8_t>> migration_hex_bytes(std::string_view text) {
    if (text.size() % 2U != 0U)
        return std::nullopt;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(text.size() / 2U);
    for (std::size_t index{}; index < text.size(); index += 2U) {
        unsigned value{};
        const auto [end, error] = std::from_chars(text.data() + index, text.data() + index + 2U, value, 16);
        if (error != std::errc{} || end != text.data() + index + 2U || value > 0xffU)
            return std::nullopt;
        bytes.push_back(static_cast<std::uint8_t>(value));
    }
    return bytes;
}

/// Holds a view of one parsed normalized payload during canonical migration import.
/// The bounded stream batch owns the parsed JSON value for the complete duration of each promotion call.
struct MigrationEntityView final {
    /// Provider-neutral record family.
    std::string_view kind;
    /// Stable identity assigned by the source migrator.
    std::string_view source_id;
    /// Parsed JSON payload owned by the current bounded stream worker.
    const nlohmann::json& payload;
};

/// Checks a parsed normalized entity payload and its stable source identity.
/// @param entity View into the current normalized entity.
/// @param expected_kind Required common record family.
/// @return Integrity diagnostic, if the view does not satisfy the common entity contract.
[[nodiscard]] std::optional<core::Error> validate_migration_entity(
    const MigrationEntityView& entity, std::string_view expected_kind) {
    if (entity.kind != expected_kind || entity.source_id.empty())
        return migration_entity_error("A normalized migration entity has an invalid family or identity");
    if (!entity.payload.is_object())
        return migration_entity_error("A normalized migration entity payload is not an object");
    return std::nullopt;
}

/// Converts one normalized GZF bookmark to the canonical project marker model.
/// @param entity Provider-neutral bookmark identity, address, category, and comment.
/// @return Complete project bookmark or an integrity diagnostic.
[[nodiscard]] core::Result<core::ListingBookmark>
promote_migration_bookmark(const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "bookmark"))
        return std::unexpected(*error);
    const auto& payload = entity.payload;
    if (!payload.contains("address") || !payload["address"].is_string())
        return std::unexpected(migration_entity_error("A normalized bookmark has no address"));
    const auto address = migration_address(payload["address"].get_ref<const std::string&>());
    if (!address)
        return std::unexpected(migration_entity_error("A normalized bookmark address is invalid"));

    std::string category = payload.value("category", std::string{});
    std::string comment = payload.value("comment", std::string{});
    if (const auto fields = payload.find("fields"); fields != payload.end() && fields->is_array()) {
        for (const auto& field : *fields) {
            if (!field.is_object() || !field.contains("name") || !field["name"].is_string() ||
                !field.contains("value"))
                continue;
            const auto& source_value = field["value"];
            const auto* value = &source_value;
            if (source_value.is_array()) {
                if (source_value.empty())
                    continue;
                value = &source_value.front();
            }
            if (!value->is_string())
                continue;
            const auto field_name = field["name"].get_ref<const std::string&>();
            if (field_name == "Category")
                category = value->get<std::string>();
            else if (field_name == "Comment")
                comment = value->get<std::string>();
        }
    }
    core::ListingBookmark bookmark;
    bookmark.id = "bookmark.ghidra." + core::sha256_digest_hex(entity.source_id);
    // Match the stable Listing entry identity so imported markers attach to the correct visible row.
    bookmark.entry_id = "entry." + std::format("0x{:X}", address->offset);
    bookmark.address = *address;
    bookmark.color = "blue";
    bookmark.comment = std::move(comment);
    bookmark.name = !bookmark.comment.empty() ? bookmark.comment
                    : !category.empty() ? category
                                        : std::string{entity.source_id};
    bookmark.category = std::move(category);
    bookmark.source = "ghidra";
    bookmark.last_modified = static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
    return bookmark;
}

/// Converts one normalized function into the ordinary project function snapshot.
/// @param entity View of provider-neutral function and ABI facts.
/// @param format_id Stable provider identity retained as the function source.
/// @return Canonical function snapshot or an integrity diagnostic.
[[nodiscard]] core::Result<core::FunctionSnapshot> promote_migration_function(
    const MigrationEntityView& entity, std::string_view format_id) {
    if (const auto error = validate_migration_entity(entity, "function"))
        return std::unexpected(*error);
    const auto& payload = entity.payload;
    if (format_id.empty() || !payload.contains("name") || !payload["name"].is_string() ||
        payload["name"].get_ref<const std::string&>().empty() || !payload.contains("entry") ||
        !payload["entry"].is_string() || !payload.contains("namespace") || !payload["namespace"].is_string() ||
        !payload.contains("body_ranges") || !payload["body_ranges"].is_array())
        return std::unexpected(migration_entity_error("A normalized function is missing its name, entry, or body"));
    if (payload.contains("external") && !payload["external"].is_boolean())
        return std::unexpected(migration_entity_error("A normalized function external flag is invalid"));
    const bool external = payload.value("external", false);
    const auto entry = migration_function_address(payload["entry"].get_ref<const std::string&>(), external);
    if (!entry)
        return std::unexpected(migration_entity_error("A normalized function entry address is invalid"));
    core::FunctionSnapshot function;
    // Function rows need the same project identity as the native binary loader. GZF carries its own table key in
    // `entity.source_id`, but keeping that as a second active function at the same entry makes indexed queries pick
    // the loader's incomplete prototype/CFG row. The normalized GZF source key remains in the event payload for
    // provenance; the canonical model identity is shared with ordinary analysis.
    function.key = {core::EntityId{core::make_function_identifier(entry->offset)}, *entry};
    function.name = payload["name"].get<std::string>();
    function.namespace_name = payload["namespace"].get<std::string>();
    function.source = std::string{format_id};
    function.analysis_status = "analyzed";
    if (const auto thunk_target = payload.find("thunk_target"); thunk_target != payload.end()) {
        if (!thunk_target->is_string() || thunk_target->get_ref<const std::string&>().empty())
            return std::unexpected(migration_entity_error("A normalized function thunk target is invalid"));
        const auto target_entry = migration_function_address(thunk_target->get_ref<const std::string&>(), true);
        if (!target_entry)
            return std::unexpected(migration_entity_error("A normalized function thunk target address is invalid"));
        function.thunk_target = core::FunctionKey{
            core::EntityId{core::make_function_identifier(target_entry->offset)}, *target_entry};
        function.thunk_target_state = core::FactState::present;
    }
    if (payload.contains("external")) {
        function.external = external;
        function.external_state = core::FactState::present;
    }
    if (payload.contains("no_return")) {
        if (!payload["no_return"].is_boolean())
            return std::unexpected(migration_entity_error("A normalized function no-return flag is invalid"));
        function.no_return = payload["no_return"].get<bool>();
    }
    for (const auto& range : payload["body_ranges"]) {
        if (!range.is_object() || !range.contains("start") || !range["start"].is_string() ||
            !range.contains("end") || !range["end"].is_string())
            return std::unexpected(migration_entity_error("A normalized function body range is malformed"));
        const auto start = migration_address(range["start"].get_ref<const std::string&>());
        const auto end = migration_address(range["end"].get_ref<const std::string&>());
        if (!start || !end || start->space != end->space || start->offset > end->offset)
            return std::unexpected(migration_entity_error("A normalized function body range has invalid endpoints"));
        function.body.add(core::AddressRange{*start, *end});
    }
    if (const auto return_type = payload.find("return_type_id"); return_type != payload.end()) {
        if (!return_type->is_string() || return_type->get_ref<const std::string&>().empty())
            return std::unexpected(migration_entity_error("A normalized function return type identity is invalid"));
        core::FunctionSignature signature;
        signature.return_type = core::DataTypeId{return_type->get<std::string>()};
        signature.source = std::string{format_id};
        signature.calling_convention.name = payload.value("calling_convention", std::string{});
        signature.no_return = function.no_return;
        signature.variadic = payload.value("variadic", false);
        signature.inline_hint = payload.value("inline_hint", false);
        signature.this_call = payload.value("this_call", false);
        if (const auto parameters = payload.find("parameters"); parameters != payload.end()) {
            if (!parameters->is_array())
                return std::unexpected(migration_entity_error("A normalized function parameter list is invalid"));
            for (const auto& value : *parameters) {
                if (!value.is_object() || !value.contains("name") || !value["name"].is_string() ||
                    !value.contains("type_id") || !value["type_id"].is_string() ||
                    !value.contains("ordinal") || !value["ordinal"].is_number_unsigned())
                    return std::unexpected(migration_entity_error("A normalized function parameter is malformed"));
                core::FunctionParameter parameter;
                parameter.name = value["name"].get<std::string>();
                parameter.type = core::DataTypeId{value["type_id"].get<std::string>()};
                parameter.ordinal = value["ordinal"].get<std::uint32_t>();
                parameter.id = value.value("id", std::string{});
                parameter.comment = value.value("comment", std::string{});
                parameter.indirect = value.value("indirect", false);
                signature.parameters.push_back(std::move(parameter));
            }
            std::ranges::sort(signature.parameters, {}, &core::FunctionParameter::ordinal);
        }
        function.signature = std::move(signature);
        function.signature_state = core::FactState::present;
    }
    return function;
}

/// Converts a temporary normalized symbol to the ordinary project symbol model.
/// @param entity View of symbol identity, name, kind, namespace, and address.
/// @return Canonical symbol or an integrity diagnostic.
[[nodiscard]] core::Result<core::Symbol> promote_migration_symbol(const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "symbol"))
        return std::unexpected(*error);
    const auto& payload = entity.payload;
    if (!payload.contains("name") || !payload["name"].is_string() || !payload.contains("namespace") ||
        !payload["namespace"].is_string() || !payload.contains("symbol_type") || !payload["symbol_type"].is_string() ||
        !payload.contains("source") || !payload["source"].is_string())
        return std::unexpected(migration_entity_error("A normalized symbol is missing common identity fields"));
    core::Symbol symbol;
    symbol.id = core::EntityId{std::string{entity.source_id}};
    symbol.name = payload["name"].get<std::string>();
    symbol.namespace_name = payload["namespace"].get<std::string>();
    const auto type = payload["symbol_type"].get<std::string>();
    const bool typed_label = type == "LABEL" && payload.contains("data_type_id") &&
                             payload["data_type_id"].is_string() && !payload["data_type_id"].get<std::string>().empty();
    symbol.kind = type == "FUNCTION" ? core::SymbolKind::function
                  : type == "LABEL" ? (typed_label ? core::SymbolKind::data : core::SymbolKind::label)
                  : type == "GLOBAL_VAR" || type == "LOCAL_VAR" ? core::SymbolKind::data
                  : type == "NAMESPACE" || type == "CLASS" ? core::SymbolKind::namespace_scope
                  : core::SymbolKind::unknown;
    if (payload.value("external", false))
        symbol.kind = core::SymbolKind::external;
    const auto source = payload["source"].get<std::string>();
    symbol.source = source == "USER_DEFINED" ? core::SymbolSource::user
                    : source == "IMPORTED" ? core::SymbolSource::import
                    : source == "DEFAULT" ? core::SymbolSource::default_name
                    : source == "PDB" ? core::SymbolSource::pdb
                    : core::SymbolSource::analysis;
    symbol.primary = payload.value("primary", false);
    if (payload.contains("address") && payload["address"].is_string()) {
        const auto encoded = payload["address"].get<std::string>();
        if (const auto address = migration_address(encoded); address)
            symbol.address = *address;
        else if (encoded.starts_with("ghidra-key:"))
            symbol.external_identity = encoded;
    }
    if (payload.contains("data_type_id") && payload["data_type_id"].is_string())
        symbol.data_type = core::DataTypeId{payload["data_type_id"].get<std::string>()};
    return symbol;
}

/// Converts a normalized common type descriptor to the core datatype graph model.
/// @param model Descriptor graph node nested in the temporary migration entity.
/// @return Core descriptor or an integrity diagnostic.
[[nodiscard]] core::Result<core::DataTypeDescriptor> promote_migration_type(const nlohmann::json& model) {
    if (!model.is_object() || !model.contains("id") || !model["id"].is_string() ||
        !model.contains("name") || !model["name"].is_string() || !model.contains("kind") || !model["kind"].is_string())
        return std::unexpected(migration_entity_error("A normalized datatype is missing its identity"));
    static const std::map<std::string_view, core::DataTypeKind> kinds{
        {"void", core::DataTypeKind::void_type}, {"boolean", core::DataTypeKind::boolean},
        {"signed_integer", core::DataTypeKind::signed_integer}, {"unsigned_integer", core::DataTypeKind::unsigned_integer},
        {"floating_point", core::DataTypeKind::floating_point}, {"pointer", core::DataTypeKind::pointer},
        {"array", core::DataTypeKind::array}, {"structure", core::DataTypeKind::structure},
        {"union", core::DataTypeKind::union_type},
        {"typedef", core::DataTypeKind::typedef_type},
        {"enumeration", core::DataTypeKind::enumeration}, {"function_definition", core::DataTypeKind::function_definition},
        {"unknown", core::DataTypeKind::unknown}};
    const auto kind = kinds.find(model["kind"].get_ref<const std::string&>());
    if (kind == kinds.end())
        return std::unexpected(migration_entity_error("A normalized datatype has an unknown kind"));
    core::DataTypeDescriptor type;
    type.id = model["id"].get<std::string>();
    type.name = model["name"].get<std::string>();
    type.path = model.value("path", std::string{});
    type.namespace_name = model.value("namespace_name", std::string{});
    type.kind = kind->second;
    type.size = model.value("size", 0U);
    type.alignment = model.value("alignment", 0U);
    type.signed_value = model.value("signed_value", false);
    type.element_type = model.value("element_type", std::string{});
    type.element_count = model.value("element_count", 0U);
    type.declaration = model.value("declaration", std::string{});
    type.comment = model.value("comment", std::string{});
    if (model.contains("source_archive") && model["source_archive"].is_string())
        type.source_archive = model["source_archive"].get<std::string>();
    type.dynamic_type_id = model.value("dynamic_type_id", std::string{});
    if (model.contains("fields")) {
        if (!model["fields"].is_array())
            return std::unexpected(migration_entity_error("A normalized datatype field collection is invalid"));
        for (const auto& field : model["fields"]) {
            if (!field.is_object() || !field.contains("id") || !field["id"].is_string() ||
                !field.contains("name") || !field["name"].is_string() || !field.contains("type_id") ||
                !field["type_id"].is_string())
                return std::unexpected(migration_entity_error("A normalized datatype field is malformed"));
            type.fields.push_back({field["id"].get<std::string>(), field["name"].get<std::string>(),
                                   field["type_id"].get<std::string>(), field.value("offset", 0U),
                                   field.value("length", 0U), field.value("bit_offset", 0U),
                                   field.value("bit_size", 0U), field.value("ordinal", 0U),
                                   field.value("comment", std::string{})});
        }
    }
    if (model.contains("enum_values")) {
        if (!model["enum_values"].is_array())
            return std::unexpected(migration_entity_error("A normalized datatype enum collection is invalid"));
        for (const auto& value : model["enum_values"]) {
            if (!value.is_object() || !value.contains("id") || !value["id"].is_string() ||
                !value.contains("name") || !value["name"].is_string() || !value.contains("value") ||
                !value["value"].is_number_integer())
                return std::unexpected(migration_entity_error("A normalized datatype enum value is malformed"));
            type.enum_values.push_back({value["id"].get<std::string>(), value["name"].get<std::string>(),
                                        value["value"].get<std::int64_t>(), value.value("ordinal", 0U),
                                        value.value("comment", std::string{})});
        }
    }
    if (model.contains("function_signature") && model["function_signature"].is_object()) {
        const auto& source = model["function_signature"];
        if (!source.contains("return_type") || !source["return_type"].is_string() ||
            !source.contains("parameters") || !source["parameters"].is_array())
            return std::unexpected(migration_entity_error("A normalized function type signature is malformed"));
        core::DataTypeFunctionSignature signature;
        signature.return_type = source["return_type"].get<std::string>();
        signature.calling_convention = source.value("calling_convention", std::string{});
        signature.variadic = source.value("variadic", false);
        signature.no_return = source.value("no_return", false);
        signature.inline_hint = source.value("inline_hint", false);
        signature.this_call = source.value("this_call", false);
        signature.return_storage = source.value("return_storage", std::string{});
        for (const auto& parameter : source["parameters"]) {
            if (!parameter.is_object() || !parameter.contains("id") || !parameter["id"].is_string() ||
                !parameter.contains("name") || !parameter["name"].is_string() ||
                !parameter.contains("type_id") || !parameter["type_id"].is_string())
                return std::unexpected(migration_entity_error("A normalized function type parameter is malformed"));
            signature.parameters.push_back({parameter["id"].get<std::string>(), parameter["name"].get<std::string>(),
                                            parameter["type_id"].get<std::string>(), parameter.value("ordinal", 0U),
                                            parameter.value("storage", std::string{}), parameter.value("comment", std::string{})});
        }
        type.function_signature = std::move(signature);
    }
    core::resolve_data_type_field_names(type);
    return type;
}

/// Converts one normalized datatype entity to the core descriptor graph.
/// @param entity View of a type record and nested common descriptor.
/// @return Canonical type descriptor or an integrity diagnostic.
[[nodiscard]] core::Result<core::DataTypeDescriptor> promote_migration_data_type(
    const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "data_type"))
        return std::unexpected(*error);
    const auto model = entity.payload.find("model");
    if (model == entity.payload.end())
        return std::unexpected(migration_entity_error("A normalized datatype entity has no descriptor model"));
    return promote_migration_type(*model);
}

/// Converts one imported physical source record into the canonical shared file model.
/// @param entity View of a normalized generated-source file record.
/// @return Validated source file and entity memberships or an integrity diagnostic.
[[nodiscard]] core::Result<core::GeneratedSourceFile> promote_migration_generated_source_file(
    const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "generated_source_file"))
        return std::unexpected(*error);
    const auto model = entity.payload.find("model");
    if (model == entity.payload.end() || !model->is_object() || !model->contains("id") || !(*model)["id"].is_string() ||
        !model->contains("relative_path") || !(*model)["relative_path"].is_string() ||
        !model->contains("kind") || !(*model)["kind"].is_string() || !model->contains("members") ||
        !(*model)["members"].is_array())
        return std::unexpected(migration_entity_error("A normalized generated-source file is malformed"));
    core::GeneratedSourceFile file;
    file.id = (*model)["id"].get<std::string>();
    file.relative_path = (*model)["relative_path"].get<std::string>();
    const auto raw_kind = (*model)["kind"].get<std::string>();
    if (raw_kind == "header")
        file.kind = core::GeneratedSourceFileKind::header;
    else if (raw_kind == "implementation")
        file.kind = core::GeneratedSourceFileKind::implementation;
    else
        return std::unexpected(migration_entity_error("A normalized generated-source file has an unknown kind"));
    const auto raw_order = model->value("order_mode", std::string{"manual"});
    if (raw_order == "automatic")
        file.order_mode = core::GeneratedSourceOrderMode::automatic;
    else if (raw_order == "manual")
        file.order_mode = core::GeneratedSourceOrderMode::manual;
    else
        return std::unexpected(migration_entity_error("A normalized generated-source file has an unknown order mode"));
    file.sort_key = model->value("sort_key", std::string{"name"});
    file.group_by_namespace = model->value("group_by_namespace", false);
    if (model->contains("generate_masm")) {
        if (!(*model)["generate_masm"].is_boolean())
            return std::unexpected(migration_entity_error("A normalized generated-source MASM setting is invalid"));
        file.generate_masm = (*model)["generate_masm"].get<bool>();
    }
    file.revision = model->value("revision", std::uint64_t{});
    if (model->contains("namespace_order")) {
        if (!(*model)["namespace_order"].is_array())
            return std::unexpected(migration_entity_error("A normalized generated-source namespace order is invalid"));
        for (const auto& item : (*model)["namespace_order"]) {
            if (!item.is_string())
                return std::unexpected(migration_entity_error("A normalized generated-source namespace is invalid"));
            file.namespace_order.push_back(item.get<std::string>());
        }
    }
    for (const auto& member : (*model)["members"]) {
        if (!member.is_object() || !member.contains("entity_kind") || !member["entity_kind"].is_string() ||
            !member.contains("entity_id") || !member["entity_id"].is_string() ||
            !member.contains("role") || !member["role"].is_string())
            return std::unexpected(migration_entity_error("A normalized generated-source member is malformed"));
        const auto kind = core::generated_source_entity_kind_from_name(member["entity_kind"].get_ref<const std::string&>());
        const auto role = core::generated_source_entity_role_from_name(member["role"].get_ref<const std::string&>());
        if (!kind || !role)
            return std::unexpected(migration_entity_error("A normalized generated-source member has an unknown kind or role"));
        file.members.push_back({*kind, member["entity_id"].get<std::string>(), *role});
    }
    if (const auto invalid = core::validate_generated_source_file(file))
        return std::unexpected(migration_entity_error(*invalid));
    return file;
}

/// Converts one normalized instruction into the normal listing chunk instruction model.
/// @param entity View of saved address, bytes, mnemonic, operands, and flow.
/// @return Canonical listing instruction or an integrity diagnostic.
[[nodiscard]] core::Result<core::Instruction> promote_migration_instruction(
    const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "instruction"))
        return std::unexpected(*error);
    const auto& payload = entity.payload;
    if (!payload.contains("address") || !payload["address"].is_string() || !payload.contains("bytes_hex") ||
        !payload["bytes_hex"].is_string() || !payload.contains("length") || !payload["length"].is_number_unsigned() ||
        !payload.contains("mnemonic") || !payload["mnemonic"].is_string())
        return std::unexpected(migration_entity_error("A normalized instruction is missing address, bytes, or mnemonic"));
    const auto address = migration_address(payload["address"].get_ref<const std::string&>());
    const auto bytes = migration_hex_bytes(payload["bytes_hex"].get_ref<const std::string&>());
    const auto length = payload["length"].get<std::size_t>();
    if (!address || !bytes || length == 0U || length > bytes->size())
        return std::unexpected(migration_entity_error("A normalized instruction address, length, or bytes are invalid"));
    core::Instruction instruction;
    instruction.key = {core::EntityId{core::make_identifier("instruction-" + address->space.name(), address->offset)},
                       *address};
    instruction.length = length;
    instruction.bytes = core::Bytes{*bytes};
    instruction.mnemonic = payload["mnemonic"].get<std::string>();
    instruction.architecture = "unknown";
    instruction.provenance = "ghidra_gzf";
    if (payload.contains("operands") && payload["operands"].is_array()) {
        for (const auto& source_operand : payload["operands"]) {
            if (!source_operand.is_string())
                return std::unexpected(migration_entity_error("A normalized instruction operand is invalid"));
            core::InstructionOperand operand;
            operand.text = source_operand.get<std::string>();
            instruction.operands.push_back(std::move(operand));
        }
    }
    instruction.assembly = instruction.mnemonic;
    for (std::size_t index{}; index < instruction.operands.size(); ++index) {
        instruction.assembly.append(index == 0U ? " " : ", ");
        instruction.assembly.append(instruction.operands[index].text);
    }
    const auto flow = payload.value("flow_type", std::string{"FALL_THROUGH"});
    // GZF entities use the stable labels emitted by GzfEntityExtractor::flow_type_name. Keep the older
    // provider-neutral aliases as well; otherwise saved GZF branches silently become fall-through instructions,
    // breaking the canonical listing CFG and producing missing-flow warnings in decompiled functions.
    instruction.flow.kind = flow == "BRANCH" || flow == "UNCONDITIONAL_JUMP" ? core::FlowKind::branch
                            : flow == "CONDITIONAL_BRANCH" || flow == "CBRANCH" || flow == "CONDITIONAL_JUMP"
                                ? core::FlowKind::conditional_branch
                            : flow == "CONDITIONAL_CALL" ? core::FlowKind::conditional_call
                            : flow == "CALL" ? core::FlowKind::call
                            : flow == "INDIRECT_BRANCH" || flow == "COMPUTED_JUMP" ? core::FlowKind::indirect_branch
                            : flow == "INDIRECT_CALL" || flow == "COMPUTED_CALL" ? core::FlowKind::indirect_call
                            : flow == "RETURN" ? core::FlowKind::return_op
                            : core::FlowKind::none;
    instruction.flow.has_fallthrough = instruction.flow.kind != core::FlowKind::branch &&
                                       instruction.flow.kind != core::FlowKind::indirect_branch &&
                                       instruction.flow.kind != core::FlowKind::return_op;
    instruction.flow.terminal = !instruction.flow.has_fallthrough;
    if (payload.contains("flow_target") && payload["flow_target"].is_string())
        instruction.flow.target = migration_address(payload["flow_target"].get_ref<const std::string&>());
    return instruction;
}

/// Converts a saved string record into a canonical typed-data object when its source bytes were available.
/// @param entity View of normalized data item with optional decoded string content.
/// @return String object or an empty optional when source memory was unavailable.
[[nodiscard]] core::Result<std::optional<core::DataObject>> promote_migration_string(
    const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "string"))
        return std::unexpected(*error);
    const auto& payload = entity.payload;
    if (!payload.contains("string_value_status") || !payload["string_value_status"].is_string() ||
        payload["string_value_status"] != "decoded_from_saved_memory")
        return std::optional<core::DataObject>{};
    if (!payload.contains("address") || !payload["address"].is_string() || !payload.contains("string_value") ||
        !payload["string_value"].is_string() || !payload.contains("string_length") ||
        !payload["string_length"].is_number_unsigned())
        return std::unexpected(migration_entity_error("A normalized string record is malformed"));
    const auto address = migration_address(payload["address"].get_ref<const std::string&>());
    const auto length = payload["string_length"].get<std::uint64_t>();
    if (!address || length == 0U || length - 1U > std::numeric_limits<std::uint64_t>::max() - address->offset)
        return std::unexpected(migration_entity_error("A normalized string address range is invalid"));
    core::DataObject object;
    object.id = core::EntityId{std::string{entity.source_id}};
    object.range = {*address, core::Address{address->space, address->offset + length - 1U}};
    object.value = payload["string_value"].get<std::string>();
    if (object.value.empty())
        return std::optional<core::DataObject>{};
    object.display = object.value;
    object.value_state = core::FactState::present;
    object.selection = core::CandidateSelectionState::selected;
    object.string_value = true;
    object.provenance = "ghidra_gzf";
    if (payload.contains("data_type_id") && payload["data_type_id"].is_string()) {
        object.type = core::DataTypeId{payload["data_type_id"].get<std::string>()};
        object.type_state = core::FactState::present;
    }
    return std::optional<core::DataObject>{std::move(object)};
}

/// Converts one saved Ghidra Data row into its address-backed typed object.
/// @param entity View of source address, canonical datatype identity, and fixed source extent.
/// @return Typed object, or no object for string rows which are imported through the decoded-string family.
[[nodiscard]] core::Result<std::optional<core::DataObject>> promote_migration_defined_data(
    const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "defined_data"))
        return std::unexpected(*error);
    const auto& payload = entity.payload;
    if (payload.value("is_string_data", false))
        return std::optional<core::DataObject>{};
    if (!payload.contains("address") || !payload["address"].is_string() ||
        !payload.contains("data_type_id") || !payload["data_type_id"].is_string() ||
        payload["data_type_id"].get_ref<const std::string&>().empty())
        return std::optional<core::DataObject>{};
    const auto address = migration_address(payload["address"].get_ref<const std::string&>());
    if (!address)
        return std::unexpected(migration_entity_error("A normalized defined-data address is invalid"));
    auto length = payload.value("byte_length", std::uint32_t{});
    // The canonical type descriptor supplies the exact listing extent if this source ID was beyond the bounded
    // extractor lookup. Retain the source root at a minimum one-byte range so it remains address-queryable.
    length = std::max<std::uint32_t>(length, 1U);
    if (static_cast<std::uint64_t>(length - 1U) > std::numeric_limits<std::uint64_t>::max() - address->offset)
        return std::unexpected(migration_entity_error("A normalized defined-data range overflows its address space"));
    core::DataObject object;
    object.id = core::EntityId{std::string{entity.source_id}};
    object.range = {*address, core::Address{address->space, address->offset + length - 1U}};
    object.type = core::DataTypeId{payload["data_type_id"].get<std::string>()};
    object.type_state = core::FactState::present;
    object.display = payload.value("data_type_name", std::string{});
    object.selection = core::CandidateSelectionState::selected;
    object.provenance = "ghidra_gzf";
    return std::optional<core::DataObject>{std::move(object)};
}

/// Converts one normalized reference to the existing canonical reference model.
/// @param entity View of provider-neutral source/target reference and provenance.
/// @return Typed reference or an integrity diagnostic.
[[nodiscard]] core::Result<core::Reference> promote_migration_reference(
    const MigrationEntityView& entity) {
    if (const auto error = validate_migration_entity(entity, "reference"))
        return std::unexpected(*error);
    const auto& payload = entity.payload;
    if (!payload.contains("source_address") || !payload["source_address"].is_string() ||
        !payload.contains("kind") || !payload["kind"].is_string())
        return std::unexpected(migration_entity_error("A normalized reference is missing its source or kind"));
    const auto source = migration_reference_address(payload["source_address"].get_ref<const std::string&>());
    if (!source)
        return std::unexpected(migration_entity_error("A normalized reference source address is invalid"));
    core::Reference reference;
    reference.id = core::EntityId{std::string{entity.source_id}};
    reference.source = *source;
    const auto kind = payload["kind"].get<std::string>();
    static const std::map<std::string_view, core::ReferenceKind> kinds{
        {"fallthrough", core::ReferenceKind::fallthrough}, {"conditional_jump", core::ReferenceKind::conditional_jump},
        {"unconditional_jump", core::ReferenceKind::unconditional_jump}, {"conditional_call", core::ReferenceKind::conditional_call},
        {"unconditional_call", core::ReferenceKind::unconditional_call}, {"computed_jump", core::ReferenceKind::computed_jump},
        {"computed_call", core::ReferenceKind::computed_call}, {"indirection", core::ReferenceKind::indirection},
        {"read", core::ReferenceKind::read}, {"write", core::ReferenceKind::write},
        {"read_write", core::ReferenceKind::read_write}, {"read_indirect", core::ReferenceKind::read_indirect},
        {"write_indirect", core::ReferenceKind::write_indirect}, {"read_write_indirect", core::ReferenceKind::read_write_indirect},
        {"external_reference", core::ReferenceKind::external_reference}, {"data_indirect", core::ReferenceKind::data_indirect},
        {"parameter", core::ReferenceKind::parameter}, {"data", core::ReferenceKind::data}};
    if (const auto found = kinds.find(kind); found != kinds.end())
        reference.kind = found->second;
    if (payload.contains("target_address") && payload["target_address"].is_string())
        reference.target = migration_reference_address(payload["target_address"].get_ref<const std::string&>());
    if (payload.contains("target_entity") && payload["target_entity"].is_string())
        reference.target_entity = core::EntityId{payload["target_entity"].get<std::string>()};
    const auto origin = payload.value("origin", std::string{});
    reference.origin = origin == "user_defined" ? core::ReferenceOrigin::user_defined
                       : origin == "imported" ? core::ReferenceOrigin::imported
                       : origin == "ai" ? core::ReferenceOrigin::ai
                       : origin == "default" ? core::ReferenceOrigin::default_origin
                       : core::ReferenceOrigin::analysis;
    const auto location = payload.value("location_kind", std::string{});
    reference.location_kind = location == "external" ? core::ReferenceLocationKind::external
                              : location == "offset_memory" ? core::ReferenceLocationKind::offset_memory
                              : location == "shifted_memory" ? core::ReferenceLocationKind::shifted_memory
                              : location == "stack" ? core::ReferenceLocationKind::stack
                              : location == "register" ? core::ReferenceLocationKind::register_location
                              : core::ReferenceLocationKind::memory;
    const auto access = payload.value("access", std::string{});
    reference.access = access == "read" ? core::ReferenceAccess::read
                       : access == "write" ? core::ReferenceAccess::write
                       : access == "read_write" ? core::ReferenceAccess::read_write
                       : core::ReferenceAccess::unspecified;
    reference.primary = payload.value("primary", false);
    reference.source_reference = payload.value("source_reference", false);
    reference.external = payload.value("external", false);
    reference.entry_point = payload.value("entry_point", false);
    if (payload.contains("operand_index") && payload["operand_index"].is_number_unsigned())
        reference.operand_index = payload["operand_index"].get<std::uint32_t>();
    if (payload.contains("offset") && payload["offset"].is_number_integer())
        reference.offset = payload["offset"].get<std::int64_t>();
    if (payload.contains("shift") && payload["shift"].is_number_unsigned())
        reference.shift = payload["shift"].get<std::uint32_t>();
    reference.provenance = payload.value("provenance", std::string{"ghidra_gzf"});
    return reference;
}

/// Holds one normalized stream entity after its payload has been parsed and its typed value promoted.
using PromotedMigrationEntity =
    std::variant<std::monostate, core::Instruction, core::FunctionSnapshot, core::Symbol,
                 core::DataTypeDescriptor, core::GeneratedSourceFile, std::optional<core::DataObject>, core::Reference,
                 core::ListingBookmark>;

struct PreparedMigrationEntity final {
    /// Source family is retained so the ordered importer can preserve reference and instruction grouping.
    std::string kind;
    /// Canonical value created by the parallel normalization stage, or monostate for unsupported metadata records.
    PromotedMigrationEntity value;
    /// Exact schema or conversion failure discovered before the importer mutates project state.
    std::optional<core::Error> error;
    /// Function event serialized by the normalization worker so ordered materialization only queues its bytes.
    std::optional<core::events::EventDraft> prepared_function_event;
    /// Bookmark event serialized by the normalization worker so ordered import only queues its bytes.
    std::optional<core::events::EventDraft> prepared_bookmark_event;
    /// Stable stage label retained for failure telemetry.
    std::string failure_stage;
    /// Source envelope position used to move a typed reference batch after workers finish.
    std::size_t source_index{};
    /// Typed references stay in the bounded input envelope until ordered materialization.
    bool typed_reference_batch{};
    /// Typed instructions stay in the bounded input envelope until ordered chunk publication.
    bool typed_instruction_batch{};
    /// Typed initialized memory ranges remain in the bounded source batch until object publication.
    bool typed_memory_region{};
};

/// Serializes one promoted function while it is still on the bounded normalization worker set.
/// @param prepared Normalized migration record with its typed function snapshot.
/// @param project Project identity assigned to the eventual event.
/// @param correlation Migration operation correlation shared by the complete import.
/// @return Success after replacing the transient snapshot with its canonical event draft.
[[nodiscard]] core::Result<void> prepare_function_event(PreparedMigrationEntity& prepared,
                                                        const core::ProjectId& project,
                                                        const core::CorrelationId& correlation) {
    if (prepared.kind != "function")
        return {};
    auto* function = std::get_if<core::FunctionSnapshot>(&prepared.value);
    if (function == nullptr)
        return std::unexpected(migration_entity_error("A normalized function has no typed snapshot"));
    prepared.prepared_function_event = core::events::function_state_changed(project, *function, correlation);
    prepared.value = std::monostate{};
    return {};
}

/// Serializes one promoted bookmark on the bounded migration worker set.
[[nodiscard]] core::Result<void> prepare_bookmark_event(PreparedMigrationEntity& prepared,
                                                       const core::ProjectId& project,
                                                       const core::CorrelationId& correlation) {
    if (prepared.kind != "bookmark")
        return {};
    auto* bookmark = std::get_if<core::ListingBookmark>(&prepared.value);
    if (bookmark == nullptr)
        return std::unexpected(migration_entity_error("A normalized bookmark has no typed snapshot"));
    prepared.prepared_bookmark_event = core::events::bookmark_state_changed(
        project, *bookmark, correlation, "project-migrator.ghidra-gzf");
    prepared.value = std::monostate{};
    return {};
}

/// Parses and promotes one independent migration record without touching ordered project state.
/// @param source Provider-neutral migration entity borrowed from the bounded caller-owned work batch.
/// @param format_id Provider identity used when validating normalized function prototypes.
/// @return A promoted canonical value, an intentionally unsupported value, or a stage-tagged validation error.
[[nodiscard]] PreparedMigrationEntity prepare_migration_entity(
    const core::contracts::MigrationEntity& source, std::string_view format_id, std::size_t source_index = 0U) {
    PreparedMigrationEntity prepared;
    prepared.kind = source.kind;
    prepared.source_index = source_index;
    if (source.memory_region) {
        const auto& imported = *source.memory_region;
        const auto& region = imported.region;
        if (source.kind != "memory_bytes" || source.source_id.empty() || !source.payload_json.empty() ||
            !source.reference_batch.empty() || !source.instruction_batch.empty() || region.id.empty() ||
            region.range.start.space.empty() || region.range.start.space != region.range.end.space ||
            region.range.end.offset < region.range.start.offset || !region.initialized || imported.bytes.empty() ||
            region.range.end.offset - region.range.start.offset == std::numeric_limits<std::uint64_t>::max() ||
            region.range.end.offset - region.range.start.offset + 1U != imported.bytes.size()) {
            prepared.error = migration_entity_error(
                "A typed migration memory region has an invalid identity, range, or byte extent");
            prepared.failure_stage = "validate_memory_region";
            return prepared;
        }
        prepared.typed_memory_region = true;
        return prepared;
    }
    if (!source.instruction_batch.empty()) {
        if (source.kind != "instruction" || !source.reference_batch.empty() || !source.source_id.empty() ||
            !source.payload_json.empty() ||
            source.instruction_batch.size() > core::contracts::maximum_migration_instruction_batch_rows) {
            prepared.error = migration_entity_error(
                "A typed migration instruction batch exceeds its row budget or has an invalid envelope");
            prepared.failure_stage = "validate_instruction_batch";
            return prepared;
        }
        std::optional<core::Address> previous_address;
        for (const auto& instruction : source.instruction_batch) {
            if (instruction.key.entity.empty() || instruction.key.address.space.empty() || instruction.length == 0U ||
                instruction.length > instruction.bytes.size() || instruction.mnemonic.empty() ||
                (previous_address && instruction.key.address <= *previous_address)) {
                prepared.error = migration_entity_error(
                    "A typed migration instruction batch contains an invalid or unordered instruction");
                prepared.failure_stage = "validate_instruction_batch";
                return prepared;
            }
            previous_address = instruction.key.address;
        }
        prepared.typed_instruction_batch = true;
        return prepared;
    }
    if (!source.reference_batch.empty() && source.kind != "reference") {
        prepared.error = migration_entity_error(
            "A typed migration reference batch cannot be attached to a non-reference entity");
        prepared.failure_stage = "validate_reference_batch";
        return prepared;
    }
    if (source.kind == "reference" && !source.reference_batch.empty()) {
        if (!source.instruction_batch.empty() ||
            source.reference_batch.size() > core::contracts::maximum_migration_reference_batch_rows ||
            source.source_id.empty() || !source.payload_json.empty()) {
            prepared.error = migration_entity_error(
                "A typed migration reference batch exceeds its row budget or has an invalid envelope");
            prepared.failure_stage = "validate_reference_batch";
            return prepared;
        }
        prepared.typed_reference_batch = true;
        return prepared;
    }
    const bool supported = source.kind == "instruction" || source.kind == "function" || source.kind == "symbol" ||
                           source.kind == "defined_data" ||
                           source.kind == "data_type" || source.kind == "generated_source_file" ||
                           source.kind == "string" || source.kind == "reference" || source.kind == "bookmark";
    if (!supported)
        return prepared;

    nlohmann::json payload;
    try {
        payload = nlohmann::json::parse(source.payload_json);
    } catch (const nlohmann::json::exception&) {
        prepared.error = core::Error::make(
            core::DiagnosticCode::event_corrupt, "A migration entity contains malformed JSON payload data");
        prepared.failure_stage = "parse_entity_payload";
        return prepared;
    }
    if (!payload.is_object()) {
        prepared.error = core::Error::make(
            core::DiagnosticCode::event_corrupt, "A migration entity payload must be a JSON object");
        prepared.failure_stage = "validate_entity_payload";
        return prepared;
    }

    const auto& kind = source.kind;
    const MigrationEntityView entity{kind, source.source_id, payload};
    const auto fail = [&](const core::Error& error, std::string stage) {
        prepared.error = error;
        prepared.failure_stage = std::move(stage);
        return std::move(prepared);
    };
    if (kind == "instruction") {
        auto promoted = promote_migration_instruction(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_instruction");
        prepared.value = std::move(*promoted);
    } else if (kind == "function") {
        auto promoted = promote_migration_function(entity, format_id);
        if (!promoted)
            return fail(promoted.error(), "decode_function");
        prepared.value = std::move(*promoted);
    } else if (kind == "symbol") {
        auto promoted = promote_migration_symbol(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_symbol");
        prepared.value = std::move(*promoted);
    } else if (kind == "data_type") {
        auto promoted = promote_migration_data_type(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_data_type");
        prepared.value = std::move(*promoted);
    } else if (kind == "generated_source_file") {
        auto promoted = promote_migration_generated_source_file(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_generated_source_file");
        prepared.value = std::move(*promoted);
    } else if (kind == "string") {
        auto promoted = promote_migration_string(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_string");
        prepared.value = std::move(*promoted);
    } else if (kind == "defined_data") {
        auto promoted = promote_migration_defined_data(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_defined_data");
        prepared.value = std::move(*promoted);
    } else if (kind == "reference") {
        auto promoted = promote_migration_reference(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_reference");
        prepared.value = std::move(*promoted);
    } else if (kind == "bookmark") {
        auto promoted = promote_migration_bookmark(entity);
        if (!promoted)
            return fail(promoted.error(), "decode_bookmark");
        prepared.value = std::move(*promoted);
    }
    return prepared;
}

struct MigrationNormalizationWorkerBatch final {
    /// Typed records remain ordered within this worker's contiguous snapshot range.
    std::vector<PreparedMigrationEntity> records;
    /// First malformed or unsupported typed record stops this worker's range.
    std::optional<core::Error> error;
    /// Stage label associated with the first error in this range.
    std::string failure_stage;
    /// Work duration for aggregate worker utilization telemetry.
    std::uint64_t worker_duration_ms{};
    /// Entity bytes assigned to this worker in the current bounded batch.
    std::uint64_t input_bytes{};
    /// Serialized function-event bytes produced by this worker before ordered materialization.
    std::uint64_t function_event_bytes{};
    /// Function events serialized by this worker before ordered materialization.
    std::uint64_t function_event_count{};
    /// Wall time spent serializing function events on this worker.
    std::uint64_t function_event_preparation_ms{};
};

/// Runs bounded migration record normalization on a small private worker set, independent of project locks and queues.
class MigrationNormalizationPool final {
public:
    /// Starts the fixed worker set used for the lifetime of one migration import.
    /// @param worker_count Maximum concurrent normalizers retained by this one import.
    /// @param project_id Project identity attached to worker spans.
    explicit MigrationNormalizationPool(std::size_t worker_count, std::string project_id,
                                         core::ProjectId project, core::CorrelationId correlation)
        : worker_count_(std::max<std::size_t>(1U, worker_count)), project_id_(std::move(project_id)),
          project_(std::move(project)), correlation_(std::move(correlation)),
          results_(worker_count_) {
        workers_.reserve(worker_count_);
        try {
            for (std::size_t index{}; index < worker_count_; ++index)
                workers_.emplace_back([this, index] { worker_loop(index); });
        } catch (...) {
            {
                std::scoped_lock lock{mutex_};
                stopping_ = true;
            }
            ready_.notify_all();
            workers_.clear();
            throw;
        }
    }

    /// Stops the private workers after releasing any thread waiting for a new bounded batch.
    ~MigrationNormalizationPool() {
        {
            std::scoped_lock lock{mutex_};
            stopping_ = true;
        }
        ready_.notify_all();
        workers_.clear();
    }

    /// Divides one bounded entity batch into stable contiguous ranges and waits for each typed conversion to finish.
    /// @param entities Caller-owned entities that remain unchanged until every worker returns.
    /// @param accounted_bytes One precomputed owned-memory estimate per entity, captured while the batch is assembled.
    /// @param entity_count Number of initialized entities at the start of `entities`.
    /// @param format_id Provider identity used by normalized function validation.
    /// @param batch_index One-based batch index used for correlated worker traces.
    /// @param context Migration RPC context inherited by all bounded worker spans.
    /// @return Worker results in source order, or a shutdown diagnostic.
    [[nodiscard]] core::Result<std::vector<std::shared_ptr<MigrationNormalizationWorkerBatch>>>
    normalize(const std::vector<core::contracts::MigrationEntity>& entities,
              const std::vector<std::uint64_t>& accounted_bytes, std::size_t entity_count, std::string format_id,
              std::uint64_t batch_index, recode::observability::telemetry::ContextSnapshot context) {
        if (entity_count > accounted_bytes.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Migration normalization is missing a precomputed entity-size estimate"));
        const auto active_worker_count = std::min(worker_count_, entity_count);
        if (active_worker_count == 0U)
            return std::vector<std::shared_ptr<MigrationNormalizationWorkerBatch>>{};
        {
            std::scoped_lock lock{mutex_};
            if (stopping_ || pending_workers_ != 0U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "The migration normalization workers are not ready for another batch"));
            try {
                // Clear the prior generation before allocating this generation's result slots. Resetting after
                // allocation leaves every active worker with a null result and can crash during promotion.
                for (auto& result : results_)
                    result.reset();
                for (std::size_t index{}; index < active_worker_count; ++index)
                    results_[index] = std::make_shared<MigrationNormalizationWorkerBatch>();
            } catch (const std::exception& error) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Migration normalization could not allocate its bounded worker batches", error.what()));
            }
            entities_ = &entities;
            accounted_bytes_ = &accounted_bytes;
            entity_count_ = entity_count;
            format_id_ = std::move(format_id);
            batch_index_ = batch_index;
            context_ = std::move(context);
            active_worker_count_ = active_worker_count;
            pending_workers_ = active_worker_count;
            ++generation_;
        }
        ready_.notify_all();
        {
            std::unique_lock lock{mutex_};
            finished_.wait(lock, [&] { return stopping_ || pending_workers_ == 0U; });
            if (stopping_)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable, "Migration normalization stopped before batch completion"));
            entities_ = nullptr;
            accounted_bytes_ = nullptr;
            std::vector<std::shared_ptr<MigrationNormalizationWorkerBatch>> completed;
            completed.reserve(active_worker_count_);
            for (std::size_t index{}; index < active_worker_count_; ++index)
                completed.push_back(std::move(results_[index]));
            return completed;
        }
    }

    /// Returns the fixed number of dedicated workers available to one migration.
    [[nodiscard]] std::size_t worker_count() const noexcept {
        return worker_count_;
    }

private:
    /// Waits for each generation, promotes its disjoint record range, and publishes the result to the batch caller.
    void worker_loop(std::size_t worker_index) {
        std::uint64_t observed_generation{};
        while (true) {
            const std::vector<core::contracts::MigrationEntity>* entities{};
            const std::vector<std::uint64_t>* accounted_bytes{};
            std::size_t first{};
            std::size_t last{};
            std::string_view format_id;
            std::uint64_t batch_index{};
            recode::observability::telemetry::ContextSnapshot context;
            {
                std::unique_lock lock{mutex_};
                ready_.wait(lock, [&] { return stopping_ || generation_ != observed_generation; });
                if (stopping_)
                    return;
                observed_generation = generation_;
                if (worker_index >= active_worker_count_)
                    continue;
                entities = entities_;
                accounted_bytes = accounted_bytes_;
                first = entity_count_ * worker_index / active_worker_count_;
                last = entity_count_ * (worker_index + 1U) / active_worker_count_;
                format_id = format_id_;
                batch_index = batch_index_;
                context = context_;
            }

            std::shared_ptr<MigrationNormalizationWorkerBatch> result;
            {
                std::scoped_lock lock{mutex_};
                result = results_[worker_index];
            }
            recode::observability::telemetry::ContextScope active_context{std::move(context)};
            recode::observability::telemetry::Span span{
                "project.migration.normalize_worker", recode::observability::telemetry::current_operation_id(),
                recode::observability::telemetry::SpanKind::internal, "project"};
            span.attribute("recode.project.id", project_id_);
            span.attribute("recode.migration.batch.index", static_cast<std::int64_t>(batch_index));
            span.attribute("recode.migration.worker.index", static_cast<std::int64_t>(worker_index));
            const auto started = std::chrono::steady_clock::now();
            std::uint64_t input_records{};
            try {
                result->records.reserve(last - first);
                for (std::size_t index = first; index < last; ++index) {
                    const auto& entity = (*entities)[index];
                    const auto record_count = static_cast<std::uint64_t>(entity.record_count());
                    input_records = record_count > std::numeric_limits<std::uint64_t>::max() - input_records
                                        ? std::numeric_limits<std::uint64_t>::max()
                                        : input_records + record_count;
                    const auto entity_bytes = (*accounted_bytes)[index];
                    result->input_bytes = entity_bytes > std::numeric_limits<std::uint64_t>::max() - result->input_bytes
                                              ? std::numeric_limits<std::uint64_t>::max()
                                              : result->input_bytes + entity_bytes;
                    auto prepared = prepare_migration_entity(entity, format_id, index);
                    if (prepared.error) {
                        result->error = std::move(prepared.error);
                        result->failure_stage = std::move(prepared.failure_stage);
                        break;
                    }
                    const auto event_started = std::chrono::steady_clock::now();
                    const auto function_event = prepare_function_event(prepared, project_, correlation_);
                    result->function_event_preparation_ms += static_cast<std::uint64_t>(
                        std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - event_started)
                            .count());
                    if (!function_event) {
                        result->error = function_event.error();
                        result->failure_stage = "encode_function_event";
                        break;
                    }
                    const auto bookmark_event = prepare_bookmark_event(prepared, project_, correlation_);
                    if (!bookmark_event) {
                        result->error = bookmark_event.error();
                        result->failure_stage = "encode_bookmark_event";
                        break;
                    }
                    if (prepared.prepared_function_event) {
                        const auto payload_bytes = static_cast<std::uint64_t>(
                            prepared.prepared_function_event->payload.size());
                        result->function_event_bytes = payload_bytes >
                                std::numeric_limits<std::uint64_t>::max() - result->function_event_bytes
                            ? std::numeric_limits<std::uint64_t>::max()
                            : result->function_event_bytes + payload_bytes;
                        ++result->function_event_count;
                    }
                    result->records.push_back(std::move(prepared));
                }
            } catch (const std::exception& error) {
                result->error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "A migration normalization worker could not prepare its record range", error.what());
                result->failure_stage = "normalize_worker_exception";
            } catch (...) {
                result->error = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "A migration normalization worker failed with an unknown exception");
                result->failure_stage = "normalize_worker_exception";
            }
            result->worker_duration_ms = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started)
                    .count());
            std::uint64_t output_records{};
            for (const auto& record : result->records) {
                const auto count = static_cast<std::uint64_t>((*entities)[record.source_index].record_count());
                output_records = count > std::numeric_limits<std::uint64_t>::max() - output_records
                                     ? std::numeric_limits<std::uint64_t>::max()
                                     : output_records + count;
            }
            span.attribute("recode.migration.worker.input_records", static_cast<std::int64_t>(input_records));
            span.attribute("recode.migration.worker.output_records", static_cast<std::int64_t>(output_records));
            span.attribute("recode.migration.worker.input_bytes", static_cast<std::int64_t>(result->input_bytes));
            span.attribute("recode.migration.worker.function_event_count",
                           static_cast<std::int64_t>(result->function_event_count));
            span.attribute("recode.migration.worker.function_event_bytes",
                           static_cast<std::int64_t>(std::min<std::uint64_t>(
                               result->function_event_bytes,
                               static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            span.attribute("recode.migration.worker.function_event_preparation_ms",
                           static_cast<std::int64_t>(std::min<std::uint64_t>(
                               result->function_event_preparation_ms,
                               static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
            span.attribute("recode.migration.worker.duration_ms",
                           static_cast<std::int64_t>(result->worker_duration_ms));
            if (result->error)
                span.fail(*result->error, result->failure_stage);
            else
                span.result("normalized");
            {
                std::scoped_lock lock{mutex_};
                results_[worker_index] = std::move(result);
                --pending_workers_;
                if (pending_workers_ == 0U)
                    finished_.notify_one();
            }
        }
    }

    /// Fixed worker count configured once for this import.
    const std::size_t worker_count_;
    /// Project identity included in worker spans without retaining the session itself.
    const std::string project_id_;
    /// Project identity copied once for thread-safe event serialization inside workers.
    const core::ProjectId project_;
    /// Migration correlation copied once for thread-safe event serialization inside workers.
    const core::CorrelationId correlation_;
    /// Guards generation state and the current borrowed batch.
    std::mutex mutex_;
    /// Wakes workers when a new bounded batch is published or shutdown begins.
    std::condition_variable ready_;
    /// Wakes the importer after every worker in the current batch has completed.
    std::condition_variable finished_;
    /// Private worker threads that are destroyed with the import operation.
    std::vector<std::jthread> workers_;
    /// True after the importer begins pool shutdown.
    bool stopping_{};
    /// Monotonically increasing batch generation observed by every worker.
    std::uint64_t generation_{};
    /// Borrowed line batch, valid only while `pending_workers_` is nonzero.
    const std::vector<core::contracts::MigrationEntity>* entities_{};
    /// Parallel bounded byte estimates avoid rescanning typed instruction payloads in each normalization worker.
    const std::vector<std::uint64_t>* accounted_bytes_{};
    /// Number of initialized source lines in the borrowed batch.
    std::size_t entity_count_{};
    /// Active worker count for the current batch; remaining private workers skip that generation.
    std::size_t active_worker_count_{};
    /// Number of current worker ranges that have not yet published their result.
    std::size_t pending_workers_{};
    /// Source provider identity copied once per batch.
    std::string format_id_;
    /// Current batch index included in worker spans.
    std::uint64_t batch_index_{};
    /// Telemetry context captured from the migration batch span.
    recode::observability::telemetry::ContextSnapshot context_;
    /// One result slot per fixed worker avoids allocations while publishing worker completion.
    std::vector<std::shared_ptr<MigrationNormalizationWorkerBatch>> results_;
};

/// Version of the dependency evidence extracted from each completed function snapshot.
inline constexpr std::uint32_t dependency_extractor_version{2U};

/// Carries native artifact behavior that affects the current function task generation.
struct DurableTaskOptions final {
    /// Forces the native provider to run even if the same input fingerprint already has a durable artifact.
    bool force_native_decompilation{};
    /// Source overlay generation used to fence stale generated-source publication without changing project revision.
    std::uint64_t source_overlay_revision{};
    /// Legacy exclusive durable-source watermark accepted when recovering older queued children.
    std::int64_t artifact_source_run_id_exclusive_ceiling{};
};

/// Durable mutation scope for the unified source-refresh coordinator.
struct SourceRefreshImpactTask final {
    std::vector<recode::runtime::decompilation_index::DependencyKey> keys;
    std::vector<std::string> direct_function_seeds;
    std::vector<recode::core::SourceFileIdentity> include_file_seeds;
    std::vector<recode::core::SourceFileIdentity> source_file_seeds;
    DurableTaskOptions options;
    std::int32_t priority{20};
    bool restart_existing_tasks{};
    /// When false, publish current C++ link identities without scheduling dependent MASM companions again.
    bool regenerate_masm_companions{true};
    /// Skips source-file publication and sends only the selected C++ owners/section parts to MASM publishers.
    bool masm_only{};
    /// Defers companion scheduling until every selected source file has published its C++ linkage metadata.
    /// This mode is used when a MASM task first discovers missing referenced-function identities.
    bool parallel_masm_companions{true};
    std::uint64_t project_revision{};
    std::uint64_t worklist_run_id{};
    std::string function_discovery_cursor;
    std::string function_work_cursor;
    std::vector<std::string> page_functions;
    bool function_seeds_staged{};
    bool function_discovery_complete{};
    bool functions_complete{};
    bool function_page_enqueued{};
    std::uint64_t discovered_functions{};
    std::uint64_t completed_functions{};
    std::uint64_t function_error_count{};
    bool function_coverage_incomplete{};
    recode::core::SourceFileIdentity entity_file_cursor;
    recode::core::SourceFileIdentity include_file_cursor;
    recode::core::SourceFileIdentity pending_file_cursor;
    recode::core::SourceFileIdentity file_work_cursor;
    std::vector<recode::core::SourceFileIdentity> page_source_files;
    /// Exact targeted MASM section task keys admitted for the current source-file page.
    std::vector<std::string> page_masm_section_resource_keys;
    bool source_file_seeds_staged{};
    bool source_file_seeds_enqueued{};
    bool entity_file_discovery_complete{};
    bool include_file_discovery_complete{};
    bool pending_file_discovery_started{};
    bool pending_file_discovery_complete{};
    bool source_files_complete{};
    bool source_file_page_enqueued{};
    bool masm_companions_complete{};
    std::uint64_t discovered_source_files{};
    std::uint64_t completed_source_files{};
    std::uint64_t source_file_error_count{};
    bool source_file_coverage_incomplete{};
};

/// Carries one tagged stable owner identity to the source layer for full-file regeneration.
struct RegenerateSourceFileTask final {
    /// Generated-file owner whose current membership and dependencies must be re-read.
    recode::core::SourceFileIdentity identity;
    /// Coordinator run used only to share immutable source text across this file pair.
    std::uint64_t source_cache_generation_id{};
    /// Approximate output size in 64 KiB work units, computed from file metadata only.
    std::uint32_t estimated_work_units{1U};
    /// Keeps MASM out of the C++ publisher so the task dispatcher can enqueue a companion as soon as this file is ready.
    bool defer_masm_companion{};
    /// Requests one independent MASM task immediately after this file's C++ publication succeeds.
    bool enqueue_masm_companion_after_source{};
    /// Source overlay revision used to give the companion task the same materialized-input identity as its C++ task.
    std::uint64_t companion_source_overlay_revision{};
    /// Whether a matching failed companion task may be retried for this source refresh.
    bool companion_restart_if_terminal{};
    /// Force token that fences the companion task to the same full source refresh as its C++ task.
    std::uint64_t companion_forced_generation_id{};
    /// Preserves the coordinator's source-task scheduling priority for its paired MASM task.
    std::int32_t companion_priority{100};
    /// Lets a Decompile All coordinator own missing-linkage refreshes instead of spawning one refresh per companion.
    bool defer_companion_dependency_refresh{};
};

/// Carries one generated implementation identity to its bounded post-publication MASM companion task.
struct RegenerateMasmCompanionTask final {
    recode::core::SourceFileIdentity identity;
    std::uint32_t estimated_work_units{1U};
    /// Persists that missing referenced C++ link identities already have a source-only refresh in flight.
    bool source_dependencies_refresh_requested{};
};

/// Carries one immutable mapped-section identity to the standalone MASM data-section publisher.
struct RegenerateMasmDataSectionTask final {
    recode::core::MemoryRegion region;
    std::string artifact_name;
    std::uint64_t source_overlay_revision{};
    std::optional<std::pair<std::uint64_t, std::uint64_t>> part_range;
    std::uint32_t part_index{};
    std::uint32_t part_count{};
    std::uint64_t planned_revision{};
    std::string plan_id;
    /// One-based parts selected by semantic source dependencies; empty requests the entire section.
    std::vector<std::uint32_t> requested_part_indices;
    /// Exact child parts admitted by the current plan; persisted so a targeted coordinator waits only on its children.
    std::vector<std::uint32_t> planned_part_indices;
    /// Whether the coordinator must validate the full chain and clean up stale parts after selected children complete.
    bool finalize_chain{};
    /// Full-regeneration watermark propagated to every generated include part.
    std::uint64_t regeneration_generation{};
};

/// Carries one renamed symbol address to the bounded background section-dependency fan-out task.
struct RefreshMasmDataSectionsForSymbolTask final {
    recode::core::Address address;
};

/// Coalesces one broad section-catalog refresh request into the background MASM worker lane.
struct RefreshMasmDataSectionInventoryTask final {
    std::uint64_t source_overlay_revision{};
    /// Nonzero for an explicit full regeneration; prevents unchanged section fingerprints from being reused.
    std::uint64_t regeneration_generation{};
};

/// Checks the common memory eligibility for an assembler section provider.
/// @param region Mapped range from the pinned memory catalog.
/// @return Whether the range is initialized, readable, non-executable, named and well-formed.
[[nodiscard]] bool is_masm_data_like_region(const core::MemoryRegion& region) noexcept {
    return region.initialized && region.permissions.readable && !region.permissions.executable &&
           region.range.start.space == region.range.end.space &&
           region.range.start.offset <= region.range.end.offset && !region.name.empty();
}

/// Recognizes the initialized virtual tail after a file-backed PE data range, not synthetic archive memory.
/// @param tail Candidate non-file-backed range.
/// @param parent Neighbor that ends immediately before it in the same image section.
/// @return True when the two compatible ranges form a contiguous section with retained bytes.
[[nodiscard]] bool is_masm_data_region_tail(const core::MemoryRegion& tail, const core::MemoryRegion& parent) noexcept {
    return !tail.file_backed && parent.file_backed && !parent.headers && is_masm_data_like_region(tail) &&
           is_masm_data_like_region(parent) && tail.name == parent.name &&
           tail.permissions.writable == parent.permissions.writable && tail.range.start.offset != 0U &&
           tail.range.start.space == parent.range.end.space &&
           parent.range.end.offset == tail.range.start.offset - 1U && !tail.content_object_id.empty();
}

/// Builds the bounded catalog index used to admit file-backed sections and their virtual tails.
/// @param regions Stable mapped-region snapshot retained by the section scheduler.
/// @return Selected regions sorted by their start address for dependency lookups.
[[nodiscard]] std::vector<const core::MemoryRegion*> masm_data_regions(std::span<const core::MemoryRegion> regions) {
    std::map<core::Address, const core::MemoryRegion*> file_backed_ends;
    std::vector<const core::MemoryRegion*> selected;
    for (const auto& region : regions) {
        if (!region.file_backed || !is_masm_data_like_region(region))
            continue;
        file_backed_ends.try_emplace(region.range.end, &region);
        selected.push_back(&region);
    }
    for (const auto& region : regions) {
        if (region.file_backed || region.range.start.offset == 0U)
            continue;
        const auto parent = file_backed_ends.find({region.range.start.space, region.range.start.offset - 1U});
        if (parent != file_backed_ends.end() && is_masm_data_region_tail(region, *parent->second))
            selected.push_back(&region);
    }
    std::ranges::sort(selected, {}, [](const auto* region) { return region->range.start; });
    return selected;
}

/// Stores the bounded cursor and current function page for the persistent project-wide decompilation task.
struct DecompileAllFunctionsTask final {
    std::uint64_t project_revision{};
    std::uint64_t worklist_run_id{};
    std::uint64_t completed_functions{};
    std::uint64_t total_functions{};
    std::string cursor;
    std::string page_start;
    std::string page_end;
    std::vector<recode::runtime::decompilation_index::DecompilationFunction> page_functions;
    bool page_enqueued{};
    bool force_all{};
    bool source_only{};
    /// Full-regeneration mode that republishes only MASM companions and PE-section artifacts.
    bool masm_only{};
    /// Full-regeneration mode that republishes only function MASM companions, excluding PE-section artifacts.
    bool function_asm_only{};
    bool function_scan_complete{};
    /// Cursor for the bounded pass that prepares files for already-current artifacts too.
    std::string source_layout_cursor;
    /// Becomes true after every current local function artifact has had its source ownership checked.
    bool source_layout_scan_complete{};
    recode::core::SourceFileIdentity source_file_cursor;
    std::vector<recode::core::SourceFileIdentity> page_source_files;
    bool source_file_page_enqueued{};
    std::uint64_t completed_source_files{};
    std::uint64_t failed_source_files{};
    bool source_files_complete{};
    bool masm_companions_complete{};
    bool masm_sections_enqueued{};
    bool shared_headers_enqueued{};
    /// Source run watermark frozen before the first function page is admitted.
    std::int64_t artifact_source_run_id_exclusive_ceiling{};
};

/// Stores a restart-safe bounded cursor and one page of shared project headers for the source-refresh coordinator.
struct ProjectHeadersTask final {
    std::uint64_t project_revision{};
    std::uint64_t regeneration_generation{};
    std::string phase{"prepare"};
    std::string path_cursor;
    std::string page_next_path_cursor;
    std::vector<recode::core::SourceFileIdentity> page_source_files;
    bool page_has_more{};
    bool page_enqueued{};
    std::uint64_t discovered_files{};
    std::uint64_t completed_files{};
    std::uint64_t failed_files{};
    std::uint64_t completed_project_revision{};
};

/// Bounds the number of identity/fingerprint pairs retained by the persistent all-functions coordinator.
inline constexpr std::size_t maximum_decompile_all_page_size{2'000U};
/// Keeps explicit project-wide decompilation ahead of source refreshes that are waiting for those function artifacts.
/// The queue is FIFO by ascending priority; coordinator and function pages share this class so dependent refreshes
/// cannot starve the work that makes their function sources generatable.
inline constexpr std::int32_t project_decompile_all_priority{0};
/// Keeps enough distinct output files in flight to saturate the source workers' 14 x 50 work-unit capacity.
inline constexpr std::size_t maximum_decompile_all_source_file_page_size{1'000U};
/// Limits one project-header coordinator page so task payloads and child-count queries stay bounded.
inline constexpr std::size_t maximum_project_header_file_page_size{100U};

/// Selects only generated global declaration shards and their root umbrella from the broad globals/ path index.
[[nodiscard]] bool is_project_global_header_refresh_path(std::string_view relative_path) noexcept {
    if (!relative_path.starts_with("globals/"))
        return false;
    const auto filename_start = relative_path.rfind('/') + 1U;
    const auto filename = relative_path.substr(filename_start);
    if (filename == "default.h")
        return true;
    constexpr std::string_view shard_prefix{"default_"};
    constexpr std::string_view header_suffix{".h"};
    if (!filename.starts_with(shard_prefix) || !filename.ends_with(header_suffix) ||
        filename.size() <= shard_prefix.size() + header_suffix.size())
        return false;
    const auto index = filename.substr(shard_prefix.size(),
                                       filename.size() - shard_prefix.size() - header_suffix.size());
    return index.size() >= 4U && std::ranges::all_of(index, [](char value) {
               return value >= '0' && value <= '9';
           });
}

/// Identifies one shared project-header generation under the existing source-refresh coordinator.
[[nodiscard]] std::string serialize_project_headers_parameters() {
    return R"({"scope":"project_headers"})";
}

/// Serializes the coordinator cursor and currently admitted bounded child page.
[[nodiscard]] std::string serialize_project_headers_task(const ProjectHeadersTask& task) {
    nlohmann::json files = nlohmann::json::array();
    for (const auto& identity : task.page_source_files)
        files.push_back(identity.id);
    return nlohmann::json{{"schemaVersion", 2},
                          {"projectRevision", task.project_revision},
                          {"regenerationGeneration", task.regeneration_generation},
                          {"phase", task.phase},
                          {"pathCursor", task.path_cursor},
                          {"pageNextPathCursor", task.page_next_path_cursor},
                          {"pageSourceFiles", std::move(files)},
                          {"pageHasMore", task.page_has_more},
                          {"pageEnqueued", task.page_enqueued},
                          {"discoveredFiles", task.discovered_files},
                          {"completedFiles", task.completed_files},
                          {"failedFiles", task.failed_files},
                          {"completedProjectRevision", task.completed_project_revision}}
        .dump();
}

/// Parses only bounded project-header coordinator state persisted by the current project session.
[[nodiscard]] std::optional<ProjectHeadersTask> parse_project_headers_task(std::string_view payload,
                                                                            std::string* failure_reason = nullptr) {
    const auto reject = [failure_reason](std::string_view reason) -> std::optional<ProjectHeadersTask> {
        if (failure_reason != nullptr)
            *failure_reason = reason;
        return std::nullopt;
    };
    const auto json = nlohmann::json::parse(payload, nullptr, false);
    if (json.is_discarded() || !json.is_object())
        return reject("payload is not a JSON object");
    if (!json.contains("schemaVersion") || !json["schemaVersion"].is_number_integer() ||
        json["schemaVersion"].get<int>() != 2)
        return reject("schemaVersion is missing, invalid, or unsupported");
    if (!json.contains("projectRevision") || !json["projectRevision"].is_number_unsigned())
        return reject("projectRevision is missing or not an unsigned integer");
    if (!json.contains("regenerationGeneration") || !json["regenerationGeneration"].is_number_unsigned())
        return reject("regenerationGeneration is missing or not an unsigned integer");
    if (!json.contains("phase") || !json["phase"].is_string() || !json.contains("pathCursor") ||
        !json["pathCursor"].is_string() || !json.contains("pageNextPathCursor") ||
        !json["pageNextPathCursor"].is_string())
        return reject("phase or path cursor fields are missing or invalid");
    if (!json.contains("pageSourceFiles") || !json["pageSourceFiles"].is_array() ||
        json["pageSourceFiles"].size() > maximum_project_header_file_page_size)
        return reject("pageSourceFiles is missing, invalid, or exceeds the bounded page size");
    if (!json.contains("pageHasMore") || !json["pageHasMore"].is_boolean() ||
        !json.contains("pageEnqueued") || !json["pageEnqueued"].is_boolean())
        return reject("page state flags are missing or invalid");
    if (!json.contains("discoveredFiles") || !json["discoveredFiles"].is_number_unsigned() ||
        !json.contains("completedFiles") || !json["completedFiles"].is_number_unsigned() ||
        !json.contains("failedFiles") || !json["failedFiles"].is_number_unsigned() ||
        !json.contains("completedProjectRevision") || !json["completedProjectRevision"].is_number_unsigned())
        return reject("file counters or completion revision are missing or invalid");
    ProjectHeadersTask task;
    task.project_revision = json["projectRevision"].get<std::uint64_t>();
    task.regeneration_generation = json["regenerationGeneration"].get<std::uint64_t>();
    task.phase = json["phase"].get<std::string>();
    task.path_cursor = json["pathCursor"].get<std::string>();
    task.page_next_path_cursor = json["pageNextPathCursor"].get<std::string>();
    task.page_has_more = json["pageHasMore"].get<bool>();
    task.page_enqueued = json["pageEnqueued"].get<bool>();
    task.discovered_files = json["discoveredFiles"].get<std::uint64_t>();
    task.completed_files = json["completedFiles"].get<std::uint64_t>();
    task.failed_files = json["failedFiles"].get<std::uint64_t>();
    task.completed_project_revision = json["completedProjectRevision"].get<std::uint64_t>();
    if ((task.phase != "prepare" && task.phase != "types" && task.phase != "globals" &&
         task.phase != "finalize") || task.path_cursor.size() > 4096U ||
        task.page_next_path_cursor.size() > 4096U || task.completed_files > task.discovered_files ||
        task.failed_files > task.discovered_files ||
        task.completed_files > task.discovered_files - task.failed_files ||
        (task.page_enqueued && json["pageSourceFiles"].empty()))
        return reject("phase, cursors, counters, or enqueue state violates coordinator bounds");
    std::size_t file_index{};
    for (const auto& file : json["pageSourceFiles"]) {
        if (!file.is_string() || file.get_ref<const std::string&>().empty() ||
            file.get_ref<const std::string&>().size() > 4096U)
            return reject("pageSourceFiles contains an invalid identity at index " +
                          std::to_string(file_index));
        task.page_source_files.push_back({file.get<std::string>()});
        ++file_index;
    }
    return task;
}

/// Serializes the bounded handler options without introducing an RPC-layer dependency into the project runtime.
/// @param options Handler behaviors selected by a typed project API call.
/// @return Stable versioned JSON consumed by this project-session module after the task is claimed.
[[nodiscard]] std::string serialize_task_options(
    DurableTaskOptions options, std::int64_t artifact_source_run_id_exclusive_ceiling = 0) {
    nlohmann::json payload{{"schemaVersion", 1}};
    if (options.force_native_decompilation)
        payload["forceNativeDecompilation"] = true;
    if (options.source_overlay_revision > 0U)
        payload["sourceOverlayRevision"] = options.source_overlay_revision;
    if (artifact_source_run_id_exclusive_ceiling > 0)
        payload["signatureArtifactRunCeiling"] = artifact_source_run_id_exclusive_ceiling;
    return payload.dump();
}

/// Serializes only the caller-selected function identity for stable task reuse.
/// Mutable project revision, function fingerprints, and output options are execution inputs, not task parameters.
[[nodiscard]] std::string serialize_function_task_parameters(std::string_view function_identity) {
    return nlohmann::json{{"functionIdentity", function_identity}}.dump();
}

/// Builds the persisted display title from bounded function metadata available at task admission.
[[nodiscard]] std::string decompile_function_task_name(
    std::string_view function_identity,
    const core::contracts::FunctionIdentityMetadata* metadata = nullptr) {
    std::string display_name{function_identity};
    std::string address;
    if (metadata != nullptr) {
        const auto simple_name = metadata->name.empty() ? core::make_function_identifier(metadata->entry.offset)
                                                        : metadata->name;
        display_name = metadata->namespace_name.empty() ? simple_name : metadata->namespace_name + "::" + simple_name;
        address = core::format_address(metadata->entry);
    }
    auto title = "Decompile function " + display_name;
    if (!address.empty())
        title += " (" + address + ")";
    return title;
}

/// Resolves display names for only the requested bounded admission page.
template <typename Query>
[[nodiscard]] std::unordered_map<std::string, std::string>
decompile_function_task_names(Query& query, std::span<const std::string> function_identities) {
    std::unordered_map<std::string, std::string> names;
    names.reserve(function_identities.size());
    constexpr auto batch_size = core::contracts::maximum_function_identity_metadata_batch_size;
    for (std::size_t offset{}; offset < function_identities.size(); offset += batch_size) {
        const auto count = std::min(batch_size, function_identities.size() - offset);
        const auto batch = function_identities.subspan(offset, count);
        const auto metadata = query.function_metadata_by_identity(batch);
        if (!metadata)
            continue;
        for (const auto& function : *metadata)
            names.emplace(function.identity.value(), decompile_function_task_name(function.identity.value(), &function));
    }
    return names;
}

/// Resolves current function-content fingerprints for a bounded task-admission page.
template <typename Query>
[[nodiscard]] core::Result<std::unordered_map<std::string, std::string>>
decompile_function_input_fingerprints(Query& query, std::span<const std::string> function_identities) {
    std::unordered_map<std::string, std::string> fingerprints;
    fingerprints.reserve(function_identities.size());
    constexpr auto batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
    for (std::size_t offset{}; offset < function_identities.size(); offset += batch_size) {
        const auto count = std::min(batch_size, function_identities.size() - offset);
        const auto batch = function_identities.subspan(offset, count);
        const auto functions = query.function_snapshots_by_identity(batch);
        if (!functions)
            return std::unexpected(functions.error());
        for (const auto& function : *functions) {
            const auto identity = function.key.entity.value();
            fingerprints.emplace(identity,
                                 recode::runtime::decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(
                                     function));
        }
    }
    return fingerprints;
}

/// Builds the one canonical parentless request used by direct refreshes and both project coordinators.
/// The function-content fingerprint lets later requests reuse a completed artifact across unrelated project
/// revisions, while changed function inputs still schedule a new run.
/// @param function_identity Stable globally shared function identity.
/// @param requested_revision Project revision whose visible state the decompiler must read.
/// @param options Output and source-overlay behavior included in generation comparison.
/// @param priority Queue scheduling priority; lower values are selected sooner.
/// @param gate_batch_id Optional mutation gate that must be released before the function becomes claimable.
/// @param restart_if_terminal Whether a matching failed terminal generation may be retried.
/// @param restart_payload_json Optional handler payload used by an explicit task restart action.
/// @param input_fingerprint Current function-content fingerprint used to coalesce unchanged work.
/// @return Canonical parentless function request with an explicit input fingerprint.
[[nodiscard]] task_queue::TaskRequest make_decompile_function_task_request(
    std::string_view function_identity, std::uint64_t requested_revision, DurableTaskOptions options,
    std::int32_t priority, std::optional<std::int64_t> gate_batch_id = std::nullopt,
    bool restart_if_terminal = false, std::string restart_payload_json = {}, std::string task_name = {},
    std::uint32_t estimated_work_units = 1U, std::string input_fingerprint = {},
    bool retry_completed_terminal = false) {
    return task_queue::TaskRequest{
        .queue_name = "decompilation",
        .task_kind = "decompile_function",
        .deduplication_key = std::string{function_identity},
        .function_identity = std::string{function_identity},
        .payload_json = serialize_task_options(options),
        .input_fingerprint = std::move(input_fingerprint),
        .requested_revision = requested_revision,
        .priority = priority,
        .gate_batch_id = gate_batch_id,
        .parameters_json = serialize_function_task_parameters(function_identity),
        .parent_task_id = std::nullopt,
        .restart_if_terminal = restart_if_terminal,
        .retry_failed_terminal_only = !retry_completed_terminal,
        .restart_payload_json = std::move(restart_payload_json),
        .task_name = task_name.empty() ? decompile_function_task_name(function_identity) : std::move(task_name),
        .estimated_work_units = std::max(1U, estimated_work_units)};
}

/// Converts a persisted source-line count to a positive queue estimate, preserving large values by saturation.
[[nodiscard]] std::uint32_t decompile_function_work_units(
    const std::unordered_map<std::string, std::uint64_t>& source_line_counts, std::string_view function_identity) {
    const auto found = source_line_counts.find(std::string{function_identity});
    if (found == source_line_counts.end())
        return 10U;
    return static_cast<std::uint32_t>(std::min<std::uint64_t>(
        std::max<std::uint64_t>(1U, found->second), std::numeric_limits<std::uint32_t>::max()));
}

/// Serializes the fixed task parameters that identify one persistent project-wide operation.
[[nodiscard]] std::string serialize_decompile_all_parameters() {
    return R"({"scope":"all_functions"})";
}

/// Identifies a full source and MASM regeneration that consumes existing native function artifacts.
[[nodiscard]] std::string serialize_full_source_regeneration_parameters(bool masm_only = false) {
    return masm_only ? R"({"scope":"all_masm_artifacts"})" : R"({"scope":"all_source_artifacts"})";
}

/// Identifies a full function-only assembly regeneration that consumes persisted native function artifacts.
[[nodiscard]] std::string serialize_function_asm_regeneration_parameters() {
    return R"({"scope":"all_function_asm_artifacts"})";
}

/// Gives each distinct impact generation its own stable task identity while coalescing exact duplicate admissions.
[[nodiscard]] std::string serialize_source_refresh_impact_parameters(std::string_view generation) {
    return nlohmann::json{{"generation", generation}, {"scope", "impact"}}.dump();
}

/// Validates that an impact task's stable identity matches the execution generation stored on its queue row.
[[nodiscard]] bool source_refresh_impact_parameters_match(std::string_view parameters,
                                                          std::string_view input_fingerprint) {
    if (input_fingerprint.empty())
        return false;
    const auto json = nlohmann::json::parse(parameters, nullptr, false);
    return !json.is_discarded() && json.is_object() && json.value("scope", std::string{}) == "impact" &&
           json.value("generation", std::string{}) == input_fingerprint;
}

/// Serializes bounded execution state separately from the stable task parameters.
[[nodiscard]] std::string serialize_decompile_all_task(const DecompileAllFunctionsTask& task) {
    nlohmann::json page = nlohmann::json::array();
    for (const auto& function : task.page_functions)
        page.push_back({{"identity", function.function_identity}, {"fingerprint", function.input_fingerprint}});
    nlohmann::json source_files = nlohmann::json::array();
    for (const auto& identity : task.page_source_files)
        source_files.push_back(identity.id);
    return nlohmann::json{{"schemaVersion", 6},
                          {"projectRevision", task.project_revision},
                          {"worklistRunId", task.worklist_run_id},
                          {"completedFunctions", task.completed_functions},
                          {"totalFunctions", task.total_functions},
                          {"cursor", task.cursor},
                          {"pageStart", task.page_start},
                          {"pageEnd", task.page_end},
                          {"pageFunctions", std::move(page)},
                          {"pageEnqueued", task.page_enqueued},
                          {"forceAll", task.force_all},
                          {"sourceOnly", task.source_only},
                          {"masmOnly", task.masm_only},
                          {"functionAsmOnly", task.function_asm_only},
                          {"functionScanComplete", task.function_scan_complete},
                          {"sourceLayoutCursor", task.source_layout_cursor},
                          {"sourceLayoutScanComplete", task.source_layout_scan_complete},
                          {"sourceFileCursorId", task.source_file_cursor.id},
                          {"pageSourceFiles", std::move(source_files)},
                          {"sourceFilePageEnqueued", task.source_file_page_enqueued},
                          {"completedSourceFiles", task.completed_source_files},
                          {"failedSourceFiles", task.failed_source_files},
                          {"sourceFilesComplete", task.source_files_complete},
                          {"masmCompanionsComplete", task.masm_companions_complete},
                          {"masmSectionsEnqueued", task.masm_sections_enqueued},
                          {"sharedHeadersEnqueued", task.shared_headers_enqueued},
                          {"signatureArtifactRunCeiling", task.artifact_source_run_id_exclusive_ceiling}}
        .dump();
}

/// Parses a coordinator payload while enforcing a fixed maximum retained function page.
[[nodiscard]] std::optional<DecompileAllFunctionsTask> parse_decompile_all_task(std::string_view payload_json) {
    const auto json = nlohmann::json::parse(payload_json, nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() || json["schemaVersion"].get<int>() != 6 ||
        !json.contains("projectRevision") || !json["projectRevision"].is_number_unsigned() ||
        !json.contains("worklistRunId") || !json["worklistRunId"].is_number_unsigned() ||
        !json.contains("completedFunctions") || !json["completedFunctions"].is_number_unsigned() ||
        !json.contains("totalFunctions") || !json["totalFunctions"].is_number_unsigned() ||
        !json.contains("cursor") || !json["cursor"].is_string() || !json.contains("pageStart") ||
        !json["pageStart"].is_string() || !json.contains("pageEnd") || !json["pageEnd"].is_string() ||
        !json.contains("pageFunctions") || !json["pageFunctions"].is_array() ||
        json["pageFunctions"].size() > maximum_decompile_all_page_size || !json.contains("pageEnqueued") ||
        !json["pageEnqueued"].is_boolean() || !json.contains("forceAll") || !json["forceAll"].is_boolean() ||
        !json.contains("sourceOnly") || !json["sourceOnly"].is_boolean())
        return std::nullopt;
    for (const auto name : {"functionScanComplete", "sourceLayoutScanComplete", "sourceFilePageEnqueued",
                            "sourceFilesComplete", "masmCompanionsComplete", "masmSectionsEnqueued",
                            "sharedHeadersEnqueued"})
        if (!json.contains(name) || !json[name].is_boolean())
            return std::nullopt;
    for (const auto name : {"completedSourceFiles", "failedSourceFiles"})
        if (!json.contains(name) || !json[name].is_number_unsigned())
            return std::nullopt;
    if (!json.contains("sourceFileCursorId") || !json["sourceFileCursorId"].is_string() ||
        json["sourceFileCursorId"].get_ref<const std::string&>().size() > 4096U ||
        !json.contains("pageSourceFiles") || !json["pageSourceFiles"].is_array() ||
        json["pageSourceFiles"].size() > maximum_decompile_all_source_file_page_size)
        return std::nullopt;
    if (!json.contains("sourceLayoutCursor") || !json["sourceLayoutCursor"].is_string() ||
        json["sourceLayoutCursor"].get_ref<const std::string&>().size() > 4096U)
        return std::nullopt;
    if (json.contains("signatureArtifactRunCeiling") &&
        (!json["signatureArtifactRunCeiling"].is_number_integer() ||
         json["signatureArtifactRunCeiling"].get<std::int64_t>() < 0))
        return std::nullopt;
    DecompileAllFunctionsTask task;
    task.project_revision = json["projectRevision"].get<std::uint64_t>();
    task.worklist_run_id = json["worklistRunId"].get<std::uint64_t>();
    task.completed_functions = json["completedFunctions"].get<std::uint64_t>();
    task.total_functions = json["totalFunctions"].get<std::uint64_t>();
    task.cursor = json["cursor"].get<std::string>();
    task.page_start = json["pageStart"].get<std::string>();
    task.page_end = json["pageEnd"].get<std::string>();
    task.page_enqueued = json["pageEnqueued"].get<bool>();
    task.force_all = json["forceAll"].get<bool>();
    task.source_only = json["sourceOnly"].get<bool>();
    if (json.contains("masmOnly")) {
        if (!json["masmOnly"].is_boolean())
            return std::nullopt;
        task.masm_only = json["masmOnly"].get<bool>();
    }
    if (json.contains("functionAsmOnly")) {
        if (!json["functionAsmOnly"].is_boolean())
            return std::nullopt;
        task.function_asm_only = json["functionAsmOnly"].get<bool>();
    }
    task.function_scan_complete = json["functionScanComplete"].get<bool>();
    task.source_layout_cursor = json["sourceLayoutCursor"].get<std::string>();
    task.source_layout_scan_complete = json["sourceLayoutScanComplete"].get<bool>();
    task.source_file_cursor = {json["sourceFileCursorId"].get<std::string>()};
    task.source_file_page_enqueued = json["sourceFilePageEnqueued"].get<bool>();
    task.completed_source_files = json["completedSourceFiles"].get<std::uint64_t>();
    task.failed_source_files = json["failedSourceFiles"].get<std::uint64_t>();
    task.source_files_complete = json["sourceFilesComplete"].get<bool>();
    task.masm_companions_complete = json["masmCompanionsComplete"].get<bool>();
    task.masm_sections_enqueued = json["masmSectionsEnqueued"].get<bool>();
    task.shared_headers_enqueued = json["sharedHeadersEnqueued"].get<bool>();
    for (const auto& source_file : json["pageSourceFiles"]) {
        if (!source_file.is_string() || source_file.get_ref<const std::string&>().empty() ||
            source_file.get_ref<const std::string&>().size() > 4096U)
            return std::nullopt;
        task.page_source_files.push_back({source_file.get<std::string>()});
    }
    if (json.contains("signatureArtifactRunCeiling"))
        task.artifact_source_run_id_exclusive_ceiling = json["signatureArtifactRunCeiling"].get<std::int64_t>();
    task.page_functions.reserve(json["pageFunctions"].size());
    for (const auto& entry : json["pageFunctions"]) {
        if (!entry.is_object() || !entry.contains("identity") || !entry["identity"].is_string() ||
            entry["identity"].get_ref<const std::string&>().empty() ||
            entry["identity"].get_ref<const std::string&>().size() > 4096U || !entry.contains("fingerprint") ||
            !entry["fingerprint"].is_string() || entry["fingerprint"].get_ref<const std::string&>().size() > 256U)
            return std::nullopt;
        task.page_functions.push_back({entry["identity"].get<std::string>(), entry["fingerprint"].get<std::string>()});
    }
    if (task.page_functions.empty() != task.page_end.empty() ||
        (!task.page_functions.empty() && task.page_end != task.page_functions.back().function_identity) ||
        (task.page_enqueued && task.page_functions.empty()) ||
        (task.source_file_page_enqueued && task.page_source_files.empty()))
        return std::nullopt;
    return task;
}

/// Parses only the versioned task payloads produced by this project composition root.
/// @param payload_json Durable handler input stored by the generic task queue.
/// @return Supported task options, or no value when persisted input is malformed or from an unsupported version.
[[nodiscard]] std::optional<DurableTaskOptions> parse_task_options(std::string_view payload_json) {
    const auto json = nlohmann::json::parse(payload_json, nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() || json["schemaVersion"].get<int>() != 1)
        return std::nullopt;
    DurableTaskOptions options;
    if (json.contains("forceNativeDecompilation")) {
        if (!json["forceNativeDecompilation"].is_boolean())
            return std::nullopt;
        options.force_native_decompilation = json["forceNativeDecompilation"].get<bool>();
    }
    if (json.contains("sourceOverlayRevision")) {
        if (!json["sourceOverlayRevision"].is_number_unsigned())
            return std::nullopt;
        options.source_overlay_revision = json["sourceOverlayRevision"].get<std::uint64_t>();
    }
    const auto legacy_parent_run = json.contains("parentRunId");
    const auto artifact_ceiling = json.contains("signatureArtifactRunCeiling");
    if ((legacy_parent_run &&
         (!json["parentRunId"].is_number_integer() || json["parentRunId"].get<std::int64_t>() <= 0)) ||
        (artifact_ceiling &&
         (!json["signatureArtifactRunCeiling"].is_number_integer() ||
          json["signatureArtifactRunCeiling"].get<std::int64_t>() <= 0)) ||
        (legacy_parent_run && artifact_ceiling &&
         json["parentRunId"].get<std::int64_t>() != json["signatureArtifactRunCeiling"].get<std::int64_t>()))
        return std::nullopt;
    if (artifact_ceiling)
        options.artifact_source_run_id_exclusive_ceiling =
            json["signatureArtifactRunCeiling"].get<std::int64_t>();
    else if (legacy_parent_run)
        options.artifact_source_run_id_exclusive_ceiling = json["parentRunId"].get<std::int64_t>();
    return options;
}

/// Serializes one mutation coordinator's bounded state across decompilation and source-file phases.
[[nodiscard]] std::string serialize_source_refresh_impact_task(const SourceRefreshImpactTask& task) {
    nlohmann::json keys = nlohmann::json::array();
    for (const auto& key : task.keys)
        keys.push_back({{"kind", static_cast<std::uint8_t>(key.entity_kind)}, {"id", key.entity_id},
                        {"facet", key.facet}});
    nlohmann::json functions = nlohmann::json::array();
    for (const auto& identity : task.direct_function_seeds)
        functions.push_back(identity);
    const auto serialize_files = [](std::span<const core::SourceFileIdentity> identities) {
        nlohmann::json result = nlohmann::json::array();
        for (const auto& identity : identities)
            result.push_back(identity.id);
        return result;
    };
    const auto state = nlohmann::json{{"schemaVersion", 7},
                                      {"keys", std::move(keys)},
                                      {"directFunctions", std::move(functions)},
                                      {"includeFiles", serialize_files(task.include_file_seeds)},
                                      {"sourceFiles", serialize_files(task.source_file_seeds)},
                                      {"sourceFileSeedsEnqueued", task.source_file_seeds_enqueued},
                                      {"forceNativeDecompilation", task.options.force_native_decompilation},
                                      {"sourceOverlayRevision", task.options.source_overlay_revision},
                                      {"priority", task.priority},
                                      {"restartExistingTasks", task.restart_existing_tasks},
                                      {"regenerateMasmCompanions", task.regenerate_masm_companions},
                                      {"masmOnly", task.masm_only},
                                      {"parallelMasmCompanions", task.parallel_masm_companions},
                                      {"projectRevision", task.project_revision},
                                      {"worklistRunId", task.worklist_run_id},
                                      {"functionDiscoveryCursor", task.function_discovery_cursor},
                                      {"functionWorkCursor", task.function_work_cursor},
                                      {"pageFunctions", task.page_functions},
                                      {"functionSeedsStaged", task.function_seeds_staged},
                                      {"functionDiscoveryComplete", task.function_discovery_complete},
                                      {"functionsComplete", task.functions_complete},
                                      {"functionPageEnqueued", task.function_page_enqueued},
                                      {"discoveredFunctions", task.discovered_functions},
                                      {"completedFunctions", task.completed_functions},
                                      {"functionErrorCount", task.function_error_count},
                                      {"functionCoverageIncomplete", task.function_coverage_incomplete},
                                      {"entityFileCursorId", task.entity_file_cursor.id},
                                      {"includeFileCursorId", task.include_file_cursor.id},
                                      {"pendingFileCursorId", task.pending_file_cursor.id},
                                      {"fileWorkCursorId", task.file_work_cursor.id},
                                      {"pageSourceFiles", serialize_files(task.page_source_files)},
                                      {"pageMasmSectionResourceKeys", task.page_masm_section_resource_keys},
                                      {"sourceFileSeedsStaged", task.source_file_seeds_staged},
                                      {"entityFileDiscoveryComplete", task.entity_file_discovery_complete},
                                      {"includeFileDiscoveryComplete", task.include_file_discovery_complete},
                                      {"pendingFileDiscoveryStarted", task.pending_file_discovery_started},
                                      {"pendingFileDiscoveryComplete", task.pending_file_discovery_complete},
                                      {"sourceFilesComplete", task.source_files_complete},
                                      {"sourceFilePageEnqueued", task.source_file_page_enqueued},
                                      {"masmCompanionsComplete", task.masm_companions_complete},
                                      {"discoveredSourceFiles", task.discovered_source_files},
                                      {"completedSourceFiles", task.completed_source_files},
                                      {"sourceFileErrorCount", task.source_file_error_count},
                                      {"sourceFileCoverageIncomplete", task.source_file_coverage_incomplete}};
    return "source-refresh-impact-v7;" + state.dump();
}

/// Parses a bounded impact-scope coordinator state without accepting unbounded persisted pages or seed lists.
[[nodiscard]] std::optional<SourceRefreshImpactTask> parse_source_refresh_impact_task(std::string_view payload) {
    constexpr std::string_view version_four_prefix{"source-refresh-impact-v4;"};
    constexpr std::string_view version_five_prefix{"source-refresh-impact-v5;"};
    constexpr std::string_view version_six_prefix{"source-refresh-impact-v6;"};
    constexpr std::string_view version_seven_prefix{"source-refresh-impact-v7;"};
    constexpr std::size_t maximum_seeds{500U};
    constexpr std::size_t maximum_page_size{500U};
    constexpr std::size_t maximum_source_file_page_size{maximum_decompile_all_source_file_page_size};
    constexpr std::size_t maximum_identity_bytes{4096U};
    const bool version_four = payload.starts_with(version_four_prefix);
    const bool version_five = payload.starts_with(version_five_prefix);
    const bool version_six = payload.starts_with(version_six_prefix);
    const bool version_seven = payload.starts_with(version_seven_prefix);
    if (!version_four && !version_five && !version_six && !version_seven)
        return std::nullopt;
    const auto prefix = version_four ? version_four_prefix : version_five ? version_five_prefix :
                        version_six ? version_six_prefix : version_seven_prefix;
    const auto json = nlohmann::json::parse(payload.substr(prefix.size()), nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() ||
        json["schemaVersion"].get<int>() != (version_four ? 4 : version_five ? 5 : version_six ? 6 : 7))
        return std::nullopt;
    const auto is_u64 = [&json](std::string_view name) {
        return json.contains(name) && json[std::string{name}].is_number_unsigned();
    };
    const auto is_bool = [&json](std::string_view name) {
        return json.contains(name) && json[std::string{name}].is_boolean();
    };
    const auto is_cursor = [&json](std::string_view name) {
        return json.contains(name) && json[std::string{name}].is_string() &&
               json[std::string{name}].get_ref<const std::string&>().size() <= maximum_identity_bytes;
    };
    for (const auto name :
         {"keys", "directFunctions", "includeFiles", "sourceFiles", "pageFunctions", "pageSourceFiles"})
        if (!json.contains(name) || !json[name].is_array())
            return std::nullopt;
    if (json["keys"].size() > maximum_seeds || json["directFunctions"].size() > maximum_page_size ||
        json["includeFiles"].size() > maximum_seeds || json["sourceFiles"].size() > maximum_source_file_page_size ||
        json["pageFunctions"].size() > maximum_page_size ||
        json["pageSourceFiles"].size() > maximum_source_file_page_size ||
        !json.contains("forceNativeDecompilation") || !json["forceNativeDecompilation"].is_boolean() ||
        !is_u64("sourceOverlayRevision") || !json.contains("priority") || !json["priority"].is_number_integer() ||
        json["priority"].get<std::int64_t>() < std::numeric_limits<std::int32_t>::min() ||
        json["priority"].get<std::int64_t>() > std::numeric_limits<std::int32_t>::max() ||
        !is_bool("restartExistingTasks") || !is_bool("regenerateMasmCompanions") ||
        ((version_five || version_six || version_seven) && !is_bool("parallelMasmCompanions")) ||
        (json.contains("parallelMasmCompanions") && !is_bool("parallelMasmCompanions")) || !is_u64("projectRevision") ||
        !is_u64("worklistRunId") || !is_cursor("functionDiscoveryCursor") || !is_cursor("functionWorkCursor") ||
        !is_bool("functionSeedsStaged") || !is_bool("functionDiscoveryComplete") || !is_bool("functionsComplete") ||
        !is_bool("functionPageEnqueued") || !is_u64("discoveredFunctions") || !is_u64("completedFunctions") ||
        !is_u64("functionErrorCount") || !is_bool("functionCoverageIncomplete") || !is_bool("sourceFileSeedsStaged") ||
        (json.contains("sourceFileSeedsEnqueued") && !json["sourceFileSeedsEnqueued"].is_boolean()) ||
        !is_bool("entityFileDiscoveryComplete") || !is_bool("includeFileDiscoveryComplete") ||
        !is_bool("pendingFileDiscoveryStarted") || !is_bool("pendingFileDiscoveryComplete") ||
        !is_bool("sourceFilesComplete") || !is_bool("sourceFilePageEnqueued") || !is_bool("masmCompanionsComplete") ||
        !is_u64("discoveredSourceFiles") || !is_u64("completedSourceFiles") || !is_u64("sourceFileErrorCount") ||
        !is_bool("sourceFileCoverageIncomplete"))
        return std::nullopt;
    if ((version_six || version_seven) && (!json.contains("pageMasmSectionResourceKeys") ||
                        !json["pageMasmSectionResourceKeys"].is_array() ||
                        json["pageMasmSectionResourceKeys"].size() > maximum_source_file_page_size))
        return std::nullopt;

    SourceRefreshImpactTask task;
    task.options.force_native_decompilation = json["forceNativeDecompilation"].get<bool>();
    task.options.source_overlay_revision = json["sourceOverlayRevision"].get<std::uint64_t>();
    task.priority = json["priority"].get<std::int32_t>();
    task.restart_existing_tasks = json["restartExistingTasks"].get<bool>();
    task.regenerate_masm_companions = json["regenerateMasmCompanions"].get<bool>();
    if (version_seven) {
        if (!is_bool("masmOnly"))
            return std::nullopt;
        task.masm_only = json["masmOnly"].get<bool>();
    }
    task.parallel_masm_companions = version_five || version_six || version_seven
                                        ? json["parallelMasmCompanions"].get<bool>()
                                        : true;
    task.project_revision = json["projectRevision"].get<std::uint64_t>();
    task.worklist_run_id = json["worklistRunId"].get<std::uint64_t>();
    task.function_discovery_cursor = json["functionDiscoveryCursor"].get<std::string>();
    task.function_work_cursor = json["functionWorkCursor"].get<std::string>();
    task.function_seeds_staged = json["functionSeedsStaged"].get<bool>();
    task.function_discovery_complete = json["functionDiscoveryComplete"].get<bool>();
    task.functions_complete = json["functionsComplete"].get<bool>();
    task.function_page_enqueued = json["functionPageEnqueued"].get<bool>();
    task.discovered_functions = json["discoveredFunctions"].get<std::uint64_t>();
    task.completed_functions = json["completedFunctions"].get<std::uint64_t>();
    task.function_error_count = json["functionErrorCount"].get<std::uint64_t>();
    task.function_coverage_incomplete = json["functionCoverageIncomplete"].get<bool>();
    task.source_file_seeds_staged = json["sourceFileSeedsStaged"].get<bool>();
    task.source_file_seeds_enqueued =
        json.contains("sourceFileSeedsEnqueued") && json["sourceFileSeedsEnqueued"].get<bool>();
    task.entity_file_discovery_complete = json["entityFileDiscoveryComplete"].get<bool>();
    task.include_file_discovery_complete = json["includeFileDiscoveryComplete"].get<bool>();
    task.pending_file_discovery_started = json["pendingFileDiscoveryStarted"].get<bool>();
    task.pending_file_discovery_complete = json["pendingFileDiscoveryComplete"].get<bool>();
    task.source_files_complete = json["sourceFilesComplete"].get<bool>();
    task.source_file_page_enqueued = json["sourceFilePageEnqueued"].get<bool>();
    task.masm_companions_complete = json["masmCompanionsComplete"].get<bool>();
    task.discovered_source_files = json["discoveredSourceFiles"].get<std::uint64_t>();
    task.completed_source_files = json["completedSourceFiles"].get<std::uint64_t>();
    task.source_file_error_count = json["sourceFileErrorCount"].get<std::uint64_t>();
    task.source_file_coverage_incomplete = json["sourceFileCoverageIncomplete"].get<bool>();
    if (version_six || version_seven)
        for (const auto& resource_key : json["pageMasmSectionResourceKeys"]) {
            if (!resource_key.is_string() || resource_key.get_ref<const std::string&>().empty() ||
                resource_key.get_ref<const std::string&>().size() > maximum_identity_bytes)
                return std::nullopt;
            task.page_masm_section_resource_keys.push_back(resource_key.get<std::string>());
        }

    for (const auto& entry : json["keys"]) {
        if (!entry.is_object() || !entry.contains("kind") || !entry["kind"].is_number_unsigned() ||
            entry["kind"].get<std::uint64_t>() >
                static_cast<std::uint8_t>(recode::runtime::decompilation_index::DependencyEntityKind::namespace_id) ||
            !entry.contains("id") || !entry["id"].is_string() || entry["id"].get_ref<const std::string&>().empty() ||
            entry["id"].get_ref<const std::string&>().size() > maximum_identity_bytes ||
            !entry.contains("facet") || !entry["facet"].is_string() ||
            entry["facet"].get_ref<const std::string&>().size() > maximum_identity_bytes)
            return std::nullopt;
        task.keys.push_back({static_cast<recode::runtime::decompilation_index::DependencyEntityKind>(
                                 entry["kind"].get<std::uint8_t>()),
                             entry["id"].get<std::string>(), entry["facet"].get<std::string>()});
    }
    const auto parse_identity = [](const nlohmann::json& entry) -> std::optional<core::SourceFileIdentity> {
        if (!entry.is_string() || entry.get_ref<const std::string&>().empty() ||
            entry.get_ref<const std::string&>().size() > maximum_identity_bytes)
            return std::nullopt;
        return core::SourceFileIdentity{entry.get<std::string>()};
    };
    const auto parse_files = [&parse_identity](const nlohmann::json& array,
                                                std::vector<core::SourceFileIdentity>& target) {
        for (const auto& entry : array) {
            const auto identity = parse_identity(entry);
            if (!identity)
                return false;
            target.push_back(*identity);
        }
        return true;
    };
    if (!parse_files(json["includeFiles"], task.include_file_seeds) ||
        !parse_files(json["sourceFiles"], task.source_file_seeds) ||
        !parse_files(json["pageSourceFiles"], task.page_source_files))
        return std::nullopt;
    for (const auto& identity : json["directFunctions"]) {
        if (!identity.is_string() || identity.get_ref<const std::string&>().empty() ||
            identity.get_ref<const std::string&>().size() > maximum_identity_bytes)
            return std::nullopt;
        task.direct_function_seeds.push_back(identity.get<std::string>());
    }
    for (const auto& identity : json["pageFunctions"]) {
        if (!identity.is_string() || identity.get_ref<const std::string&>().empty() ||
            identity.get_ref<const std::string&>().size() > maximum_identity_bytes)
            return std::nullopt;
        task.page_functions.push_back(identity.get<std::string>());
    }
    const auto read_cursor = [&json](std::string_view id_key, core::SourceFileIdentity& target) {
        if (!json.contains(id_key) || !json[std::string{id_key}].is_string() ||
            json[std::string{id_key}].get_ref<const std::string&>().size() > maximum_identity_bytes)
            return false;
        target = {json[std::string{id_key}].get<std::string>()};
        return true;
    };
    if (!read_cursor("entityFileCursorId", task.entity_file_cursor) ||
        !read_cursor("includeFileCursorId", task.include_file_cursor) ||
        !read_cursor("pendingFileCursorId", task.pending_file_cursor) ||
        !read_cursor("fileWorkCursorId", task.file_work_cursor) ||
        !std::ranges::is_sorted(task.keys, [](const auto& left, const auto& right) {
            return std::tie(left.entity_kind, left.entity_id, left.facet) <
                   std::tie(right.entity_kind, right.entity_id, right.facet);
        }) || std::ranges::adjacent_find(task.keys, [](const auto& left, const auto& right) {
            return left.entity_kind == right.entity_kind && left.entity_id == right.entity_id && left.facet == right.facet;
        }) != task.keys.end() || !std::ranges::is_sorted(task.include_file_seeds) ||
        std::ranges::adjacent_find(task.include_file_seeds) != task.include_file_seeds.end() ||
        !std::ranges::is_sorted(task.source_file_seeds) ||
        std::ranges::adjacent_find(task.source_file_seeds) != task.source_file_seeds.end() ||
        !std::ranges::is_sorted(task.page_masm_section_resource_keys) ||
        std::ranges::adjacent_find(task.page_masm_section_resource_keys) != task.page_masm_section_resource_keys.end() ||
        !std::ranges::is_sorted(task.direct_function_seeds) ||
        std::ranges::adjacent_find(task.direct_function_seeds) != task.direct_function_seeds.end() ||
        (task.function_page_enqueued && task.page_functions.empty()) ||
        (task.source_file_page_enqueued && task.page_source_files.empty()) ||
        task.completed_functions > task.discovered_functions || task.completed_source_files > task.discovered_source_files)
        return std::nullopt;
    return task;
}

/// Hashes the canonical mutation seed set so all reverse lookups for one batch share one coordinator row.
[[nodiscard]] std::string source_refresh_impact_generation_fingerprint(const SourceRefreshImpactTask& task) {
    const auto serialized = serialize_source_refresh_impact_task(task);
    const auto separator = serialized.find(';');
    auto json = nlohmann::json::parse(serialized.substr(separator + 1U));
    for (auto key : {"functionDiscoveryCursor",
                     "functionWorkCursor",
                     "pageFunctions",
                     "functionSeedsStaged",
                     "functionDiscoveryComplete",
                     "functionsComplete",
                     "functionPageEnqueued",
                     "discoveredFunctions",
                     "completedFunctions",
                     "functionErrorCount",
                     "functionCoverageIncomplete",
                     "worklistRunId",
                     "entityFileCursorId",
                     "includeFileCursorId",
                     "pendingFileCursorId",
                     "fileWorkCursorId",
                     "pageSourceFiles",
                     "pageMasmSectionResourceKeys",
                     "sourceFileSeedsStaged",
                     "entityFileDiscoveryComplete",
                     "includeFileDiscoveryComplete",
                     "pendingFileDiscoveryStarted",
                     "pendingFileDiscoveryComplete",
                     "sourceFilesComplete",
                     "sourceFilePageEnqueued",
                     "discoveredSourceFiles",
                     "completedSourceFiles",
                     "sourceFileErrorCount",
                     "sourceFileCoverageIncomplete"})
        json.erase(key);
    return recode::core::sha256_digest_hex("source-refresh-impact-generation-v5;" + json.dump());
}

/// Builds a compact stable key for one physical file in all durable source-task lookups.
[[nodiscard]] std::string source_file_task_resource_key(const recode::core::SourceFileIdentity& identity) {
    std::string material{"source-file-resource-v2;"};
    material += std::to_string(identity.id.size());
    material.push_back(':');
    material += identity.id;
    return "source-file-" + recode::core::sha256_digest_hex(material);
}

/// Tests the stable generated-file identity suffix without constructing an unbounded path object.
[[nodiscard]] bool is_generated_cpp_source_file(const recode::core::SourceFileIdentity& identity) noexcept {
    return identity.id.ends_with(".cpp");
}

/// Identifies the stable generic source-index owner used by one MASM data-section include part.
[[nodiscard]] recode::core::SourceFileIdentity masm_data_section_part_source_identity(
    std::string_view owner_id, std::uint32_t part_index) {
    return {"masm-data-section-part-v1:" + recode::core::sha256_digest_hex(owner_id) + ":" +
            std::to_string(part_index)};
}

/// Identifies one semantic MASM data-section chain part, including part one's `.asm` file.
[[nodiscard]] bool is_masm_data_section_part_source_file(
    const recode::core::SourceFileIdentity& identity) noexcept {
    return identity.id.starts_with("masm-data-section-part-v1:");
}

/// Returns the generated peer-file path associated with one stable section-part identity.
[[nodiscard]] std::string masm_data_section_part_relative_path(std::string_view artifact_name,
                                                               std::uint32_t part_index) {
    if (artifact_name.starts_with('.'))
        artifact_name.remove_prefix(1U);
    std::string stem;
    stem.reserve(artifact_name.size());
    for (const auto character : artifact_name)
        if ((character >= 'A' && character <= 'Z') || (character >= 'a' && character <= 'z') ||
            (character >= '0' && character <= '9') || character == '_')
            stem.push_back(character);
        else if (stem.empty() || stem.back() != '_')
            stem.push_back('_');
    while (!stem.empty() && stem.back() == '_')
        stem.pop_back();
    if (stem.empty())
        stem = "section";
    if (stem.front() >= '0' && stem.front() <= '9')
        stem.insert(0U, "s_");
    if (part_index == 1U)
        return "asm/" + stem + ".asm";
    return "asm/" + stem + "_part_" + std::to_string(part_index) + ".inc";
}

/// Fingerprints one file generation against its project and overlay inputs; forced native refreshes may add a run token.
[[nodiscard]] std::string source_file_regeneration_fingerprint(const recode::core::SourceFileIdentity& identity,
                                                                std::uint64_t project_revision,
                                                                std::uint64_t source_overlay_revision = 0U,
                                                                std::uint64_t forced_generation_id = 0U) {
    const auto resource_key = source_file_task_resource_key(identity);
    return recode::core::sha256_digest_hex("source-file-regeneration-v1;" + resource_key + ";" +
                                           std::to_string(project_revision) + ";" +
                                           std::to_string(source_overlay_revision) + ";" +
                                           std::to_string(forced_generation_id));
}

/// Serializes execution data for one generated-file regeneration and any paired MASM scheduling metadata.
[[nodiscard]] std::string serialize_regenerate_source_file_task(const RegenerateSourceFileTask& task) {
    const nlohmann::json payload{{"schemaVersion", 6},
                                 {"fileId", task.identity.id},
                                 {"sourceCacheGenerationId", task.source_cache_generation_id},
                                 {"deferMasmCompanion", task.defer_masm_companion},
                                 {"enqueueMasmCompanionAfterSource", task.enqueue_masm_companion_after_source},
                                 {"companionSourceOverlayRevision", task.companion_source_overlay_revision},
                                 {"companionRestartIfTerminal", task.companion_restart_if_terminal},
                                 {"companionForcedGenerationId", task.companion_forced_generation_id},
                                 {"companionPriority", task.companion_priority},
                                 {"deferCompanionDependencyRefresh", task.defer_companion_dependency_refresh}};
    return "regenerate-source-file-v6;" + payload.dump();
}

/// Parses the current file identity plus optional execution-only cache scope.
[[nodiscard]] std::optional<RegenerateSourceFileTask>
parse_regenerate_source_file_task(std::string_view payload) {
    constexpr std::string_view version_four_prefix{"regenerate-source-file-v4;"};
    constexpr std::string_view version_five_prefix{"regenerate-source-file-v5;"};
    constexpr std::string_view version_six_prefix{"regenerate-source-file-v6;"};
    const bool version_four = payload.starts_with(version_four_prefix);
    const bool version_five = payload.starts_with(version_five_prefix);
    const bool version_six = payload.starts_with(version_six_prefix);
    if (!version_four && !version_five && !version_six)
        return std::nullopt;
    // Version four task rows may still be active when a backend restarts; those rows retain the coordinator's old
    // end-of-phase MASM scheduling behavior, while all new tasks use the per-file paired scheduling metadata below.
    const auto prefix = version_four ? version_four_prefix : version_five ? version_five_prefix : version_six_prefix;
    const auto json = nlohmann::json::parse(payload.substr(prefix.size()), nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() ||
        json["schemaVersion"].get<int>() != (version_four ? 4 : version_five ? 5 : 6) ||
        !json.contains("fileId") || !json["fileId"].is_string() ||
        json["fileId"].get_ref<const std::string&>().empty() ||
        json["fileId"].get_ref<const std::string&>().size() > 4096U ||
        !json.contains("deferMasmCompanion") || !json["deferMasmCompanion"].is_boolean())
        return std::nullopt;
    std::uint64_t source_cache_generation_id{};
    if (!json.contains("sourceCacheGenerationId"))
        return std::nullopt;
    const auto& generation = json["sourceCacheGenerationId"];
    if (generation.is_number_unsigned())
        source_cache_generation_id = generation.get<std::uint64_t>();
    else if (generation.is_number_integer()) {
        const auto value = generation.get<std::int64_t>();
        if (value < 0)
            return std::nullopt;
        source_cache_generation_id = static_cast<std::uint64_t>(value);
    } else {
        return std::nullopt;
    }
    RegenerateSourceFileTask task{{json["fileId"].get<std::string>()}, source_cache_generation_id, 1U,
                                  json["deferMasmCompanion"].get<bool>()};
    if (version_four)
        return task;
    if (!json.contains("enqueueMasmCompanionAfterSource") ||
        !json["enqueueMasmCompanionAfterSource"].is_boolean() ||
        !json.contains("companionSourceOverlayRevision") ||
        !(json["companionSourceOverlayRevision"].is_number_unsigned() ||
          json["companionSourceOverlayRevision"].is_number_integer()) ||
        !json.contains("companionRestartIfTerminal") || !json["companionRestartIfTerminal"].is_boolean() ||
        !json.contains("companionForcedGenerationId") ||
        !(json["companionForcedGenerationId"].is_number_unsigned() ||
          json["companionForcedGenerationId"].is_number_integer()) ||
        !json.contains("companionPriority") ||
        !(json["companionPriority"].is_number_unsigned() || json["companionPriority"].is_number_integer()))
        return std::nullopt;
    const auto read_nonnegative = [](const nlohmann::json& value) -> std::optional<std::uint64_t> {
        if (value.is_number_unsigned())
            return value.get<std::uint64_t>();
        if (!value.is_number_integer())
            return std::nullopt;
        const auto signed_value = value.get<std::int64_t>();
        if (signed_value < 0)
            return std::nullopt;
        return static_cast<std::uint64_t>(signed_value);
    };
    const auto overlay_revision = read_nonnegative(json["companionSourceOverlayRevision"]);
    const auto forced_generation = read_nonnegative(json["companionForcedGenerationId"]);
    if (!overlay_revision || !forced_generation)
        return std::nullopt;
    std::optional<std::int32_t> companion_priority;
    const auto& priority = json["companionPriority"];
    if (priority.is_number_unsigned()) {
        const auto value = priority.get<std::uint64_t>();
        if (value <= static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max()))
            companion_priority = static_cast<std::int32_t>(value);
    } else if (priority.is_number_integer()) {
        const auto value = priority.get<std::int64_t>();
        if (value >= std::numeric_limits<std::int32_t>::min() &&
            value <= std::numeric_limits<std::int32_t>::max())
            companion_priority = static_cast<std::int32_t>(value);
    }
    if (!companion_priority)
        return std::nullopt;
    task.enqueue_masm_companion_after_source = json["enqueueMasmCompanionAfterSource"].get<bool>();
    task.companion_source_overlay_revision = *overlay_revision;
    task.companion_restart_if_terminal = json["companionRestartIfTerminal"].get<bool>();
    task.companion_forced_generation_id = *forced_generation;
    task.companion_priority = *companion_priority;
    if (version_six) {
        if (!json.contains("deferCompanionDependencyRefresh") || !json["deferCompanionDependencyRefresh"].is_boolean())
            return std::nullopt;
        task.defer_companion_dependency_refresh = json["deferCompanionDependencyRefresh"].get<bool>();
    }
    return task;
}

/// Serializes one stable source identity for post-publication MASM generation.
[[nodiscard]] std::string serialize_regenerate_masm_companion_task(const RegenerateMasmCompanionTask& task) {
    return nlohmann::json{{"schemaVersion", 2},
                          {"fileId", task.identity.id},
                          {"sourceDependenciesRefreshRequested", task.source_dependencies_refresh_requested}}
        .dump();
}

/// Parses one bounded source identity for post-publication MASM generation.
[[nodiscard]] std::optional<RegenerateMasmCompanionTask>
parse_regenerate_masm_companion_task(std::string_view payload) {
    const auto json = nlohmann::json::parse(payload, nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() ||
        (json["schemaVersion"].get<int>() != 1 && json["schemaVersion"].get<int>() != 2) ||
        !json.contains("fileId") || !json["fileId"].is_string() ||
        json["fileId"].get_ref<const std::string&>().empty() ||
        json["fileId"].get_ref<const std::string&>().size() > 4096U)
        return std::nullopt;
    const bool source_dependencies_refresh_requested =
        json["schemaVersion"].get<int>() == 2 && json.contains("sourceDependenciesRefreshRequested") &&
        json["sourceDependenciesRefreshRequested"].is_boolean() &&
        json["sourceDependenciesRefreshRequested"].get<bool>();
    if (json["schemaVersion"].get<int>() == 2 &&
        (!json.contains("sourceDependenciesRefreshRequested") ||
         !json["sourceDependenciesRefreshRequested"].is_boolean()))
        return std::nullopt;
    return RegenerateMasmCompanionTask{{json["fileId"].get<std::string>()}, 1U,
                                       source_dependencies_refresh_requested};
}

/// Serializes only the bounded mapped-section identity; image bytes remain in the immutable object store.
[[nodiscard]] std::string serialize_regenerate_masm_data_section_task(const RegenerateMasmDataSectionTask& task) {
    const auto& region = task.region;
    nlohmann::json range = nullptr;
    if (task.part_range)
        range = nlohmann::json{{"begin", task.part_range->first}, {"end", task.part_range->second}};
    const nlohmann::json payload{{"schemaVersion", 7},
                                 {"regionId", region.id.value()},
                                 {"name", region.name},
                                 {"artifactName", task.artifact_name.empty() ? region.name : task.artifact_name},
                                 {"space", region.range.start.space.name()},
                                 {"start", region.range.start.offset},
                                 {"end", region.range.end.offset},
                                 {"initialized", region.initialized},
                                 {"headers", region.headers},
                                 {"fileBacked", region.file_backed},
                                 {"readable", region.permissions.readable},
                                 {"writable", region.permissions.writable},
                                 {"executable", region.permissions.executable},
                                 {"contentObjectId", region.content_object_id},
                                 {"contentObjectNamespace", region.content_object_namespace},
                                 {"contentObjectSchemaVersion", region.content_object_schema_version},
                                 {"contentObjectByteLength", region.content_object_byte_length},
                                 {"sourceOverlayRevision", task.source_overlay_revision},
                                 {"partRange", std::move(range)},
                                 {"partIndex", task.part_index},
                                 {"partCount", task.part_count},
                                 {"plannedRevision", task.planned_revision},
                                 {"planId", task.plan_id},
                                 {"requestedPartIndices", task.requested_part_indices},
                                 {"plannedPartIndices", task.planned_part_indices},
                                 {"finalizeChain", task.finalize_chain},
                                 {"regenerationGeneration", task.regeneration_generation}};
    return "regenerate-masm-data-section-v7;" + payload.dump();
}

/// Parses one versioned mapped-section identity after checking its address and object-store bounds.
[[nodiscard]] std::optional<RegenerateMasmDataSectionTask>
parse_regenerate_masm_data_section_task(std::string_view payload_text) {
    constexpr std::string_view prefix{"regenerate-masm-data-section-v7;"};
    if (!payload_text.starts_with(prefix))
        return std::nullopt;
    const auto json = nlohmann::json::parse(payload_text.substr(prefix.size()), nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() || json["schemaVersion"].get<int>() != 7 ||
        !json.contains("regionId") || !json["regionId"].is_string() || json["regionId"].get<std::string>().empty() ||
        !json.contains("name") || !json["name"].is_string() || json["name"].get<std::string>().empty() ||
        !json.contains("artifactName") || !json["artifactName"].is_string() ||
        json["artifactName"].get<std::string>().empty() ||
        !json.contains("space") || !json["space"].is_string() || json["space"].get<std::string>().empty() ||
        !json.contains("start") || !json["start"].is_number_unsigned() ||
        !json.contains("end") || !json["end"].is_number_unsigned() ||
        !json.contains("contentObjectId") || !json["contentObjectId"].is_string() ||
        !json.contains("contentObjectNamespace") || !json["contentObjectNamespace"].is_string() ||
        !json.contains("contentObjectSchemaVersion") || !json["contentObjectSchemaVersion"].is_number_unsigned() ||
        !json.contains("contentObjectByteLength") || !json["contentObjectByteLength"].is_number_unsigned() ||
        !json.contains("sourceOverlayRevision") || !json["sourceOverlayRevision"].is_number_unsigned() ||
        !json.contains("partRange") || !json.contains("partIndex") || !json["partIndex"].is_number_unsigned() ||
        !json.contains("partCount") || !json["partCount"].is_number_unsigned() ||
        !json.contains("plannedRevision") || !json["plannedRevision"].is_number_unsigned() ||
        !json.contains("planId") || !json["planId"].is_string() ||
        !json.contains("requestedPartIndices") || !json["requestedPartIndices"].is_array() ||
        !json.contains("plannedPartIndices") || !json["plannedPartIndices"].is_array() ||
        !json.contains("finalizeChain") || !json["finalizeChain"].is_boolean() ||
        !json.contains("regenerationGeneration") || !json["regenerationGeneration"].is_number_unsigned())
        return std::nullopt;

    const auto read_bool = [&json](std::string_view key) -> std::optional<bool> {
        const auto found = json.find(key);
        if (found == json.end() || !found->is_boolean())
            return std::nullopt;
        return found->get<bool>();
    };
    const auto initialized = read_bool("initialized");
    const auto headers = read_bool("headers");
    const auto file_backed = read_bool("fileBacked");
    const auto readable = read_bool("readable");
    const auto writable = read_bool("writable");
    const auto executable = read_bool("executable");
    if (!initialized || !headers || !file_backed || !readable || !writable || !executable)
        return std::nullopt;

    auto region_id = json["regionId"].get<std::string>();
    auto space_name = json["space"].get<std::string>();
    const auto start = json["start"].get<std::uint64_t>();
    const auto end = json["end"].get<std::uint64_t>();
    const auto schema = json["contentObjectSchemaVersion"].get<std::uint32_t>();
    const auto byte_length = json["contentObjectByteLength"].get<std::uint64_t>();
    const auto part_index_u64 = json["partIndex"].get<std::uint64_t>();
    const auto part_count_u64 = json["partCount"].get<std::uint64_t>();
    if (part_index_u64 > 16'384U || part_count_u64 > 16'384U)
        return std::nullopt;
    const auto part_index = static_cast<std::uint32_t>(part_index_u64);
    const auto part_count = static_cast<std::uint32_t>(part_count_u64);
    const auto planned_revision = json["plannedRevision"].get<std::uint64_t>();
    const auto plan_id = json["planId"].get<std::string>();
    const bool valid_plan_id = plan_id.empty() ||
                               (plan_id.size() == 64U && std::ranges::all_of(plan_id, [](char value) {
                                    return (value >= '0' && value <= '9') || (value >= 'a' && value <= 'f');
                                }));
    if (region_id.size() > 4096U || space_name.size() > 4096U || start > end)
        return std::nullopt;
    std::optional<std::pair<std::uint64_t, std::uint64_t>> part_range;
    if (!json["partRange"].is_null()) {
        const auto& range = json["partRange"];
        if (!range.is_object() || !range.contains("begin") || !range["begin"].is_number_unsigned() ||
            !range.contains("end") || !range["end"].is_number_unsigned())
            return std::nullopt;
        const auto begin = range["begin"].get<std::uint64_t>();
        const auto finish = range["end"].get<std::uint64_t>();
        const auto section_delta = end - start;
        if (section_delta == std::numeric_limits<std::uint64_t>::max() || begin >= finish ||
            finish > section_delta + 1U)
            return std::nullopt;
        part_range = std::pair{begin, finish};
    }
    if (!valid_plan_id || (part_index == 0U && part_range.has_value()) ||
        (part_index == 0U && part_count == 0U && !plan_id.empty()) ||
        (part_index == 0U && part_count != 0U && (plan_id.empty() || planned_revision == 0U)) ||
        (part_index != 0U && (!part_range || part_count == 0U || part_index > part_count || plan_id.empty() ||
                              planned_revision == 0U)) ||
        part_count > 16'384U)
        return std::nullopt;
    const auto parse_part_indices = [](const nlohmann::json& values, std::vector<std::uint32_t>& target) {
        if (values.size() > 16'384U)
            return false;
        std::set<std::uint32_t> seen;
        for (const auto& value : values) {
            if (!value.is_number_unsigned())
                return false;
            const auto part = value.get<std::uint64_t>();
            if (part == 0U || part > 16'384U || !seen.emplace(static_cast<std::uint32_t>(part)).second)
                return false;
            target.push_back(static_cast<std::uint32_t>(part));
        }
        return std::ranges::is_sorted(target);
    };
    std::vector<std::uint32_t> requested_part_indices;
    std::vector<std::uint32_t> planned_part_indices;
    if (!parse_part_indices(json["requestedPartIndices"], requested_part_indices) ||
        !parse_part_indices(json["plannedPartIndices"], planned_part_indices) ||
        (part_index != 0U && (!requested_part_indices.empty() || !planned_part_indices.empty())) ||
        (!requested_part_indices.empty() && part_index != 0U) ||
        (!planned_part_indices.empty() && part_count == 0U))
        return std::nullopt;
    recode::core::MemoryRegion region;
    region.id = recode::core::EntityId{std::move(region_id)};
    const recode::core::AddressSpaceId space{std::move(space_name)};
    region.range = {recode::core::Address{space, start}, recode::core::Address{space, end}};
    region.name = json["name"].get<std::string>();
    region.initialized = *initialized;
    region.headers = *headers;
    region.file_backed = *file_backed;
    region.permissions = {*readable, *writable, *executable};
    region.content_object_id = json["contentObjectId"].get<std::string>();
    region.content_object_namespace = json["contentObjectNamespace"].get<std::string>();
    region.content_object_schema_version = schema;
    region.content_object_byte_length = byte_length;
    return RegenerateMasmDataSectionTask{std::move(region), json["artifactName"].get<std::string>(),
                                         json["sourceOverlayRevision"].get<std::uint64_t>(), part_range, part_index,
                                         part_count, planned_revision, plan_id, std::move(requested_part_indices),
                                         std::move(planned_part_indices), json["finalizeChain"].get<bool>(),
                                         json["regenerationGeneration"].get<std::uint64_t>()};
}

/// Creates a stable one-region task input; exact bytes are loaded on demand by the source-layer worker.
[[nodiscard]] recode::runtime::task_queue::TaskRequest
make_regenerate_masm_data_section_task_request(const RegenerateMasmDataSectionTask& task,
                                               std::uint64_t project_revision,
                                               std::optional<std::int64_t> parent_task_id = std::nullopt) {
    const auto serialized = serialize_regenerate_masm_data_section_task(task);
    const auto section_resource = "masm-data-section-" + recode::core::sha256_digest_hex(task.region.id.value());
    std::string resource;
    if (task.part_index != 0U)
        resource = section_resource + "-plan-" + task.plan_id + "-part-" + std::format("{:05}", task.part_index);
    else
        // Keep one stable coordinator identity per section so a newer full or targeted request advances the same
        // durable run. Part workers still retain plan-specific identities and can execute independently.
        resource = section_resource;
    // Completed outputs from the former ownership/cursor rules must not coalesce with a requested regeneration.
    const auto fingerprint = recode::core::sha256_digest_hex(
        // Bump this input generation when section rendering or artifact-chain naming changes. Requested-part and
        // regeneration-generation values are execution policy; completed current outputs must coalesce with a later
        // narrower refresh instead of rerunning because the request selected a different subset.
        "masm-data-section-input-v16;" + resource + ";" + std::to_string(project_revision) + ";" +
        std::to_string(task.source_overlay_revision) + ";" +
        task.region.content_object_id + ";" + task.artifact_name + ";" +
        std::to_string(task.region.range.start.offset) + ";" +
        std::to_string(task.region.range.end.offset) + ";" + std::to_string(task.part_count) + ";" +
        std::to_string(task.planned_revision) + ";" + task.plan_id + ";" +
        (task.part_range ? std::to_string(task.part_range->first) + "-" +
                               std::to_string(task.part_range->second)
                         : std::string{}));
    const auto section_file_path = masm_data_section_part_relative_path(
        task.artifact_name, task.part_index == 0U ? 1U : task.part_index);
    return {.queue_name = "masm_generation",
            .task_kind = task.part_index == 0U ? "regenerate_masm_data_section"
                                               : "regenerate_masm_data_section_part",
            .deduplication_key = resource,
            .function_identity = resource,
            .payload_json = serialized,
            .input_fingerprint = fingerprint,
            .requested_revision = project_revision,
            .priority = 50,
            .parameters_json = resource,
            .parent_task_id = parent_task_id,
            .persistent = task.part_index == 0U,
            .restart_if_terminal = true,
            .retry_failed_terminal_only = task.regeneration_generation == 0U,
            .restart_payload_json = serialized,
            .task_name = task.part_index == 0U
                             ? task.requested_part_indices.empty()
                                   ? "Regenerate MASM data section: " + section_file_path
                                   : "Refresh affected MASM data parts: " + section_file_path
                             : "Regenerate MASM data section part: " + section_file_path};
}

/// Serializes one symbol address without embedding any project entities or reference rows.
[[nodiscard]] std::string serialize_refresh_masm_data_sections_for_symbol_task(
    const RefreshMasmDataSectionsForSymbolTask& task) {
    const nlohmann::json payload{{"schemaVersion", 1},
                                 {"space", task.address.space.name()},
                                 {"offset", task.address.offset}};
    return "refresh-masm-data-sections-for-symbol-v1;" + payload.dump();
}

/// Parses and bounds the stable address carried by a background section-dependency fan-out row.
[[nodiscard]] std::optional<RefreshMasmDataSectionsForSymbolTask>
parse_refresh_masm_data_sections_for_symbol_task(std::string_view payload_text) {
    constexpr std::string_view prefix{"refresh-masm-data-sections-for-symbol-v1;"};
    if (!payload_text.starts_with(prefix))
        return std::nullopt;
    const auto json = nlohmann::json::parse(payload_text.substr(prefix.size()), nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() || json["schemaVersion"].get<int>() != 1 ||
        !json.contains("space") || !json["space"].is_string() || json["space"].get<std::string>().empty() ||
        json["space"].get<std::string>().size() > 4096U || !json.contains("offset") ||
        !json["offset"].is_number_unsigned())
        return std::nullopt;
    return RefreshMasmDataSectionsForSymbolTask{
        recode::core::Address{recode::core::AddressSpaceId{json["space"].get<std::string>()},
                              json["offset"].get<std::uint64_t>()}};
}

/// Creates a coalesced durable fan-out task for one symbol address and project revision.
[[nodiscard]] recode::runtime::task_queue::TaskRequest
make_refresh_masm_data_sections_for_symbol_task_request(const RefreshMasmDataSectionsForSymbolTask& task,
                                                         std::uint64_t project_revision) {
    const auto serialized = serialize_refresh_masm_data_sections_for_symbol_task(task);
    const auto identity = "masm-data-section-symbol-" + recode::core::sha256_digest_hex(
        task.address.space.name() + ";" + std::to_string(task.address.offset));
    const auto fingerprint = recode::core::sha256_digest_hex(
        "masm-data-section-symbol-input-v1;" + identity + ";" + std::to_string(project_revision));
    return {.queue_name = "masm_generation",
            .task_kind = "refresh_masm_data_sections_for_symbol",
            .deduplication_key = identity,
            .function_identity = identity,
            .payload_json = serialized,
            .input_fingerprint = fingerprint,
            .requested_revision = project_revision,
            .priority = 40,
            .parameters_json = identity,
            .restart_if_terminal = true,
            .retry_failed_terminal_only = true,
            .restart_payload_json = serialized,
            .task_name = "Refresh MASM sections referencing " + core::format_address(task.address)};
}

/// Names the stable queue identity for one symbol-address fan-out task.
[[nodiscard]] std::string masm_data_section_symbol_task_resource_key(const core::Address& address) {
    return "masm-data-section-symbol-" + core::sha256_digest_hex(
        address.space.name() + ";" + std::to_string(address.offset));
}

/// Creates the constant-size durable task that expands the bounded PE section catalog off the RPC path.
[[nodiscard]] recode::runtime::task_queue::TaskRequest
make_refresh_masm_data_section_inventory_task_request(std::uint64_t project_revision,
                                                      std::uint64_t source_overlay_revision,
                                                      std::uint64_t regeneration_generation = 0U,
                                                      std::optional<std::int64_t> parent_task_id = std::nullopt) {
    constexpr std::string_view identity{"masm-data-section-inventory"};
    const auto payload = "refresh-masm-data-section-inventory-v2;" +
                         nlohmann::json{{"schemaVersion", 2},
                                        {"sourceOverlayRevision", source_overlay_revision},
                                        {"regenerationGeneration", regeneration_generation}}.dump();
    // Keep regenerationGeneration as an execution-only force token. The task queue's retry policy restarts a
    // completed inventory for explicit full regeneration without turning the token into a new rendering input.
    const auto fingerprint = recode::core::sha256_digest_hex(
        "masm-data-section-inventory-input-v7;" + std::string{identity} + ";" +
        std::to_string(project_revision) + ";" + std::to_string(source_overlay_revision));
    return {.queue_name = "masm_generation",
            .task_kind = "refresh_masm_data_section_inventory",
            .deduplication_key = std::string{identity},
            .function_identity = std::string{identity},
            .payload_json = payload,
            .input_fingerprint = fingerprint,
            .requested_revision = project_revision,
            .priority = 40,
            .parameters_json = std::string{identity},
            .parent_task_id = parent_task_id,
            .restart_if_terminal = true,
            .retry_failed_terminal_only = regeneration_generation == 0U,
            .restart_payload_json = payload,
            .task_name = "Refresh MASM data-section inventory"};
}

/// Names one mapped section's stable queue resource for task identity validation.
[[nodiscard]] std::string masm_data_section_task_resource_key(std::string_view region_id) {
    return "masm-data-section-" + recode::core::sha256_digest_hex(region_id);
}

/// Reads the shared source-cache generation from a queued file task; older persisted rows safely use generation zero.
[[nodiscard]] std::optional<std::uint64_t>
parse_source_file_cache_generation(std::string_view parameters_json) {
    if (parameters_json.empty())
        return std::uint64_t{};
    const auto json = nlohmann::json::parse(parameters_json, nullptr, false);
    if (json.is_discarded() || !json.is_object())
        return std::nullopt;
    const auto generation_key = std::string_view{"sourceCacheGenerationId"};
    if (!json.contains(generation_key))
        return std::uint64_t{};
    const auto& generation = json[generation_key];
    if (generation.is_number_unsigned())
        return generation.get<std::uint64_t>();
    if (generation.is_number_integer()) {
        const auto value = generation.get<std::int64_t>();
        if (value >= 0)
            return static_cast<std::uint64_t>(value);
    }
    return std::nullopt;
}

/// Creates one stable file task identity; matching file generations coalesce across coordinators.
[[nodiscard]] recode::runtime::task_queue::TaskRequest
make_regenerate_source_file_task_request(const RegenerateSourceFileTask& task, std::uint64_t project_revision,
                                         std::int32_t priority,
                                         std::optional<std::int64_t> gate_batch_id = std::nullopt,
                                         std::uint64_t source_overlay_revision = 0U,
                                         bool restart_if_terminal = false,
                                         std::uint64_t forced_generation_id = 0U,
                                         std::uint64_t source_cache_generation_id = 0U,
                                         bool enqueue_masm_companion_after_source = false,
                                         bool defer_companion_dependency_refresh = false,
                                         std::optional<std::int64_t> parent_task_id = std::nullopt) {
    const auto resource_key = source_file_task_resource_key(task.identity);
    const bool schedule_masm_companion = enqueue_masm_companion_after_source &&
                                         is_generated_cpp_source_file(task.identity);
    const nlohmann::json parameters{{"fileId", task.identity.id}};
    return {.queue_name = "decompilation",
            .task_kind = "regenerate_source_file",
            .deduplication_key = resource_key,
            .function_identity = resource_key,
            .payload_json = serialize_regenerate_source_file_task(
                {task.identity, source_cache_generation_id, task.estimated_work_units, task.defer_masm_companion,
                 schedule_masm_companion, source_overlay_revision, restart_if_terminal,
                 forced_generation_id, priority, defer_companion_dependency_refresh}),
            .input_fingerprint = source_file_regeneration_fingerprint(task.identity, project_revision,
                                                                     source_overlay_revision,
                                                                     forced_generation_id),
            .requested_revision = project_revision,
            .priority = priority,
            .gate_batch_id = gate_batch_id,
            .parameters_json = parameters.dump(),
            .parent_task_id = parent_task_id,
            .persistent = false,
            .restart_if_terminal = restart_if_terminal,
            .retry_failed_terminal_only = restart_if_terminal,
            .task_name = "Regenerate source file: " + task.identity.id,
            .estimated_work_units = task.estimated_work_units};
}

/// Creates one bounded post-publication task for the MASM companion of a generated `.cpp` file.
[[nodiscard]] recode::runtime::task_queue::TaskRequest
make_regenerate_masm_companion_task_request(const RegenerateMasmCompanionTask& task,
                                            std::uint64_t project_revision, std::int32_t priority,
                                            std::uint64_t source_overlay_revision = 0U,
                                            bool restart_if_terminal = false,
                                            std::uint64_t forced_generation_id = 0U) {
    const auto resource_key = source_file_task_resource_key(task.identity);
    const nlohmann::json parameters{{"fileId", task.identity.id}};
    // Bump when companion capture or resolution semantics change so completed artifacts are regenerated.
    const auto input_fingerprint = recode::core::sha256_digest_hex(
        "masm-companion-regeneration-v5;" + resource_key + ";" + std::to_string(project_revision) + ";" +
        std::to_string(source_overlay_revision) + ";" + std::to_string(forced_generation_id));
    return {.queue_name = "masm_companion_generation",
            .task_kind = "regenerate_masm_companion",
            .deduplication_key = resource_key,
            .function_identity = resource_key,
            .payload_json = serialize_regenerate_masm_companion_task(task),
            .input_fingerprint = input_fingerprint,
            .requested_revision = project_revision,
            .priority = priority,
            .parameters_json = parameters.dump(),
            .persistent = false,
            .restart_if_terminal = restart_if_terminal,
            .retry_failed_terminal_only = restart_if_terminal,
            .task_name = "Regenerate MASM companion: " + task.identity.id,
            .estimated_work_units = task.estimated_work_units};
}

/// Estimates generated-file work from its existing on-disk byte size without reading file contents.
/// The task queue budget of 50 therefore corresponds to roughly 3.2 MiB per worker claim, with one minimum
/// unit per file; the queue separately caps a claim at 50 file tasks.
[[nodiscard]] std::uint32_t estimate_source_file_work_units(const core::SourceFileIdentity& identity,
                                                            const std::filesystem::path& generated_source_root) {
    constexpr std::string_view generated_source_prefix{"generated-source:"};
    constexpr std::string_view global_shard_prefix{"global-shard."};
    constexpr std::uint64_t bytes_per_work_unit{64U * 1024U};
    std::filesystem::path relative_path;
    if (identity.id.starts_with(generated_source_prefix)) {
        relative_path = std::filesystem::path{identity.id.substr(generated_source_prefix.size())};
    } else if (identity.id.starts_with(global_shard_prefix)) {
        const auto shard = std::string_view{identity.id}.substr(global_shard_prefix.size());
        const bool valid_default_shard = shard == "default";
        const bool valid_indexed_shard = shard.size() == 12U && shard.starts_with("default_") &&
                                         std::ranges::all_of(shard.substr(8U), [](const char character) {
                                             return character >= '0' && character <= '9';
                                         });
        if (!valid_default_shard && !valid_indexed_shard)
            return 1U;
        relative_path = std::filesystem::path{"globals"} / (std::string{shard} + ".h");
    } else {
        return 1U;
    }
    if (relative_path.empty() || relative_path.is_absolute() || relative_path.has_root_name() ||
        relative_path.has_root_directory() || std::ranges::any_of(relative_path, [](const auto& component) {
            return component == "." || component == "..";
        }))
        return 1U;
    std::error_code error;
    const auto bytes = std::filesystem::file_size(generated_source_root / relative_path, error);
    if (error)
        return 1U;
    const auto units = std::max<std::uint64_t>(1U, bytes == 0U ? 1U : 1U + (bytes - 1U) / bytes_per_work_unit);
    return static_cast<std::uint32_t>(std::min<std::uint64_t>(units, std::numeric_limits<std::uint32_t>::max()));
}

/// Creates a process-unique session key that stays distinct across rapid reopen operations.
/// @return Stable-format identity derived from wall-clock milliseconds and a process-local sequence.
[[nodiscard]] std::string make_runtime_session_id() {
    static std::atomic_uint64_t sequence{};
    const auto elapsed = std::chrono::system_clock::now().time_since_epoch();
    const auto milliseconds =
        static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(elapsed).count());
    const auto suffix = sequence.fetch_add(1U, std::memory_order_relaxed) & 0xffffU;
    std::uint64_t entropy{};
    try {
        std::random_device source;
        entropy = (static_cast<std::uint64_t>(source()) << 32U) ^ static_cast<std::uint64_t>(source());
    } catch (...) {
        // Keep session IDs distinct enough for local recovery even on systems without a random-device provider.
        entropy = static_cast<std::uint64_t>(std::hash<std::thread::id>{}(std::this_thread::get_id())) ^
                  static_cast<std::uint64_t>(std::chrono::steady_clock::now().time_since_epoch().count());
    }
    return std::format("runtime-session-{:016x}-{:016x}-{:04x}", milliseconds, entropy, suffix);
}

/// Compares a field's stable semantic and layout properties without relying on a generated source spelling.
/// @param left Prior field descriptor whose indexed consumers may become stale.
/// @param right Replacement descriptor with the same stable field identity.
/// @return True when the field's meaning, storage, or rendered documentation changed.
[[nodiscard]] bool field_changed(const recode::core::DataTypeField& left,
                                 const recode::core::DataTypeField& right) {
    return left.name != right.name || left.type_id != right.type_id || left.offset != right.offset ||
           left.length != right.length || left.bit_offset != right.bit_offset || left.bit_size != right.bit_size ||
           left.ordinal != right.ordinal || left.comment != right.comment;
}

/// Compares an enumerator's stable value and rendered properties across a descriptor edit.
/// @param left Prior enumerator descriptor.
/// @param right Replacement descriptor with the same stable enumerator identity.
/// @return True when name, numeric value, order, or comment changed.
[[nodiscard]] bool enum_value_changed(const recode::core::DataTypeEnumValue& left,
                                      const recode::core::DataTypeEnumValue& right) {
    return left.name != right.name || left.value != right.value || left.ordinal != right.ordinal ||
           left.comment != right.comment;
}

/// Compares function-definition type properties that influence a decompiled declaration or ABI.
/// @param left Prior optional signature descriptor.
/// @param right Replacement optional signature descriptor.
/// @return True when the function type shape or one of its stable parameter facts changed.
[[nodiscard]] bool function_type_signature_changed(
    const std::optional<recode::core::DataTypeFunctionSignature>& left,
    const std::optional<recode::core::DataTypeFunctionSignature>& right) {
    if (left.has_value() != right.has_value())
        return true;
    if (!left)
        return false;
    if (left->return_type != right->return_type || left->calling_convention != right->calling_convention ||
        left->variadic != right->variadic || left->no_return != right->no_return ||
        left->inline_hint != right->inline_hint || left->this_call != right->this_call ||
        left->return_storage != right->return_storage || left->parameters.size() != right->parameters.size())
        return true;
    for (std::size_t index = 0; index < left->parameters.size(); ++index) {
        const auto& before = left->parameters[index];
        const auto& after = right->parameters[index];
        if (before.id != after.id || before.name != after.name || before.type_id != after.type_id ||
            before.ordinal != after.ordinal || before.storage != after.storage || before.comment != after.comment)
            return true;
    }
    return false;
}

/// Produces only the entity keys whose stable facts changed in a type edit.
/// @param previous Existing canonical descriptor, or null for a newly created type.
/// @param replacement Replacement descriptor, or null for a removed type.
/// @return Deduplicated type, changed field, and changed enumerator keys for reverse lookup.
[[nodiscard]] std::vector<recode::runtime::decompilation_index::DependencyKey>
type_refresh_keys(const recode::core::DataTypeDescriptor* previous,
                  const recode::core::DataTypeDescriptor* replacement) {
    namespace decompilation_index = recode::runtime::decompilation_index;
    const auto* current = replacement != nullptr ? replacement : previous;
    if (current == nullptr || current->id.empty())
        return {};
    const auto add_unique = [](std::vector<decompilation_index::DependencyKey>& keys,
                               decompilation_index::DependencyKey candidate) {
        if (std::ranges::none_of(keys, [&](const auto& existing) {
                return existing.entity_kind == candidate.entity_kind && existing.entity_id == candidate.entity_id &&
                       existing.facet == candidate.facet;
            }))
            keys.push_back(std::move(candidate));
    };
    std::vector<decompilation_index::DependencyKey> keys;
    const auto add_type = [&] {
        add_unique(keys, {decompilation_index::DependencyEntityKind::data_type, current->id, {}});
    };
    if (previous == nullptr || replacement == nullptr) {
        add_type();
        for (const auto& field : current->fields)
            if (!field.id.empty())
                add_unique(keys, {decompilation_index::DependencyEntityKind::structure_field, field.id, {}});
        for (const auto& value : current->enum_values)
            if (!value.id.empty())
                add_unique(keys, {decompilation_index::DependencyEntityKind::enum_value, value.id, {}});
        return keys;
    }

    const bool broad_type_change = previous->path != replacement->path || previous->name != replacement->name ||
                                   previous->namespace_name != replacement->namespace_name ||
                                   previous->kind != replacement->kind || previous->size != replacement->size ||
                                   previous->alignment != replacement->alignment ||
                                   previous->signed_value != replacement->signed_value ||
                                   previous->element_type != replacement->element_type ||
                                   previous->element_count != replacement->element_count ||
                                   previous->source_archive != replacement->source_archive ||
                                   previous->dynamic_type_id != replacement->dynamic_type_id ||
                                   previous->declaration != replacement->declaration ||
                                   previous->comment != replacement->comment ||
                                   previous->source_priority != replacement->source_priority ||
                                   function_type_signature_changed(previous->function_signature,
                                                                   replacement->function_signature);
    if (broad_type_change)
        add_type();

    std::map<std::string, const recode::core::DataTypeField*, std::less<>> old_fields;
    std::map<std::string, const recode::core::DataTypeField*, std::less<>> new_fields;
    for (const auto& field : previous->fields)
        if (!field.id.empty())
            old_fields.emplace(field.id, &field);
    for (const auto& field : replacement->fields)
        if (!field.id.empty())
            new_fields.emplace(field.id, &field);
    for (const auto& [identity, old_field] : old_fields) {
        const auto found = new_fields.find(identity);
        if (found == new_fields.end() || field_changed(*old_field, *found->second))
            add_unique(keys, {decompilation_index::DependencyEntityKind::structure_field, identity, {}});
    }
    for (const auto& [identity, new_field] : new_fields)
        if (!old_fields.contains(identity))
            add_unique(keys, {decompilation_index::DependencyEntityKind::structure_field, identity, {}});

    std::map<std::string, const recode::core::DataTypeEnumValue*, std::less<>> old_values;
    std::map<std::string, const recode::core::DataTypeEnumValue*, std::less<>> new_values;
    for (const auto& value : previous->enum_values)
        if (!value.id.empty())
            old_values.emplace(value.id, &value);
    for (const auto& value : replacement->enum_values)
        if (!value.id.empty())
            new_values.emplace(value.id, &value);
    for (const auto& [identity, old_value] : old_values) {
        const auto found = new_values.find(identity);
        if (found == new_values.end() || enum_value_changed(*old_value, *found->second))
            add_unique(keys, {decompilation_index::DependencyEntityKind::enum_value, identity, {}});
    }
    for (const auto& [identity, new_value] : new_values)
        if (!old_values.contains(identity))
            add_unique(keys, {decompilation_index::DependencyEntityKind::enum_value, identity, {}});
    return keys;
}

/// Converts selected typed-data snapshots into stable object, address, and type invalidation keys.
/// @param objects Candidate snapshots whose bytes, assigned type, or selected interpretation changed.
/// @return Deduplicated keys that cover both symbol-based and pre-type address-based accesses.
[[nodiscard]] std::vector<recode::runtime::decompilation_index::DependencyKey>
data_object_refresh_keys(std::span<const recode::core::DataObject> objects) {
    namespace decompilation_index = recode::runtime::decompilation_index;
    std::vector<decompilation_index::DependencyKey> keys;
    const auto add_unique = [&keys](decompilation_index::DependencyKey candidate) {
        if (candidate.entity_id.empty())
            return;
        if (std::ranges::none_of(keys, [&](const auto& existing) {
                return existing.entity_kind == candidate.entity_kind && existing.entity_id == candidate.entity_id &&
                       existing.facet == candidate.facet;
            }))
            keys.push_back(std::move(candidate));
    };
    for (const auto& object : objects) {
        add_unique({decompilation_index::DependencyEntityKind::global_symbol, object.id.value(), {}});
        add_unique({decompilation_index::DependencyEntityKind::memory_region,
                    recode::core::format_address(object.range.start), {}});
        if (object.type_state == recode::core::FactState::present && !object.type.value().empty())
            add_unique({decompilation_index::DependencyEntityKind::data_type, object.type.value(), {}});
    }
    return keys;
}

} // namespace project_session_detail

/// Binds the former runtime telemetry shorthand directly to the shared observability facade.
namespace telemetry = recode::observability::telemetry;

export namespace recode::runtime::project {

namespace core = recode::core;
namespace legacy = recode::analyzer;
namespace pe_service = recode::services::pe_loader;
namespace sleigh_service = recode::services::sleigh;
namespace decompiler_service = recode::services::decompiler;
namespace project_loading = recode::runtime::project::loading;
namespace project_analysis = recode::runtime::project::analysis;
namespace storage_objects = recode::runtime::storage::objects;

/// Reads bounded initialized bytes from the canonical project memory-region projection.
///
/// Binary loading and archive import publish the same region descriptors and content-addressed byte objects. Runtime
/// consumers therefore use one address index and one immutable object format without retaining loader- or importer-
/// specific read paths.
class ProjectMemoryProvider final : public core::contracts::IMemoryProvider {
public:
    ProjectMemoryProvider(std::shared_ptr<const core::contracts::IProjectQuery> query,
                          std::shared_ptr<storage_objects::ObjectStore> object_store)
        : query_(std::move(query)), object_store_(std::move(object_store)) {}

    [[nodiscard]] core::Result<std::string> content_fingerprint() const override {
        if (!query_ || !object_store_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project memory storage is unavailable"));
        return "project-memory-revision-v1-" + std::to_string(query_->current_revision().value);
    }

    [[nodiscard]] core::Result<core::Bytes> read(core::Address address, std::size_t size) const override {
        if (!query_ || !object_store_ || address.space.empty() || size > maximum_read_size ||
            (size > 0U && size - 1U > std::numeric_limits<std::uint64_t>::max() - address.offset))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Project memory read is outside its bounded contract"));
        if (size == 0U)
            return core::Bytes{};
        const auto region = find_region(address);
        if (!region)
            return std::unexpected(region.error());
        if (!*region)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Requested address is not in mapped project memory"));
        const auto& selected = **region;
        if (selected.range.end.offset < selected.range.start.offset ||
            selected.range.end.offset - selected.range.start.offset == std::numeric_limits<std::uint64_t>::max())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "Mapped project memory has an invalid range"));
        const auto available_after_address = selected.range.end.offset - address.offset;
        if (!selected.initialized || selected.content_object_id.empty() ||
            selected.content_object_namespace.empty() || selected.content_object_schema_version == 0U ||
            selected.content_object_byte_length != selected.range.end.offset - selected.range.start.offset + 1U ||
            size - 1U > available_after_address)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Requested project memory range has no complete initialized byte object"));
        const storage_objects::ObjectReference reference{
            storage_objects::ObjectId{selected.content_object_id}, selected.content_object_namespace,
            selected.content_object_schema_version, selected.content_object_byte_length};
        const auto bytes = object_store_->read_range(reference, address.offset - selected.range.start.offset, size);
        if (!bytes)
            return std::unexpected(bytes.error());
        std::vector<std::uint8_t> values(bytes->size());
        std::ranges::transform(*bytes, values.begin(), [](char value) {
            return static_cast<std::uint8_t>(static_cast<unsigned char>(value));
        });
        return core::Bytes{std::move(values)};
    }

    [[nodiscard]] std::optional<core::MemoryRegion> region_at(core::Address address) const override {
        const auto region = find_region(std::move(address));
        if (!region || !*region)
            return std::nullopt;
        return std::optional<core::MemoryRegion>{**region};
    }

    [[nodiscard]] std::vector<core::MemoryRegion> regions() const override {
        if (!query_)
            return {};
        std::scoped_lock lock{region_mutex_};
        if (region_catalog_loaded_)
            return region_catalog_;
        const auto catalog = core::contracts::read_project_memory_region_catalog(*query_);
        if (!catalog) {
            telemetry::log_diagnostic(telemetry::Severity::warning, "project", "memory_region_catalog",
                                      catalog.error());
            return {};
        }
        region_catalog_ = std::move(*catalog);
        region_catalog_loaded_ = true;
        return region_catalog_;
    }

private:
    [[nodiscard]] core::Result<std::optional<core::MemoryRegion>> find_region(core::Address address) const {
        if (!query_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Project memory query is unavailable"));
        {
            std::scoped_lock lock{region_mutex_};
            const auto cached = std::ranges::find_if(region_address_cache_, [&](const auto& region) {
                return region.range.contains(address);
            });
            if (cached != region_address_cache_.end()) {
                auto result = *cached;
                if (cached != region_address_cache_.begin())
                    std::rotate(region_address_cache_.begin(), cached, std::next(cached));
                return std::optional<core::MemoryRegion>{std::move(result)};
            }
        }
        auto selected = query_->memory_region_at(address);
        if (!selected || !*selected)
            return selected;
        {
            std::scoped_lock lock{region_mutex_};
            std::erase_if(region_address_cache_, [&](const auto& region) { return region.id == (**selected).id; });
            region_address_cache_.insert(region_address_cache_.begin(), **selected);
            if (region_address_cache_.size() > maximum_cached_address_regions)
                region_address_cache_.resize(maximum_cached_address_regions);
        }
        return selected;
    }

    static constexpr std::size_t maximum_read_size{64U * 1024U * 1024U};
    static constexpr std::size_t maximum_cached_address_regions{32U};
    std::shared_ptr<const core::contracts::IProjectQuery> query_;
    std::shared_ptr<storage_objects::ObjectStore> object_store_;
    mutable std::mutex region_mutex_;
    mutable std::vector<core::MemoryRegion> region_address_cache_;
    mutable bool region_catalog_loaded_{};
    mutable std::vector<core::MemoryRegion> region_catalog_;
};

namespace task_queue = recode::runtime::task_queue;
namespace decompilation_index = recode::runtime::decompilation_index;
namespace listing = recode::runtime::storage::listing;

/// Rebuilds one physical generated file from its current indexed membership and publishes its new dependency snapshot.
using GeneratedSourceFileTaskPublisher = std::function<core::Result<void>(
    const core::SourceFileIdentity&, std::uint64_t, std::string_view, std::uint64_t, bool, std::stop_token)>;

/// Rebuilds one current `.cpp` file's MASM sidecar after that file's C++ publication completes.
/// `false` reports that referenced C++ link identities are still being published; the durable task yields and retries.
using GeneratedMasmCompanionTaskPublisher = std::function<core::Result<bool>(
    const core::SourceFileIdentity&, std::uint64_t, std::string_view, bool, std::stop_token)>;

/// Publishes one standalone data-section MASM object from a bounded immutable region/task snapshot.
using GeneratedMasmDataSectionPublicationGate = std::function<core::Result<bool>()>;
using GeneratedMasmDataSectionTaskPublisher = std::function<core::Result<std::vector<std::pair<std::uint64_t,
                                                                                               std::uint64_t>>>(
    const core::MemoryRegion&, std::string_view, std::uint64_t, std::string_view, std::uint32_t, std::uint32_t,
    std::optional<std::pair<std::uint64_t, std::uint64_t>>, const GeneratedMasmDataSectionPublicationGate&,
    std::stop_token)>;

/// Persists one bounded set of generated function-file layouts before its decompilation tasks are admitted.
/// The expected revision fences layout planning against unrelated project mutations.
using GeneratedSourceFunctionLayoutPreparer = std::function<core::Result<core::Revision>(
    std::span<const core::FunctionSnapshot>, core::Revision)>;

/// Invalidates process-local generated source for one bounded page of affected functions before their tasks run.
using GeneratedSourceFunctionInvalidator = std::function<void(std::span<const std::string>)>;

/// Publishes project-wide type/global headers after startup analysis settles and before function workers are released.
using GeneratedProjectHeadersPublisher = std::function<core::Result<void>()>;

/// Creates any missing shared-header layouts before the shared source-refresh coordinator admits file tasks.
using GeneratedProjectHeaderLayoutPreparer = std::function<core::Result<void>(std::stop_token)>;

/// Persists currentness metadata after all shared-header regeneration children have completed.
using GeneratedProjectHeaderFinalizer = std::function<core::Result<void>(std::uint64_t)>;

/// Decodes the already-validated request payload captured by a durable analysis task.
using AnalysisTaskOptionsDecoder = std::function<core::Result<legacy::AnalysisOptions>(std::string_view)>;

/// Publishes one bounded progress snapshot with its stable task correlation and task-local sequence.
using AnalysisTaskProgressPublisher = std::function<void(
    const task_queue::TaskRecord&, const legacy::AnalysisProgressSnapshot&, std::int64_t, std::int64_t)>;

/// Runs noncritical output refresh work after analyzer mutations have committed successfully.
using AnalysisTaskCompletionHandler = std::function<void(const task_queue::TaskRecord&)>;

/// Bounds committed trigger envelopes retained while automatic native analysis is waiting or running.
inline constexpr std::size_t maximum_automatic_analysis_pending_events{4096U};
/// Bounds retained payload bytes so a burst of large analysis events cannot exhaust session memory.
inline constexpr std::size_t maximum_automatic_analysis_pending_payload_bytes{32U * 1024U * 1024U};
/// Reports durable event, projection, and object-store sizes produced by one project migration.
struct ProjectMigrationCommitSummary final {
    /// Project revision after the ordinary entity events and listing-chunk publications commit.
    core::Revision revision;
    /// UTF-8 entity kind, source identity, and JSON payload bytes consumed from the bounded provider stream.
    std::uint64_t snapshot_bytes{};
    /// Physical bytes retained for a normalized snapshot file; streaming imports keep this at zero.
    std::uint64_t snapshot_stored_bytes{};
    /// Current size of the authoritative append-only event log.
    std::uint64_t events_log_bytes{};
    /// Current SQLite projection database size including active WAL/SHM sidecars.
    std::uint64_t projection_bytes{};
    /// Total immutable object-store file size.
    std::uint64_t object_store_bytes{};
    /// Total `.recode` directory size, including metadata, event log, projections, and immutable objects.
    std::uint64_t project_bytes{};
};

/// Owns one project's lifecycle, services, authoritative history, and current projection.
class ProjectSession final : public core::contracts::ICommandHandler,
                             public std::enable_shared_from_this<ProjectSession> {
public:
    /// Opens/recover one project directory and rebuilds its current projection from history.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    /// @param sqlite_configuration Startup SQLite settings shared by every project opened in this runtime.
    static core::Result<std::shared_ptr<ProjectSession>>
    open(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers, std::shared_ptr<event_bus::EventBus> bus,
         storage::SqliteRuntimeConfiguration sqlite_configuration = {}) {
        telemetry::Span open_span{"project.open", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                  "project"};
        open_span.attribute("recode.project.id", config.id.value());
        open_span.attribute("recode.storage.sqlite.ram_mode", sqlite_configuration.ram_mode);
        open_span.attribute("recode.storage.sqlite.mmap_enabled", sqlite_configuration.mmap_enabled);
        std::error_code error;
        const auto fail_open = [&open_span, &config](std::string_view stage, const core::Error& diagnostic)
            -> core::Result<std::shared_ptr<ProjectSession>> {
            open_span.attribute("recode.project.open.failure_stage", stage);
            open_span.attribute("recode.project.id", config.id.value());
            open_span.fail(diagnostic, stage);
            telemetry::log_diagnostic(telemetry::Severity::error, "project", stage, diagnostic);
            return std::unexpected(diagnostic);
        };
        const bool directory_existed = std::filesystem::exists(config.directory, error);
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to inspect the project directory",
                                                "Verify that the configured project path is accessible.");
            return fail_open("inspect_directory", diagnostic);
        }
        open_span.attribute("recode.project.directory_preexisting", directory_existed);
        std::filesystem::create_directories(config.directory, error);
        if (error) {
            auto diagnostic = core::Error::make(core::DiagnosticCode::io_failure,
                                                "Unable to create the project directory",
                                                "Verify the configured project path and available disk permissions.");
            return fail_open("create_directory", diagnostic);
        }
        // Imported primary binaries and listing chunks can be large. Keep a finite object-size ceiling and compress
        // independent segments so reads remain bounded and each object can be verified incrementally.
        storage_objects::ObjectStoreOptions object_store_options;
        object_store_options.codec = storage_objects::ObjectCodec::zstd_frame;
        object_store_options.zstd_compression_level = config.object_store_zstd_compression_level;
        object_store_options.maximum_object_bytes = 32ULL * 1024ULL * 1024ULL * 1024ULL;
        auto object_store = storage_objects::ObjectStore::open(
            config.directory / "objects", object_store_options);
        if (!object_store)
            return fail_open("object_store", object_store.error());
        // The backend resolves storage policy once so every project has the same query behavior for its lifetime.
        storage::SqliteConnectionOptions sqlite_options;
        sqlite_options.memory_database = sqlite_configuration.ram_mode;
        sqlite_options.mmap_enabled = sqlite_configuration.mmap_enabled;
        sqlite_options.journal_mode = config.sqlite_projection_uses_wal
                                          ? storage::SqliteJournalMode::wal
                                          : storage::SqliteJournalMode::delete_;
        if (config.sqlite_page_size_bytes && !sqlite_configuration.ram_mode) {
            const auto projection_path = config.directory / "projection.sqlite";
            std::error_code projection_status_error;
            const bool projection_exists = std::filesystem::exists(projection_path, projection_status_error);
            if (projection_status_error) {
                const auto diagnostic = core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to inspect the SQLite projection before opening it",
                    "Verify that the project directory is readable and the projection path is accessible.");
                return fail_open("sqlite_inspect", diagnostic);
            }
            // Page-size PRAGMA is only valid before a database receives schema pages; preserve existing projects.
            if (!projection_exists)
                sqlite_options.page_size_bytes = config.sqlite_page_size_bytes;
        }
        auto projection_store = std::make_shared<storage::SqliteProjectionStore>(
            config.directory / "projection.sqlite", std::move(sqlite_options), *object_store);
        telemetry::Span sqlite_span{"project.open.sqlite", telemetry::current_operation_id(),
                                    telemetry::SpanKind::internal, "project"};
        if (config.sqlite_page_size_bytes)
            sqlite_span.attribute("recode.storage.sqlite.requested_page_size_bytes",
                                  static_cast<std::int64_t>(*config.sqlite_page_size_bytes));
        sqlite_span.attribute("recode.storage.sqlite.requested_journal_mode",
                              config.sqlite_projection_uses_wal ? "wal" : "delete");
        if (const auto opened = projection_store->open(config.id); !opened) {
            sqlite_span.fail(opened.error().message);
            return fail_open("sqlite_open", opened.error());
        }
        sqlite_span.result("opened");
        telemetry::Span event_log_span{"project.open.event_log", telemetry::current_operation_id(),
                                       telemetry::SpanKind::internal, "project"};
        event_store::AppendOnlyLogOptions event_log_options;
        // Existing projections provide bounded event-ID/idempotency lookups and the history head. Keep retained blob
        // checks on demand; a stale projection falls back to full history replay and verifies referenced payloads.
        event_log_options.verify_retained_payloads_on_open = false;
        event_log_options.projection_index = projection_store;
        event_log_options.indexed_project = config.id;
        auto log = event_store::AppendOnlyLog::open(config.directory / "events.log", std::move(event_log_options));
        if (!log) {
            event_log_span.fail(log.error().message);
            return fail_open("event_log", log.error());
        }
        if (const auto attached = projection_store->attach_event_store(*log); !attached) {
            event_log_span.fail(attached.error().message);
            return fail_open("event_store_attach", attached.error());
        }
        event_log_span.result("opened_with_sqlite_index");
        const auto runtime_sidecar_path = config.directory / "runtime.sqlite";
        telemetry::Span sidecar_span{"project.open.runtime_sidecar", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "task_queue"};
        const bool sidecar_exists = std::filesystem::exists(runtime_sidecar_path, error);
        if (error) {
            const auto diagnostic = core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to inspect the runtime SQLite sidecar",
                "Verify that the project directory is readable and runtime.sqlite is accessible.");
            sidecar_span.fail(diagnostic, "inspect");
            return fail_open("runtime_sidecar_inspect", diagnostic);
        }
        sidecar_span.attribute("recode.runtime.sidecar.preexisting", sidecar_exists);
        // Keep preflight read-only: an incompatible file must not be switched to WAL or migrated before rejection.
        if (sidecar_exists) {
            auto sidecar_probe = storage::SqliteConnection::open_readonly(runtime_sidecar_path);
            if (!sidecar_probe) {
                sidecar_span.fail(sidecar_probe.error(), "open_readonly");
                return fail_open("runtime_sidecar_open", sidecar_probe.error());
            }
            if (const auto identity = (*sidecar_probe)->verify_runtime_sidecar_identity(); !identity) {
                sidecar_span.fail(identity.error(), "identity");
                return fail_open("runtime_sidecar_identity", identity.error());
            }
            // Runtime sidecars can contain millions of durable task/artifact rows. A full
            // integrity_check scans every SQLite page and makes project open proportional
            // to total sidecar size. Keep this preflight bounded to identity/schema checks;
            // explicit maintenance diagnostics can still call verify_integrity().
            sidecar_span.attribute("recode.runtime.sidecar.integrity_check", "deferred");
            sidecar_probe->reset();
        }
        sidecar_span.result(sidecar_exists ? "identity_verified" : "new_sidecar");
        auto runtime_queue = task_queue::SqliteTaskQueue::open(runtime_sidecar_path);
        if (!runtime_queue)
            return fail_open("runtime_task_queue_open", runtime_queue.error());
        // Each active decompiler pins a SQLite listing scope and a bounded instruction snapshot. On high-capacity
        // hosts reserve one shared worker for project operations; on smaller pools keep the wider three-worker
        // reserve. The 14-worker cap leaves additional capacity for interactive work on the 16-worker test profile.
        const auto shared_worker_count = std::max<std::size_t>(1U, workers->worker_count());
        constexpr std::size_t maximum_decompilation_workers{14U};
        const auto desired_project_reserve = shared_worker_count >= 15U ? 1U : 3U;
        const auto reserved_project_workers = std::min<std::size_t>(desired_project_reserve, shared_worker_count - 1U);
        const auto requested_decompilation_workers = shared_worker_count - reserved_project_workers;
        const auto decompilation_workers = std::max<std::size_t>(
            1U, std::min(requested_decompilation_workers, maximum_decompilation_workers));
        if (const auto configured = (*runtime_queue)->configure_queue(
                "decompilation", static_cast<std::uint32_t>(decompilation_workers)); !configured)
            return fail_open("runtime_task_queue_configure", configured.error());
        // Part tasks keep their byte window at 64 KiB and capture only their assigned range. Cap section
        // parallelism at four so exceptional oversized objects remain within a bounded per-project working set.
        const auto masm_generation_workers = static_cast<std::uint32_t>(
            std::max<std::size_t>(1U, std::min<std::size_t>(4U, shared_worker_count / 4U)));
        if (const auto configured = (*runtime_queue)->configure_queue("masm_generation", masm_generation_workers);
            !configured)
            return fail_open("runtime_masm_generation_queue_configure", configured.error());
        // A companion reads one managed .cpp capped at 128 MiB. Eight bounded slots cap source-text buffers at
        // 1 GiB per project; the shared worker pool is still the hard execution bound across all lanes/projects.
        constexpr std::uint32_t masm_companion_generation_workers{8U};
        if (const auto configured =
                (*runtime_queue)->configure_queue("masm_companion_generation", masm_companion_generation_workers);
            !configured)
            return fail_open("runtime_masm_companion_generation_queue_configure", configured.error());
        // Initial and repeated analyzer passes share one durable project lane so a slow run cannot overlap another
        // full-state pass or multiply its analyzer working set.
        constexpr std::uint32_t analysis_workers{1U};
        if (const auto configured = (*runtime_queue)->configure_queue("analysis", analysis_workers); !configured)
            return fail_open("runtime_analysis_queue_configure", configured.error());
        open_span.attribute("recode.task_queue.masm_generation_concurrency_limit",
                            static_cast<std::int64_t>(masm_generation_workers));
        open_span.attribute("recode.task_queue.masm_companion_generation_concurrency_limit",
                            static_cast<std::int64_t>(masm_companion_generation_workers));
        open_span.attribute("recode.task_queue.analysis_concurrency_limit", static_cast<std::int64_t>(analysis_workers));
        open_span.attribute("recode.task_queue.decompilation_concurrency_limit",
                            static_cast<std::int64_t>(decompilation_workers));
        auto dependency_index = decompilation_index::SqliteDependencyIndex::open(config.directory / "runtime.sqlite",
                                                                         config.id.value());
        if (!dependency_index)
            return fail_open("runtime_dependency_index_open", dependency_index.error());
        auto projection =
            std::make_shared<projections::SoftwareModelProjection>(config.id, projection_store, *object_store);
        auto session = std::shared_ptr<ProjectSession>(
            new ProjectSession(std::move(config), std::move(workers), std::move(bus), std::move(*log),
                               std::move(*object_store), std::move(projection_store), std::move(projection),
                               std::move(*runtime_queue), std::move(*dependency_index)));
        if (const auto registered = session->task_queue_->register_session(session->runtime_session_id_); !registered)
            return fail_open("runtime_task_queue_session_register", registered.error());
        std::weak_ptr<ProjectSession> weak_session = session;
        session->task_dispatcher_ = std::make_unique<task_queue::DurableTaskDispatcher>(
            session->task_queue_, "decompilation", session->runtime_session_id_, session->runtime_session_id_,
            [weak_session](const task_queue::TaskRecord& task, std::stop_token stop)
                -> core::Result<task_queue::TaskHandlerResult> {
                const auto owner = weak_session.lock();
                if (!owner)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                             "Project session ended before durable task execution"));
                // Durable queue slots only admit work; the shared runtime pool remains the process-wide cap across
                // projects and all other runtime operations.
                auto submitted = owner->workers_->submit(
                    owner->config_.id, workers::WorkPriority::background,
                    [owner, task, stop](workers::CancellationToken cancellation)
                        -> core::Result<task_queue::TaskHandlerResult> {
                        if (stop.stop_requested() || cancellation.stop_requested())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::cancelled, "Durable decompilation stopped before worker execution"));
                        return owner->execute_durable_task(task, stop);
                    },
                    telemetry::capture_context(), true);
                if (!submitted)
                    return std::unexpected(submitted.error());
                try {
                    return submitted->get();
                } catch (const std::exception& error) {
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Runtime worker failed while executing durable work",
                                                             error.what()));
                } catch (...) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Runtime worker failed while executing durable work"));
                }
            });
        if (const auto started = session->task_dispatcher_->start(true); !started)
            return fail_open("runtime_task_dispatcher_start", started.error());
        session->analysis_dispatcher_ = std::make_unique<task_queue::DurableTaskDispatcher>(
            session->task_queue_, "analysis", session->runtime_session_id_, session->runtime_session_id_,
            [weak_session](const task_queue::TaskRecord& task, std::stop_token stop)
                -> core::Result<task_queue::TaskHandlerResult> {
                const auto owner = weak_session.lock();
                if (!owner)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                             "Project session ended before analyzer work"));
                return owner->execute_analysis_task(task, stop);
            });
        if (const auto started = session->analysis_dispatcher_->start(true); !started)
            return fail_open("runtime_analysis_dispatcher_start", started.error());
        session->masm_generation_dispatcher_ = std::make_unique<task_queue::DurableTaskDispatcher>(
            session->task_queue_, "masm_generation", session->runtime_session_id_, session->runtime_session_id_,
            [weak_session](const task_queue::TaskRecord& task, std::stop_token stop)
                -> core::Result<task_queue::TaskHandlerResult> {
                const auto owner = weak_session.lock();
                if (!owner)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                             "Project session ended before MASM generation work"));
                auto submitted = owner->workers_->submit(
                    owner->config_.id, workers::WorkPriority::background,
                    [owner, task, stop](workers::CancellationToken cancellation)
                        -> core::Result<task_queue::TaskHandlerResult> {
                        if (stop.stop_requested() || cancellation.stop_requested())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::cancelled,
                                "MASM generation stopped before worker execution"));
                        if (task.task_kind == "refresh_masm_data_sections_for_symbol")
                            return owner->execute_masm_data_section_symbol_refresh_task(task, stop);
                        if (task.task_kind == "refresh_masm_data_section_inventory")
                            return owner->execute_masm_data_section_inventory_refresh_task(task, stop);
                        if (task.task_kind == "regenerate_masm_data_section" ||
                            task.task_kind == "regenerate_masm_data_section_part")
                            return owner->execute_masm_data_section_task(task, stop);
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::unsupported, "MASM generation queue received an unknown task kind"));
                    },
                    telemetry::capture_context(), true);
                if (!submitted)
                    return std::unexpected(submitted.error());
                try {
                    return submitted->get();
                } catch (const std::exception& error) {
                    return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Runtime worker failed while generating MASM output",
                                                             error.what()));
                } catch (...) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Runtime worker failed while generating MASM output"));
                }
            });
        if (const auto started = session->masm_generation_dispatcher_->start(true); !started)
            return fail_open("runtime_masm_generation_dispatcher_start", started.error());
        session->masm_companion_dispatcher_ = std::make_unique<task_queue::DurableTaskDispatcher>(
            session->task_queue_, "masm_companion_generation", session->runtime_session_id_,
            session->runtime_session_id_,
            [weak_session](const task_queue::TaskRecord& task,
                           std::stop_token stop) -> core::Result<task_queue::TaskHandlerResult> {
                const auto owner = weak_session.lock();
                if (!owner)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                             "Project session ended before MASM companion work"));
                auto submitted = owner->workers_->submit(
                    owner->config_.id, workers::WorkPriority::background,
                    [owner, task, stop](workers::CancellationToken cancellation)
                        -> core::Result<task_queue::TaskHandlerResult> {
                        if (stop.stop_requested() || cancellation.stop_requested())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::cancelled,
                                "MASM companion generation stopped before worker execution"));
                        if (task.task_kind != "regenerate_masm_companion")
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::unsupported,
                                "MASM companion queue received an unsupported task kind"));
                        return owner->execute_masm_companion_regeneration_task(task, stop);
                    },
                    telemetry::capture_context(), true);
                if (!submitted)
                    return std::unexpected(submitted.error());
                try {
                    return submitted->get();
                } catch (const std::exception& error) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Runtime worker failed while generating MASM companion output", error.what()));
                } catch (...) {
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Runtime worker failed while generating MASM companion output"));
                }
            });
        if (const auto started = session->masm_companion_dispatcher_->start(true); !started)
            return fail_open("runtime_masm_companion_dispatcher_start", started.error());
        if (const auto registered = session->analyzer_registry_->register_analyzer(
                std::make_shared<recode::services::analyzers::EntryMaterializationAnalyzer>());
            !registered) {
            return fail_open("register_core_analyzer", registered.error());
        }
        // Recover committed project state before installing optional analyzer-trigger subscriptions.
        telemetry::Span recovery_span{"project.open.recovery", telemetry::current_operation_id(),
                                      telemetry::SpanKind::internal, "project"};
        const auto recovery = session->coordinator_.recover(session->config_.id);
        if (!recovery) {
            recovery_span.fail(recovery.error(), "projection_recovery");
            return fail_open("recovery", recovery.error());
        }
        recovery_span.attribute("recode.projection.recovery.strategy",
                                projections::projection_recovery_strategy_name(recovery->strategy));
        recovery_span.attribute("recode.projection.recovery.events_read_for_memory",
                                static_cast<std::int64_t>(recovery->events_read_for_memory));
        recovery_span.attribute("recode.projection.recovery.events_persisted_to_sqlite",
                                static_cast<std::int64_t>(recovery->events_persisted_to_sqlite));
        recovery_span.result("recovered");
        if (recovery->strategy == projections::ProjectionRecoveryStrategy::full_rebuild) {
            // A full replay ran the active listing reducers for every event, so its maintained ranks are complete.
            if (const auto ready = session->projection_store_->mark_listing_rank_index_ready(); !ready)
                return fail_open("listing_rank_full_rebuild_completion", ready.error());
        }
        // Runtime work is not claimable until authoritative history and the disposable projection agree again.
        if (const auto gates = session->task_queue_->release_recovered_batches(session->runtime_session_id_); !gates)
            return fail_open("runtime_task_queue_gate_recovery", gates.error());
        if (const auto leases = session->task_queue_->recover_expired_leases(); !leases)
            return fail_open("runtime_task_queue_lease_recovery", leases.error());
        telemetry::Span abandoned_task_span{"project.open.task_lease_recovery", telemetry::current_operation_id(),
                                            telemetry::SpanKind::internal, "task_queue"};
        const auto abandoned_leases = session->task_queue_->recover_abandoned_leases(session->runtime_session_id_);
        if (!abandoned_leases) {
            abandoned_task_span.fail(abandoned_leases.error(), "recover_abandoned_task_leases");
            return fail_open("runtime_task_queue_abandoned_lease_recovery", abandoned_leases.error());
        }
        abandoned_task_span.attribute("recode.task_queue.recovered_abandoned_leases",
                                      static_cast<std::int64_t>(*abandoned_leases));
        abandoned_task_span.result(*abandoned_leases == 0U ? "no_abandoned_leases" : "recovered");
        if (const auto retries = session->task_queue_->promote_due_retries(); !retries)
            return fail_open("runtime_task_queue_retry_recovery", retries.error());
        session->state_.status = ProjectStatus::open;
        session->state_.revision = session->projection_->checkpoint();
        const bool created = session->state_.revision.value == 0U;
        if (!created) {
            // Correlation IDs include this session's operation ordinal and back event-log idempotency keys. Resetting
            // the counter to one on every process open could reuse a committed key with different event contents.
            // Seed reopened sessions from the current epoch without replaying or scanning project history.
            const auto epoch_nanoseconds =
                std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::system_clock::now().time_since_epoch())
                    .count();
            if (epoch_nanoseconds > 0)
                session->next_operation_ = std::max(session->next_operation_,
                                                    static_cast<std::uint64_t>(epoch_nanoseconds));
            if (session->state_.revision.value < std::numeric_limits<std::uint64_t>::max())
                session->next_operation_ =
                    std::max(session->next_operation_, session->state_.revision.value + 1U);
        }
        open_span.attribute("recode.project.open.recovery_revision",
                            static_cast<std::int64_t>(session->state_.revision.value));
        if (session->state_.revision.value == 0) {
            const auto correlation = core::CorrelationId{core::make_identifier("open", session->next_operation_++)};
            const auto created = core::events::project_created(session->config_.id, correlation);
            if (const auto committed = session->commit(std::span{&created, 1}, std::nullopt); !committed)
                return fail_open("create_initial_project_event", committed.error());
        }
        if (const auto subscribed = session->subscribe_to_automatic_analysis(); !subscribed)
            return fail_open("analysis_trigger_subscription", subscribed.error());
        if (!session->config_.defer_task_dispatch_until_callbacks_registered) {
            session->task_dispatcher_->enable_dispatch();
            session->masm_generation_dispatcher_->enable_dispatch();
            session->masm_companion_dispatcher_->enable_dispatch();
            session->decompilation_dispatch_enabled_.store(true, std::memory_order_release);
        }
        if (const auto started = session->start_dependency_backfill_worker(); !started)
            return fail_open("dependency_backfill_start", started.error());
        if (const auto started = session->start_listing_rank_backfill_worker(); !started)
            return fail_open("listing_rank_backfill_start", started.error());
        open_span.attribute("recode.project.open.created", created);
        open_span.attribute("recode.project.open.revision", static_cast<std::int64_t>(session->state_.revision.value));
        open_span.result(created ? "created" : "reopened");
        telemetry::log(telemetry::Severity::info, "project", "Project session opened",
                       std::array{telemetry::Field{"recode.project.id", session->config_.id.value()},
                                  telemetry::Field{"recode.project.open.created", created},
                                  telemetry::Field{"recode.project.open.directory_preexisting", directory_existed},
                                  telemetry::Field{"recode.project.open.revision",
                                                   static_cast<std::int64_t>(session->state_.revision.value)}});
        return session;
    }

    /// Closes services and makes all later mutation requests fail.
    void close() noexcept {
        telemetry::Span span{"project.close", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "project"};
        span.attribute("recode.project.id", config_.id.value());
        // Join any task handler before closing project-owned resources used by its immutable query and providers.
        stop_listing_rank_backfill_worker();
        stop_dependency_backfill_worker();
        if (analysis_dispatcher_)
            analysis_dispatcher_->stop();
        if (task_dispatcher_)
            task_dispatcher_->stop();
        if (masm_generation_dispatcher_)
            masm_generation_dispatcher_->stop();
        if (masm_companion_dispatcher_)
            masm_companion_dispatcher_->stop();
        std::unique_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed) {
            span.result("already_closed");
            return;
        }
        const auto previous_status = state_.status;
        state_.status = ProjectStatus::closing;
        // Decoder lookups can be nested under pinned SQLite readers, so close revokes the separate read handle without
        // waiting for the session mutex from those callers.
        decoder_read_handle_.store({}, std::memory_order_release);
        memory_read_handle_.store({}, std::memory_order_release);
        // Keep the journal writable until an in-flight coordinator can persist its cancelled terminal marker.
        if (active_analysis_operation_)
            active_analysis_operation_->request_cancel();
        {
            // A copied in-flight callback may outlive unsubscribe, so stop its mailbox before removing the observer.
            std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            automatic_analysis_stopping_ = true;
        }
        if (automatic_analysis_subscription_) {
            bus_->unsubscribe(*automatic_analysis_subscription_);
            automatic_analysis_subscription_.reset();
        }
        if (analysis_running_)
            analysis_finished_.wait(lock, [this] { return !analysis_running_; });
        if (log_)
            log_->close();
        if (task_queue_) {
            if (const auto closed = task_queue_->close_session(runtime_session_id_); !closed)
                telemetry::log_diagnostic(telemetry::Severity::warning, "task_queue",
                                          "Unable to mark the project runtime session closed", closed.error());
        }
        state_.status = ProjectStatus::closed;
        span.attribute("recode.project.close.previous_status", project_status_name(previous_status));
        span.attribute("recode.project.close.revision", static_cast<std::int64_t>(state_.revision.value));
        span.result("closed");
        telemetry::log(telemetry::Severity::info, "project", "Project session closed",
                       std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                  telemetry::Field{"recode.project.close.revision",
                                                   static_cast<std::int64_t>(state_.revision.value)}});
    }

    /// Enables automatic native analysis after project loading and fixture writes have finished.
    /// @post A full refresh is queued so events committed while the scheduler was disabled are still analyzed.
    /// @return None; the existing worker pool receives the retained full-refresh request when available.
    void enable_automatic_analysis() {
        telemetry::Span span{"project.analysis.automatic_enable", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // A close racing project initialization must not restart background analysis on a shutting-down session.
            if (automatic_analysis_stopping_) {
                span.result("session_stopping");
                return;
            }
            if (automatic_analysis_enabled_) {
                span.result("already_enabled");
                return;
            }
            automatic_analysis_enabled_ = true;
            config_.automatic_analysis_enabled = true;
            // The loader's events were intentionally ignored while initialization owned the project write lane.
            automatic_analysis_full_refresh_required_ = true;
        }
        span.attribute("recode.analysis.automatic_scheduler.enabled", true);
        span.attribute("recode.analysis.full_refresh_required", true);
        span.result("enabled_full_refresh_requested");
        telemetry::log(telemetry::Severity::info, "analysis",
                       "Automatic native analysis enabled after project initialization",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.analysis.full_refresh_required", true}});
        schedule_pending_automatic_analysis();
    }

    /// Removes the weak event-bus observer if the owner releases this session without calling close.
    ~ProjectSession() {
        stop_dependency_backfill_worker();
        if (analysis_dispatcher_)
            analysis_dispatcher_->stop();
        if (task_dispatcher_)
            task_dispatcher_->stop();
        if (masm_generation_dispatcher_)
            masm_generation_dispatcher_->stop();
        if (masm_companion_dispatcher_)
            masm_companion_dispatcher_->stop();
        if (automatic_analysis_subscription_)
            bus_->unsubscribe(*automatic_analysis_subscription_);
        if (task_queue_)
            static_cast<void>(task_queue_->close_session(runtime_session_id_));
    }

    /// Returns the stable project identity.
    [[nodiscard]] const core::ProjectId& id() const noexcept {
        return config_.id;
    }

    /// Returns the current primary input identity after loader-established digest metadata is committed.
    /// @return Immutable artifact metadata borrowed for the active session lifetime.
    [[nodiscard]] const core::BinaryArtifact& primary_artifact() const noexcept {
        return config_.primary_artifact;
    }

    /// Returns the current lifecycle snapshot.
    [[nodiscard]] ProjectState state() const {
        std::scoped_lock lock(mutex_);
        return state_;
    }

    /// Reads one bounded project-history page from the durable SQLite event index.
    /// @param filter Backend-validated query, exact filters, snapshot watermark, and page boundary.
    /// @return Newest-first event metadata with a stable next sequence, or the storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryPage>
    event_history_page(const core::events::EventHistoryFilter& filter) const {
        return projection_store_->event_history_page(filter);
    }

    /// Reads payload bytes only for one event selected in an existing immutable history view.
    /// @param event_id Stable event identity supplied by the selected list item.
    /// @param snapshot_sequence Maximum sequence recorded by the list view.
    /// @return Inspector detail when the item belongs to that view, or an empty optional after invalidation.
    [[nodiscard]] core::Result<std::optional<core::events::EventHistoryDetail>>
    event_history_detail(std::string_view event_id, std::uint64_t snapshot_sequence) const {
        return projection_store_->event_history_detail(event_id, snapshot_sequence);
    }

    /// Reads the complete-history kind/source/target choices without hydrating event pages.
    /// @return Sorted distinct facet values or a storage diagnostic.
    [[nodiscard]] core::Result<core::events::EventHistoryFacets> event_history_facets() const {
        return projection_store_->event_history_facets();
    }

    /// Reads one bounded bookmark page from the maintained recent-order SQLite index.
    [[nodiscard]] core::Result<core::ListingBookmarkPage>
    listing_bookmarks_page(std::optional<std::uint64_t> cursor_last_modified, std::string_view cursor_id,
                           std::size_t limit) const {
        return projection_store_->listing_bookmarks_page(cursor_last_modified, cursor_id, limit);
    }

    /// Resolves the newest bookmark for each requested address with one indexed SQLite batch.
    [[nodiscard]] core::Result<std::vector<core::ListingBookmark>>
    listing_bookmarks_at_addresses(std::span<const core::Address> addresses) const {
        return projection_store_->listing_bookmarks_at_addresses(addresses);
    }

    /// Resolves one project bookmark through the SQLite primary-key index.
    [[nodiscard]] core::Result<std::optional<core::ListingBookmark>>
    listing_bookmark(std::string_view bookmark_id) const {
        return projection_store_->listing_bookmark(bookmark_id);
    }

    /// Searches bookmark state using the maintained trigram and recent-order indexes.
    [[nodiscard]] core::Result<core::ListingBookmarkSearchPage>
    search_listing_bookmarks(std::string_view query, std::optional<std::uint64_t> cursor_last_modified,
                             std::string_view cursor_id, std::size_t limit) const {
        return projection_store_->search_listing_bookmarks(query, cursor_last_modified, cursor_id, limit);
    }

    /// Commits one complete bookmark snapshot through the authoritative event log and SQLite reducer.
    [[nodiscard]] core::Result<core::Revision>
    save_listing_bookmark(core::ListingBookmark bookmark, std::string source_service = "listing") {
        std::scoped_lock session_lock{mutex_};
        if (state_.status == ProjectStatus::closed || state_.status == ProjectStatus::closing || !projection_store_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                     "Project is closed or closing"));
        const auto correlation = core::CorrelationId{core::make_identifier("bookmark", next_operation_++)};
        const auto event = core::events::bookmark_state_changed(config_.id, bookmark, correlation,
                                                                 std::move(source_service));
        const auto committed = commit(std::span{&event, 1U}, state_.revision);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits one bookmark tombstone after confirming its current primary-key row exists.
    [[nodiscard]] core::Result<core::Revision> remove_listing_bookmark(std::string_view bookmark_id) {
        std::scoped_lock session_lock{mutex_};
        if (state_.status == ProjectStatus::closed || state_.status == ProjectStatus::closing || !projection_store_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                     "Project is closed or closing"));
        const auto current = projection_store_->listing_bookmark(bookmark_id);
        if (!current)
            return std::unexpected(current.error());
        if (!*current)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Unknown bookmark"));
        const auto correlation = core::CorrelationId{core::make_identifier("bookmark-remove", next_operation_++)};
        const auto event = core::events::bookmark_removed(config_.id, std::string{bookmark_id}, correlation);
        const auto committed = commit(std::span{&event, 1U}, state_.revision);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Returns the current revision-stamped project query.
    [[nodiscard]] std::shared_ptr<const core::contracts::IProjectQuery> query() const noexcept {
        return projection_;
    }

    /// Returns the durable project task store used by queue status, mutation invalidation, and runtime dispatch.
    /// @return Shared SQLite task store, empty only after an unsupported construction path.
    [[nodiscard]] std::shared_ptr<task_queue::SqliteTaskQueue> runtime_task_queue() const noexcept {
        return task_queue_;
    }

    /// Returns the durable project artifact/dependency index used by reads and mutation impact queries.
    /// @return Shared SQLite dependency index for this project sidecar.
    [[nodiscard]] std::shared_ptr<decompilation_index::SqliteDependencyIndex> dependency_index() const noexcept {
        return dependency_index_;
    }

    /// Registers the source-layer callback used by durable one-file regeneration tasks.
    void set_generated_source_file_task_publisher(GeneratedSourceFileTaskPublisher publisher) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_source_file_task_publisher_ = std::move(publisher);
    }

    /// Registers the source-layer callback used by post-publication MASM companion tasks.
    void set_generated_masm_companion_task_publisher(GeneratedMasmCompanionTaskPublisher publisher) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_masm_companion_task_publisher_ = std::move(publisher);
    }

    /// Registers the independent section-object publisher used by the bounded MASM section lane.
    void set_generated_masm_data_section_task_publisher(GeneratedMasmDataSectionTaskPublisher publisher) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_masm_data_section_task_publisher_ = std::move(publisher);
    }

    /// Queues initialized non-code image sections after shared declarations are current.
    /// It reads only the bounded mapped-region catalog and admits work in pages of at most 128 tasks; a dedicated
    /// single-worker dispatcher caps concurrent symbol vectors and staged output memory.
    [[nodiscard]] core::Result<std::size_t>
    enqueue_masm_data_section_generation(std::uint64_t project_revision,
                                        std::uint64_t source_overlay_revision = 0U,
                                        std::uint64_t regeneration_generation = 0U,
                                        std::optional<std::int64_t> parent_task_id = std::nullopt) {
        if (!projection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM data-section task runtime is unavailable"));
        const auto query = projection_->pinned_snapshot();
        if (!query || query->current_revision().value != project_revision)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "MASM section inventory changed before task admission"));
        const auto regions = query->memory_regions();
        constexpr std::size_t maximum_pe_region_count{65'535U};
        if (regions.size() > maximum_pe_region_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Mapped section catalog exceeds the PE section-table bound"));
        std::vector<std::string> selected_region_ids;
        selected_region_ids.reserve(regions.size());
        for (const auto* region : project_session_detail::masm_data_regions(regions))
            selected_region_ids.push_back(region->id.value());
        return enqueue_masm_data_section_regions(regions, selected_region_ids, project_revision,
                                                 source_overlay_revision, regeneration_generation, parent_task_id);
    }

    /// Queues one constant-size inventory refresh request; section enumeration and 128-row task admission happen on
    /// the background MASM worker instead of the source-tree RPC request path.
    [[nodiscard]] core::Result<std::size_t>
    enqueue_masm_data_section_inventory_refresh(std::uint64_t source_overlay_revision = 0U) {
        return enqueue_masm_data_section_inventory_refresh(source_overlay_revision, 0U, std::nullopt);
    }

    /// Queues a section inventory refresh and optionally binds its generated children to a full-regeneration run.
    [[nodiscard]] core::Result<std::size_t> enqueue_masm_data_section_inventory_refresh(
        std::uint64_t source_overlay_revision, std::uint64_t regeneration_generation,
        std::optional<std::int64_t> parent_task_id) {
        if (!task_queue_ || !masm_generation_dispatcher_ || !projection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM data-section task runtime is unavailable"));
        {
            std::scoped_lock publisher_lock{generated_source_task_publisher_mutex_};
            if (!generated_masm_data_section_task_publisher_)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "MASM data-section publisher is not registered for this backend session"));
        }
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Cannot pin the MASM section inventory revision"));
        const auto request = project_session_detail::make_refresh_masm_data_section_inventory_task_request(
            query->current_revision().value, source_overlay_revision, regeneration_generation, parent_task_id);
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (enqueued->size() != 0U) {
            masm_generation_dispatcher_->enable_dispatch();
            masm_generation_dispatcher_->wake();
        }
        return enqueued->size();
    }

    /// Requeues only data-like sections that own or reference one renamed symbol address.
    /// The target-reference query uses the reverse address index; section lookup is a bounded sort/binary search over
    /// the PE section catalog, so work is proportional to incoming references rather than all project references.
    [[nodiscard]] core::Result<std::size_t>
    enqueue_masm_data_sections_for_symbol_address(const core::Address& address, std::uint64_t project_revision) {
        if (!projection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM data-section task runtime is unavailable"));
        const auto query = projection_->pinned_snapshot();
        if (!query || query->current_revision().value != project_revision)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "MASM section inventory changed before task admission"));
        const auto regions = query->memory_regions();
        constexpr std::size_t maximum_pe_region_count{65'535U};
        if (regions.size() > maximum_pe_region_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Mapped section catalog exceeds the PE section-table bound"));

        const auto data_regions = project_session_detail::masm_data_regions(regions);
        const auto region_for_address = [&data_regions](const core::Address& target)
            -> const core::MemoryRegion* {
            const auto after = std::ranges::upper_bound(
                data_regions, target, {}, [](const core::MemoryRegion* region) { return region->range.start; });
            if (after == data_regions.begin())
                return nullptr;
            const auto* candidate = *std::prev(after);
            return candidate->range.start.space == target.space && candidate->range.start.offset <= target.offset &&
                           candidate->range.end.offset >= target.offset
                       ? candidate
                       : nullptr;
        };

        std::vector<std::string> selected_region_ids;
        selected_region_ids.reserve(8U);
        const auto add_region = [&selected_region_ids](const core::MemoryRegion* region) {
            if (region != nullptr)
                selected_region_ids.push_back(region->id.value());
        };
        add_region(region_for_address(address));

        constexpr std::size_t reference_page_size{8192U};
        constexpr std::size_t maximum_symbol_incoming_references{65'536U};
        std::size_t offset{};
        for (;;) {
            const auto page = query->references_to_page_checked(address, offset, reference_page_size);
            if (!page)
                return std::unexpected(page.error());
            if (page->total_count > maximum_symbol_incoming_references)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Symbol has more incoming references than the bounded MASM refresh can inspect"));
            for (const auto& reference : page->references)
                add_region(region_for_address(reference.source));
            offset += page->references.size();
            if (offset >= page->total_count || page->references.empty())
                break;
        }
        std::ranges::sort(selected_region_ids);
        selected_region_ids.erase(std::unique(selected_region_ids.begin(), selected_region_ids.end()),
                                  selected_region_ids.end());
        return enqueue_masm_data_section_regions(regions, selected_region_ids, project_revision);
    }

    /// Returns whether this project composition supports durable physical-file regeneration.
    [[nodiscard]] bool source_regeneration_enabled() const {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        return static_cast<bool>(generated_source_file_task_publisher_);
    }

    /// Returns whether the source composition root registered MASM companion generation.
    [[nodiscard]] bool masm_companion_regeneration_enabled() const {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        return static_cast<bool>(generated_masm_companion_task_publisher_);
    }

    /// Returns whether PE data-section source artifacts have a registered generator.
    [[nodiscard]] bool masm_data_section_regeneration_enabled() const {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        return static_cast<bool>(generated_masm_data_section_task_publisher_);
    }

    /// Registers bounded generated-file layout preparation for a coordinator page before child tasks are queued.
    void set_generated_source_function_layout_preparer(GeneratedSourceFunctionLayoutPreparer preparer) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_source_function_layout_preparer_ = std::move(preparer);
    }

    /// Registers the source-layer cache invalidator used by background dependency fan-out pages.
    /// @param invalidator Backend source service that evicts only the supplied dependent function IDs.
    void set_generated_source_function_invalidator(GeneratedSourceFunctionInvalidator invalidator) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_source_function_invalidator_ = std::move(invalidator);
    }

    /// Registers the source-layer prerequisite that materializes shared headers before queued functions can include
    /// them.
    /// @param publisher Backend source service that writes current type and global declaration-owner headers.
    /// @post The initial decompilation pass cannot begin before this callback has completed successfully.
    void set_generated_project_headers_publisher(GeneratedProjectHeadersPublisher publisher) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_project_headers_publisher_ = std::move(publisher);
    }

    /// Registers background setup for unassigned globals and final marker persistence for queued shared headers.
    void set_generated_project_header_queue_callbacks(GeneratedProjectHeaderLayoutPreparer layout_preparer,
                                                       GeneratedProjectHeaderFinalizer finalizer) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_project_header_layout_preparer_ = std::move(layout_preparer);
        generated_project_header_finalizer_ = std::move(finalizer);
    }

    /// Installs the RPC-owned payload decoder and observational lifecycle callbacks before recovered runs are enabled.
    void set_analysis_task_callbacks(AnalysisTaskOptionsDecoder options_decoder,
                                    AnalysisTaskProgressPublisher progress_publisher,
                                    AnalysisTaskCompletionHandler completion_handler) {
        std::scoped_lock lock{analysis_task_callbacks_mutex_};
        analysis_task_options_decoder_ = std::move(options_decoder);
        analysis_task_progress_publisher_ = std::move(progress_publisher);
        analysis_task_completion_handler_ = std::move(completion_handler);
    }

    /// Enqueues an explicit analyzer profile as a durable, independently correlated project task.
    /// @param request_json Versioned JSON containing analyzer IDs and settings, never project entity batches.
    /// @return The durable task record accepted by the analysis lane.
    [[nodiscard]] core::Result<task_queue::TaskRecord> enqueue_analysis_run(std::string request_json) {
        if (!task_queue_ || !analysis_dispatcher_ || !projection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project analyzer task runtime is unavailable"));
        if (!analysis_dispatch_enabled_.load(std::memory_order_acquire))
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project analyzer task callbacks are not ready"));
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Cannot capture the analysis admission revision"));
        const auto operation_id = telemetry::current_operation_id().empty() ? telemetry::make_operation_id()
                                                                            : telemetry::current_operation_id();
        const auto operation_identity = operation_id.value();
        const auto parameters = nlohmann::json{{"requestId", operation_identity}}.dump();
        const task_queue::TaskRequest request{
            .queue_name = "analysis",
            .task_kind = "analysis_run",
            .deduplication_key = operation_identity,
            .payload_json = std::move(request_json),
            .input_fingerprint = {},
            .requested_revision = query->current_revision().value,
            .priority = 0,
            .parameters_json = parameters,
            .persistent = false,
            .task_name = "Analyzer run",
            .estimated_work_units = 100U,
        };
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (enqueued->empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Analysis queue did not return the admitted task"));
        const auto task = task_queue_->read_task(enqueued->front().task_id);
        if (!task)
            return std::unexpected(task.error());
        analysis_dispatcher_->wake();
        return *task;
    }

    /// Enqueues one automatic trigger batch into the same serial analyzer lane as user-selected full runs.
    /// @param full_refresh True when bounded mailbox overflow requires all-current-state native analysis.
    /// @param events Exact trigger envelopes for a delta task; the queue payload stores only their stable event IDs.
    /// @param through_sequence Highest matching trigger sequence covered by this task.
    /// @return The durable task record or a queue/projection diagnostic.
    [[nodiscard]] core::Result<task_queue::TaskRecord> enqueue_automatic_analysis_task(
        bool full_refresh, std::span<const core::events::EventEnvelope> events, std::uint64_t through_sequence) {
        if (!task_queue_ || !analysis_dispatcher_ || !projection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project analyzer task runtime is unavailable"));
        if (!full_refresh && events.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "An automatic delta task requires at least one trigger event"));
        if (events.size() > core::contracts::maximum_event_read_batch_event_count)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Automatic analyzer task exceeds its bounded event-ID count"));

        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Cannot capture the automatic analysis admission revision"));

        nlohmann::json event_ids = nlohmann::json::array();
        if (!full_refresh) {
            event_ids.get_ref<nlohmann::json::array_t&>().reserve(events.size());
            for (const auto& event : events)
                event_ids.push_back(event.event_id.value());
        }
        const auto first_sequence = events.empty() ? through_sequence : events.front().global_sequence;
        const auto last_sequence = events.empty() ? through_sequence : events.back().global_sequence;
        const std::string identity = full_refresh
                                         ? "automatic-full:" + std::to_string(through_sequence)
                                         : "automatic-delta:" + std::to_string(first_sequence) + ":" +
                                               std::to_string(last_sequence);
        const auto payload = nlohmann::json{{"version", 1U},
                                            {"fullRefresh", full_refresh},
                                            {"throughSequence", through_sequence},
                                            {"eventIds", std::move(event_ids)}}
                                 .dump();
        const auto parameters = nlohmann::json{{"kind", "analysis_delta"}, {"identity", identity}}.dump();
        const task_queue::TaskRequest request{
            .queue_name = "analysis",
            .task_kind = "analysis_delta",
            .deduplication_key = identity,
            .payload_json = payload,
            .input_fingerprint = {},
            .requested_revision = query->current_revision().value,
            .priority = 100,
            .parameters_json = parameters,
            .persistent = false,
            .restart_if_terminal = true,
            .retry_failed_terminal_only = true,
            .task_name = full_refresh ? "Automatic analyzer refresh" : "Automatic analyzer delta",
            .estimated_work_units = 100U,
        };
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (enqueued->empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Analysis queue did not return the automatic task"));
        const auto task = task_queue_->read_task(enqueued->front().task_id);
        if (!task)
            return std::unexpected(task.error());
        return *task;
    }

    /// Enables analyzer task recovery only after its payload and transport callbacks are registered.
    [[nodiscard]] core::Result<void> enable_analysis_processing() {
        {
            std::scoped_lock session_lock{mutex_};
            if (state_.status == ProjectStatus::closing || state_.status == ProjectStatus::closed)
                return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                         "Project is closing or closed"));
        }
        {
            std::scoped_lock callbacks_lock{analysis_task_callbacks_mutex_};
            if (!analysis_task_options_decoder_ || !analysis_task_progress_publisher_)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Analyzer task callbacks must be installed before analysis processing starts"));
        }
        analysis_dispatch_enabled_.store(true, std::memory_order_release);
        if (analysis_dispatcher_)
            analysis_dispatcher_->enable_dispatch();
        telemetry::log(telemetry::Severity::info, "analysis", "Durable analyzer task processing enabled",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.task_queue.name", std::string{"analysis"}},
                                  telemetry::Field{"recode.task_queue.concurrency_limit", std::int64_t{1}}});
        return {};
    }

    /// Releases deferred decompilation only after the composing backend finishes initial analysis and installs output.
    /// @return Success when the activation request is retained, or a lifecycle/output configuration diagnostic.
    [[nodiscard]] core::Result<void> enable_decompilation_processing() {
        if (source_regeneration_enabled()) {
            std::scoped_lock publisher_lock{generated_source_task_publisher_mutex_};
            if (!generated_project_headers_publisher_)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Generated project-header publisher must be installed before decompilation starts"));
        }
        {
            std::scoped_lock session_lock{mutex_};
            if (state_.status == ProjectStatus::closing || state_.status == ProjectStatus::closed)
                return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                         "Project is closing or closed"));
        }
        decompilation_activation_requested_.store(true, std::memory_order_release);
        if (task_dispatcher_)
            task_dispatcher_->wake();
        telemetry::Span span{"project.decompilation.activation_request", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task_queue.decompilation.deferred", !decompilation_dispatch_enabled_.load());
        span.attribute("recode.task_queue.activation_requested", true);
        span.attribute("recode.task_queue.initial_backfill_ready",
                       initial_decompilation_backfill_ready_.load(std::memory_order_acquire));
        span.attribute("recode.task_queue.decompilation_dispatch_enabled",
                       decompilation_dispatch_enabled_.load(std::memory_order_acquire));
        span.attribute("recode.source.generated_project_headers_published",
                       generated_project_headers_published_.load(std::memory_order_acquire));
        span.result("retained");
        return {};
    }

    /// Returns one indexed page of functions whose current artifact depends on the requested stable entity.
    /// @param key Stable entity category/identity and optional facet to resolve.
    /// @param after_function_identity Exclusive cursor from the previous page, or empty for the first page.
    /// @param limit Maximum number of function identities returned, bounded by the index to 500.
    /// @return Dependent function IDs with coverage certainty and indexed revision.
    [[nodiscard]] core::Result<decompilation_index::DependentFunctionPage>
    dependent_functions(const decompilation_index::DependencyKey& key, std::string_view after_function_identity,
                        std::uint32_t limit) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project dependency index is unavailable"));
        return dependency_index_->query_dependents(key, after_function_identity, limit);
    }

    /// Returns one bounded source-file page for a semantic dependency key.
    [[nodiscard]] core::Result<decompilation_index::DependentSourceFilePage>
    dependent_source_files(const decompilation_index::DependencyKey& key,
                           const core::SourceFileIdentity& after_source_file, std::uint32_t limit) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->query_dependent_source_files(
            decompilation_index::SourceFileDependencyKind::entity, key, {}, after_source_file, limit);
    }

    /// Returns source files that directly include one typed generated-file identity.
    [[nodiscard]] core::Result<decompilation_index::DependentSourceFilePage>
    dependent_source_includers(const core::SourceFileIdentity& included_file,
                               const core::SourceFileIdentity& after_source_file, std::uint32_t limit) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->query_dependent_source_files(
            decompilation_index::SourceFileDependencyKind::included_file, {}, included_file, after_source_file,
            limit);
    }

    /// Returns source files that include any typed owner currently mapped to the same physical path.
    [[nodiscard]] core::Result<decompilation_index::DependentSourceFilePage>
    dependent_source_includers(std::span<const core::SourceFileIdentity> included_files,
                               const core::SourceFileIdentity& after_source_file, std::uint32_t limit) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->query_dependent_source_files(included_files, after_source_file, limit);
    }

    /// Resolves every typed source owner recorded for one exact relative path through the path index.
    [[nodiscard]] core::Result<std::vector<core::SourceFileIdentity>>
    source_file_identities_by_path(std::string_view relative_path) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_identities_by_path(relative_path);
    }

    /// Reads source-file records for a bounded set of exact output paths using one SQLite path-index query.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records_by_paths(std::span<const std::string> relative_paths) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_records_by_paths(relative_paths);
    }

    /// Resolves source-file display paths for one bounded reverse-index result page with a single set query.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records(std::span<const core::SourceFileIdentity> identities) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_records(identities);
    }

    /// Resolves the published subset of a bounded source-file identity set.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records_if_present(std::span<const core::SourceFileIdentity> identities) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_records_if_present(identities);
    }

    /// Reads the indexed maximum revision of any published generated-source file.
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_project_revision() const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->latest_source_file_project_revision();
    }

    /// Reads the indexed maximum generation of any published generated-source file.
    [[nodiscard]] core::Result<std::uint64_t> latest_source_file_generation() const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->latest_source_file_generation();
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map(const core::SourceFileIdentity& identity) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_source_map(identity);
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapPage>>
    source_file_source_map_page(const core::SourceFileIdentity& identity,
                                std::span<const core::SourceMaterializationSourceMapEntity> entity_filter,
                                std::optional<std::uint64_t> after_ordinal, std::size_t limit) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_source_map_page(identity, entity_filter, after_ordinal, limit);
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationFunctionMapPage>>
    source_function_map_page(std::string_view function_identity,
                             core::SourceMaterializationFunctionMapKind map_kind,
                             std::optional<std::uint64_t> after_ordinal, std::size_t limit) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_function_map_page(function_identity, map_kind, after_ordinal, limit);
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_candidates(const core::SourceFileIdentity& identity, std::uint32_t line,
                                      std::uint32_t column) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_source_map_candidates(identity, line, column);
    }

    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapSnapshot>>
    source_file_source_map_entries_for_lines(const core::SourceFileIdentity& identity,
                                             std::span<const std::uint32_t> lines, std::size_t limit) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_source_map_entries_for_lines(identity, lines, limit);
    }

    /// Reads linker identities committed with one published generated-source generation.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_file_function_linkages(const core::SourceFileIdentity& identity) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_function_linkages(identity);
    }

    /// Resolves current generated linker identities for one bounded function batch.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionLinkage>>
    source_function_linkages(std::span<const std::string> function_ids) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_function_linkages(function_ids);
    }

    /// Resolves exact global linker identities committed with current source generations.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationGlobalLinkage>>
    source_global_linkages(std::span<const std::string> global_ids) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_global_linkages(global_ids);
    }

    /// Returns aggregate state for the project's durable decompilation queue.
    /// @return Pending, running, retry, terminal-failure, and historical counts.
    [[nodiscard]] core::Result<task_queue::QueueCounts> runtime_task_counts() const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->counts("decompilation");
    }

    /// Returns O(1) decompilation coverage totals maintained by the dependency index.
    [[nodiscard]] core::Result<decompilation_index::DecompilationWorkSummary>
    runtime_decompilation_work_summary() const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project decompilation index is unavailable"));
        return dependency_index_->decompilation_work_summary();
    }

    /// Returns compact dependency and published-source coverage without materializing function inventories.
    [[nodiscard]] core::Result<decompilation_index::DependencyCoverageSummary>
    runtime_dependency_coverage_summary() const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project dependency index is unavailable"));
        return dependency_index_->coverage();
    }

    /// Resolves the permanent all-internal-functions task by its kind and explicit parameters.
    [[nodiscard]] core::Result<std::optional<task_queue::TaskRecord>> runtime_decompile_all_task() const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->find_task("decompilation", "source_refresh",
                                      project_session_detail::serialize_decompile_all_parameters(),
                                      "all_functions");
    }

    /// Resolves the stable project-header generation row from the shared source-refresh coordinator.
    [[nodiscard]] core::Result<std::optional<task_queue::TaskRecord>> runtime_project_headers_task() const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->find_task("decompilation", "source_refresh",
                                      project_session_detail::serialize_project_headers_parameters(),
                                      "project_headers");
    }

    /// Enqueues initial shared-header generation and opens the durable dispatcher so its existing file children run.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> enqueue_project_headers_generation(
        std::uint64_t regeneration_generation = 0U,
        std::optional<std::int64_t> parent_task_id = std::nullopt) {
        if (!task_queue_ || !projection_ || !task_dispatcher_ || !source_regeneration_enabled())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Project header generation requires the source publisher and durable task runtime"));
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project header generation requires a current project snapshot"));
        const auto revision = query->current_revision().value;
        project_session_detail::ProjectHeadersTask initial;
        initial.project_revision = revision;
        initial.regeneration_generation = regeneration_generation;
        const auto initial_payload = project_session_detail::serialize_project_headers_task(initial);
        const task_queue::TaskRequest request{
            .queue_name = "decompilation",
            .task_kind = "source_refresh",
            .deduplication_key = "project_headers",
            .payload_json = initial_payload,
            .input_fingerprint = std::to_string(revision) + ";" + std::to_string(regeneration_generation),
            .requested_revision = revision,
            .priority = 20,
            .parameters_json = project_session_detail::serialize_project_headers_parameters(),
            .parent_task_id = parent_task_id,
            .persistent = true,
            .restart_if_terminal = true,
            .retry_failed_terminal_only = true,
            .restart_payload_json = initial_payload,
            .task_name = "Generate project headers"};
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        task_dispatcher_->enable_dispatch();
        task_dispatcher_->wake();
        telemetry::log(telemetry::Severity::info, "task_queue",
                       "Queued generated project headers through source refresh",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.task.id", enqueued->front().task_id},
                                  telemetry::Field{"recode.project.revision", static_cast<std::int64_t>(revision)}});
        return enqueued->front();
    }

    /// Starts or reuses the permanent project-wide task after function indexing is ready.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_decompile_all_functions() {
        if (!task_queue_ || !dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project task queue or decompilation index is unavailable"));
        const auto backfill = dependency_index_->backfill_progress();
        if (!backfill)
            return std::unexpected(backfill.error());
        const auto query = projection_->pinned_snapshot();
        if (!query || !backfill->has_value() || !backfill->value().enumeration_complete ||
            backfill->value().project_revision != query->current_revision().value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Function indexing is still in progress; retry after project opening"));
        const auto summary = dependency_index_->decompilation_work_summary();
        if (!summary)
            return std::unexpected(summary.error());
        if (summary->indexed_revision != query->current_revision().value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Decompilation coverage is still catching up with the project"));
        project_session_detail::DecompileAllFunctionsTask initial;
        initial.project_revision = query->current_revision().value;
        initial.total_functions = summary->pending_functions;
        const auto initial_payload = project_session_detail::serialize_decompile_all_task(initial);
        project_session_detail::DecompileAllFunctionsTask restart;
        restart.project_revision = query->current_revision().value;
        restart.total_functions = summary->pending_functions;
        const auto existing = runtime_decompile_all_task();
        if (!existing)
            return std::unexpected(existing.error());
        const auto current_task = existing->value_or(task_queue::TaskRecord{});
        if (summary->pending_functions == 0U && existing->has_value() &&
            current_task.status == "completed" &&
            current_task.result_key != "all_internal_functions_sources_partial")
            return task_queue::EnqueueResult{current_task.task_id, true, false};
        const bool terminal = existing->has_value() &&
                              (current_task.status == "completed" || current_task.status == "failed" ||
                               current_task.status == "cancelled" || current_task.status == "superseded");
        const bool retry_partial_source_refresh =
            terminal && current_task.result_key == "all_internal_functions_sources_partial";
        if (retry_partial_source_refresh)
            restart.worklist_run_id = current_task.current_run_id;
        const auto restart_payload = project_session_detail::serialize_decompile_all_task(restart);
        const auto revision = query->current_revision().value;
        const task_queue::TaskRequest request{
            .queue_name = "decompilation",
            .task_kind = "source_refresh",
            .deduplication_key = "all_functions",
            .payload_json = retry_partial_source_refresh ? restart_payload : initial_payload,
            .input_fingerprint = std::to_string(revision),
            .requested_revision = revision,
            .priority = project_session_detail::project_decompile_all_priority,
            .parameters_json = project_session_detail::serialize_decompile_all_parameters(),
            .persistent = true,
            .restart_if_terminal = terminal,
            .restart_payload_json = restart_payload,
            .task_name = "Decompile all functions"};
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (task_dispatcher_)
            task_dispatcher_->wake();
        return enqueued->front();
    }

    /// Regenerates every physical source/MASM artifact from persisted native results without queuing decompilation.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_full_source_regeneration(
        bool masm_only = false, bool function_asm_only = false) {
        if (!task_queue_ || !dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project task queue or decompilation index is unavailable"));
        if (masm_only && function_asm_only)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "MASM-only and function-assembly-only modes are mutually exclusive"));
        if (((!masm_only && !function_asm_only) && !source_regeneration_enabled()) ||
            !masm_companion_regeneration_enabled() ||
            (!function_asm_only && !masm_data_section_regeneration_enabled()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                function_asm_only ? "Function assembly regeneration requires the MASM companion publisher"
                : masm_only ? "MASM-only regeneration requires MASM companion and PE section publishers"
                          : "Full source regeneration requires C++, MASM companion and PE section publishers"));
        const auto backfill = dependency_index_->backfill_progress();
        if (!backfill)
            return std::unexpected(backfill.error());
        const auto query = projection_->pinned_snapshot();
        if (!query || !backfill->has_value() || !backfill->value().enumeration_complete ||
            backfill->value().project_revision != query->current_revision().value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Function indexing is still in progress; retry after project opening"));
        const auto summary = dependency_index_->decompilation_work_summary();
        if (!summary)
            return std::unexpected(summary.error());
        if (summary->indexed_revision != query->current_revision().value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Decompilation coverage is still catching up with the project"));
        project_session_detail::DecompileAllFunctionsTask initial;
        initial.project_revision = query->current_revision().value;
        initial.total_functions = summary->eligible_functions;
        initial.function_scan_complete = true;
        initial.source_only = true;
        initial.masm_only = masm_only || function_asm_only;
        initial.function_asm_only = function_asm_only;
        initial.source_files_complete = initial.masm_only;
        const auto initial_payload = project_session_detail::serialize_decompile_all_task(initial);
        const auto revision = query->current_revision().value;
        const auto task_scope = function_asm_only
                                    ? project_session_detail::serialize_function_asm_regeneration_parameters()
                                    : project_session_detail::serialize_full_source_regeneration_parameters(masm_only);
        const task_queue::TaskRequest request{
            .queue_name = "decompilation",
            .task_kind = "source_refresh",
            .deduplication_key = function_asm_only ? "all_function_asm_artifacts"
                                                   : masm_only ? "all_masm_artifacts" : "all_source_artifacts",
            .payload_json = initial_payload,
            .input_fingerprint = std::to_string(revision) +
                                 (function_asm_only ? ";function-asm-only-full-regeneration"
                                  : masm_only ? ";masm-only-full-regeneration" : ";source-only-full-regeneration"),
            .requested_revision = revision,
            .priority = project_session_detail::project_decompile_all_priority,
            .parameters_json = task_scope,
            .persistent = true,
            .restart_if_terminal = true,
            .restart_payload_json = initial_payload,
            .task_name = function_asm_only ? "Regenerate all function assembly"
                         : masm_only ? "Regenerate all MASM artifacts" : "Regenerate all source and MASM artifacts"};
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (task_dispatcher_)
            task_dispatcher_->wake();
        return enqueued->front();
    }

    /// Queues a bounded MASM-only refresh for selected function companions or indexed PE-section artifacts.
    [[nodiscard]] core::Result<task_queue::EnqueueResult>
    start_targeted_masm_regeneration(std::span<const std::string> requested_paths) {
        constexpr std::size_t maximum_selected_paths{128U};
        if (requested_paths.empty() || requested_paths.size() > maximum_selected_paths)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Targeted MASM regeneration requires 1 to 128 output paths"));
        if (!task_queue_ || !dependency_index_ || !projection_ || !masm_companion_regeneration_enabled() ||
            !masm_data_section_regeneration_enabled())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Targeted MASM regeneration requires both MASM publishers"));
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Cannot pin the project while resolving selected MASM paths"));

        std::vector<std::string> owner_paths;
        owner_paths.reserve(requested_paths.size());
        std::map<std::string, std::string, std::less<>> function_path_to_owner;
        for (const auto& requested_path : requested_paths) {
            if (requested_path.empty() || requested_path.size() > 4096U ||
                std::filesystem::path{requested_path}.lexically_normal().generic_string() != requested_path ||
                requested_path.starts_with("../") || requested_path == "..")
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Selected MASM paths must be normalized project-relative paths"));
            if (requested_path.starts_with("functions/") && requested_path.ends_with(".asm")) {
                auto owner_path = requested_path;
                owner_path.replace(owner_path.size() - 4U, 4U, ".cpp");
                function_path_to_owner.emplace(requested_path, owner_path);
                owner_paths.push_back(std::move(owner_path));
            } else if (requested_path.starts_with("asm/") &&
                       (requested_path.ends_with(".asm") || requested_path.ends_with(".inc"))) {
                owner_paths.push_back(requested_path);
            } else {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Targeted MASM paths must be under functions/ with .asm or asm/ with .asm/.inc"));
            }
        }
        std::ranges::sort(owner_paths);
        owner_paths.erase(std::unique(owner_paths.begin(), owner_paths.end()), owner_paths.end());
        const auto records = dependency_index_->source_file_records_by_paths(owner_paths);
        if (!records)
            return std::unexpected(records.error());
        std::map<std::string, std::vector<const decompilation_index::SourceFileIndexRecord*>, std::less<>>
            records_by_path;
        for (const auto& record : *records)
            records_by_path[record.relative_path].push_back(&record);

        std::vector<core::SourceFileIdentity> selected_identities;
        selected_identities.reserve(requested_paths.size());
        std::size_t unresolved_path_count{};
        for (const auto& requested_path : requested_paths) {
            const auto function_owner = function_path_to_owner.find(requested_path);
            if (function_owner != function_path_to_owner.end()) {
                const auto found = records_by_path.find(function_owner->second);
                bool selected{};
                if (found != records_by_path.end())
                    for (const auto* record : found->second)
                        if (project_session_detail::is_generated_cpp_source_file(record->identity)) {
                            selected_identities.push_back(record->identity);
                            selected = true;
                        }
                if (!selected)
                    ++unresolved_path_count;
                continue;
            }
            const auto found = records_by_path.find(requested_path);
            bool selected{};
            if (found != records_by_path.end())
                for (const auto* record : found->second) {
                    const auto& metadata = record->artifact_metadata;
                    if (!metadata || metadata->kind != "masm_data_section_part" || metadata->owner_id.empty() ||
                        metadata->part_index == 0U ||
                        record->identity != project_session_detail::masm_data_section_part_source_identity(
                                                metadata->owner_id, metadata->part_index) ||
                        record->relative_path != project_session_detail::masm_data_section_part_relative_path(
                                                     metadata->artifact_name, metadata->part_index))
                        continue;
                    selected_identities.push_back(record->identity);
                    selected = true;
                }
            if (!selected)
                ++unresolved_path_count;
        }
        if (unresolved_path_count != 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                std::to_string(unresolved_path_count) +
                    " selected MASM paths have no current indexed function or PE-section owner"));
        std::ranges::sort(selected_identities);
        selected_identities.erase(std::unique(selected_identities.begin(), selected_identities.end()),
                                  selected_identities.end());
        if (selected_identities.empty() || selected_identities.size() > 500U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Selected MASM artifacts exceed the 500-owner worklist limit"));

        project_session_detail::SourceRefreshImpactTask state;
        state.source_file_seeds = std::move(selected_identities);
        state.masm_only = true;
        state.source_files_complete = true;
        state.function_discovery_complete = true;
        state.functions_complete = true;
        state.entity_file_discovery_complete = true;
        state.include_file_discovery_complete = true;
        state.pending_file_discovery_complete = true;
        state.project_revision = query->current_revision().value;
        const auto fingerprint = project_session_detail::source_refresh_impact_generation_fingerprint(state);
        const auto payload = project_session_detail::serialize_source_refresh_impact_task(state);
        const task_queue::TaskRequest request{
            .queue_name = "decompilation",
            .task_kind = "source_refresh",
            .deduplication_key = "targeted-masm-refresh-" + fingerprint,
            .payload_json = payload,
            .input_fingerprint = fingerprint,
            .requested_revision = state.project_revision,
            .priority = project_session_detail::project_decompile_all_priority,
            .parameters_json = project_session_detail::serialize_source_refresh_impact_parameters(fingerprint),
            .persistent = true,
            .restart_if_terminal = true,
            .task_name = "Regenerate selected MASM artifacts"};
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (task_dispatcher_)
            task_dispatcher_->wake();
        return enqueued->front();
    }

    /// Applies a lifecycle transition to one permanent task and wakes workers after resume or restart.
    [[nodiscard]] core::Result<task_queue::TaskRecord>
    control_runtime_task(std::int64_t task_id, task_queue::TaskControlAction action) {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        const auto task = task_queue_->control_task(task_id, action);
        if (!task)
            return std::unexpected(task.error());
        if (action == task_queue::TaskControlAction::resume || action == task_queue::TaskControlAction::restart) {
            if (task->queue_name == "masm_generation" && masm_generation_dispatcher_) {
                masm_generation_dispatcher_->enable_dispatch();
                masm_generation_dispatcher_->wake();
            } else if (task->queue_name == "masm_companion_generation" && masm_companion_dispatcher_) {
                masm_companion_dispatcher_->enable_dispatch();
                masm_companion_dispatcher_->wake();
            } else if (task_dispatcher_) {
                task_dispatcher_->wake();
            }
        }
        return task;
    }

    /// Reads a bounded execution history for one permanent task.
    [[nodiscard]] core::Result<std::vector<task_queue::TaskRunRecord>>
    runtime_task_runs(std::int64_t task_id, std::uint32_t limit = 20U) const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->runs(task_id, limit);
    }

    /// Reads the resumable dependency scanner cursor so observers can distinguish an empty queue from unfinished
    /// admission.
    /// @return Persistent backfill progress or a storage diagnostic when the dependency index is unavailable.
    [[nodiscard]] core::Result<std::optional<decompilation_index::DependencyBackfillProgress>>
    runtime_dependency_backfill_progress() const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project dependency index is unavailable"));
        return dependency_index_->backfill_progress();
    }

    /// Returns the effective decompilation lane policy used by the local dispatcher.
    /// @return Persisted enabled and concurrency settings, or a storage diagnostic.
    [[nodiscard]] core::Result<task_queue::QueueConfiguration> runtime_task_configuration() const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->configuration("decompilation");
    }

    /// Returns a bounded metadata page for queue inspection without exposing serialized handler inputs.
    /// @param after_task_id Exclusive descending durable task cursor; zero starts from the newest retained row.
    /// @param limit Maximum queue rows in the page, bounded by the store to 500.
    /// @param status Optional exact task lifecycle state.
    /// @param task_kind Optional exact handler kind.
    /// @param function_identity Optional literal function identity prefix.
    /// @param search_text Optional literal substring searched by the durable SQLite task-history index.
    /// @return Task lifecycle rows ordered by durable task ID.
    [[nodiscard]] core::Result<std::vector<task_queue::TaskPageRecord>>
    runtime_task_page(std::int64_t after_task_id, std::uint32_t limit,
                      std::optional<std::string_view> status = std::nullopt,
                      std::optional<std::string_view> function_identity = std::nullopt,
                      std::optional<std::string_view> search_text = std::nullopt,
                      std::optional<std::string_view> task_kind = std::nullopt,
                      std::string_view queue_name = "decompilation") const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->list(queue_name, after_task_id, limit, status, function_identity, search_text,
                                 task_kind);
    }

    /// Reads a durable source/CFG/DFG result only when it matches the current pinned function input identity.
    /// @param function_identity Stable function ID selected by the current query model.
    /// @param prototype_revision Optional caller revision for ABI-only reuse during an identical forced refresh.
    /// @return Current matching artifact, empty on a cache miss or removed function, or a storage diagnostic.
    [[nodiscard]] core::Result<std::optional<decompilation_index::FunctionArtifactEnvelope>>
    durable_artifact(std::string_view function_identity,
                     std::optional<core::Revision> prototype_revision = std::nullopt) const {
        if (!dependency_index_ || function_identity.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Durable artifact lookup requires an open index and function ID"));
        const auto pinned = projection_->pinned_snapshot();
        if (!pinned)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                      "No immutable project query is available for artifact lookup"));
        if (prototype_revision && pinned->current_revision() != *prototype_revision)
            return std::optional<decompilation_index::FunctionArtifactEnvelope>{};
        const auto function = pinned->function_by_identity(function_identity);
        if (!function)
            return std::unexpected(function.error());
        if (!function->has_value())
            return std::optional<decompilation_index::FunctionArtifactEnvelope>{};
        const auto fingerprint =
            decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(function->value());
        return dependency_index_->get_artifact(function_identity, fingerprint,
                                               prototype_revision ? std::optional{prototype_revision->value}
                                                                  : std::nullopt);
    }

    /// Reads terminal no-code identities so source publication can omit functions without a valid instruction.
    /// @return Sorted identities whose current durable decompilation task recorded a no-code result, or a storage
    /// error.
    [[nodiscard]] core::Result<std::vector<std::string>> no_code_function_identities() const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project decompilation index is unavailable"));
        return dependency_index_->no_code_function_identities();
    }

    /// Enqueues missing durable work and waits until its current artifact has been atomically published.
    /// @param function_identity Stable function ID selected from the current project snapshot.
    /// @param timeout Maximum caller wait; durable work remains queued if this observation times out.
    /// @param force_refresh Whether to enqueue a successor even when a same-fingerprint artifact already exists.
    /// @param cancellation Caller-owned signal that ends only this wait; already-enqueued durable work remains
    /// available.
    /// @return Current native artifact, or an error describing queue, worker, timeout, cancellation, or
    /// revision failure.
    [[nodiscard]] core::Result<decompilation_index::FunctionArtifactEnvelope> materialize_durable_artifact(
        std::string_view function_identity, std::chrono::milliseconds timeout = std::chrono::minutes{10},
        bool force_refresh = false, std::stop_token cancellation = {}) {
        if (function_identity.empty() || timeout <= std::chrono::milliseconds::zero())
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Durable artifact materialization requires a function and positive timeout"));
        if (!task_queue_ || !dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Durable decompilation queue is unavailable"));
        const auto query_snapshot = projection_->pinned_snapshot();
        if (!query_snapshot)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "No immutable project query is available for decompilation"));
        const auto selected = query_snapshot->function_by_identity(function_identity);
        if (!selected)
            return std::unexpected(selected.error());
        if (!selected->has_value() || selected->value().external)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Function is unavailable for local decompilation"));

        const auto fingerprint = decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(selected->value());
        if (!force_refresh) {
            if (const auto current = dependency_index_->get_artifact(function_identity, fingerprint); !current)
                return std::unexpected(current.error());
            else if (current->has_value())
                return std::move(current->value());
        }
        if (!force_refresh) {
            const auto terminal_no_code = dependency_index_->has_no_code_result(function_identity, fingerprint);
            if (!terminal_no_code)
                return std::unexpected(terminal_no_code.error());
            if (*terminal_no_code)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::unsupported,
                    "This function has no complete instruction inside its imported body range",
                    "Repair or reanalyze the function body before requesting a native source artifact."));
        }
        if (cancellation.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Stopped waiting for durable function decompilation",
                                                     "The durable task queue remains intact for a later reader."));

        // Pending requests coalesce, but a claimed task is immutable: even an identical request becomes a successor
        // so the active worker cannot absorb work that arrived after it began executing.
        const task_queue::TaskRequest request{
            .queue_name = "decompilation",
            .task_kind = "decompile_function",
            .deduplication_key = std::string(function_identity),
            .function_identity = std::string(function_identity),
            .payload_json = project_session_detail::serialize_task_options(
                project_session_detail::DurableTaskOptions{.force_native_decompilation = force_refresh}),
            .input_fingerprint = fingerprint,
            .requested_revision = query_snapshot->current_revision().value,
            .priority = 0,
            .gate_batch_id = std::nullopt,
            .parameters_json = project_session_detail::serialize_function_task_parameters(function_identity),
            .task_name = [&] {
                const std::array<std::string, 1> identities{std::string{function_identity}};
                const auto names = project_session_detail::decompile_function_task_names(*query_snapshot, identities);
                const auto found = names.find(std::string{function_identity});
                return found == names.end() ? project_session_detail::decompile_function_task_name(function_identity)
                                            : found->second;
            }(),
        };
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (enqueued->empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Durable decompilation request returned no task identity"));
        if (task_dispatcher_)
            task_dispatcher_->wake();
        auto task_id = enqueued->front().task_id;
        const auto deadline = std::chrono::steady_clock::now() + timeout;
        telemetry::Span span{"task_queue.artifact.await", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.id", std::string(function_identity));
        span.attribute("recode.task.id", task_id);

        while (std::chrono::steady_clock::now() < deadline) {
            // Project close joins the source worker, so cancellation must release this waiter while durable queue work
            // remains available to another caller or a later project session.
            if (cancellation.stop_requested()) {
                span.result("cancelled");
                return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                         "Stopped waiting for durable function decompilation",
                                                         "The durable task queue remains intact for a later reader."));
            }
            const auto latest = projection_->pinned_snapshot();
            if (!latest)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Project query became unavailable while awaiting decompilation"));
            const auto latest_function = latest->function_by_identity(function_identity);
            if (!latest_function)
                return std::unexpected(latest_function.error());
            if (!latest_function->has_value() || latest_function->value().external)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Function changed or disappeared while decompilation was queued"));
            const auto latest_fingerprint =
                decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(latest_function->value());
            if (latest_fingerprint != fingerprint)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Function inputs changed while awaiting durable decompilation; retry against the current revision"));
            const auto task = task_queue_->read_task(task_id);
            if (!task)
                return std::unexpected(task.error());
            if (task->status == "failed" || task->status == "cancelled") {
                const auto detail = task->last_error.empty() ? task->result_key : task->last_error;
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Durable decompilation did not publish a function artifact",
                                                     detail);
                span.fail(error, task->status);
                return std::unexpected(error);
            }
            const auto artifact = dependency_index_->get_artifact(function_identity, fingerprint);
            if (!artifact)
                return std::unexpected(artifact.error());
            if (artifact->has_value()) {
                span.result("artifact_published");
                return std::move(artifact->value());
            }
            if (task->status == "completed" || task->status == "superseded") {
                // A durable no-code completion intentionally has no artifact. Treat its result key as terminal here;
                // otherwise this waiter would create successor rows forever for an unchanged impossible body range.
                if (task->status == "completed" && task->result_key.starts_with("no_code:")) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::unsupported,
                        "This function has no complete instruction inside its imported body range",
                        "Repair or reanalyze the function body before requesting a native source artifact.");
                    span.attribute("recode.task.decompilation_outcome", "no_code");
                    span.result("no_code");
                    return std::unexpected(error);
                }
                // A newer request may arrive after this generation commits but before its waiter observes the
                // artifact; the index then correctly hides the old result, so join or create the pending successor.
                const auto successor = task_queue_->enqueue_page(std::span{&request, 1U});
                if (!successor)
                    return std::unexpected(successor.error());
                if (successor->empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Decompilation without a current artifact did not produce a successor task identity"));
                task_id = successor->front().task_id;
                if (task_dispatcher_)
                    task_dispatcher_->wake();
                continue;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{50});
        }
        const auto error = core::Error::make(core::DiagnosticCode::timeout,
                                             "Timed out while awaiting durable function decompilation",
                                             "The queued task remains available; retry the read or inspect taskQueue/status.");
        span.fail(error, "wait_timeout");
        return std::unexpected(error);
    }

    /// Persists RPC-ready presentation JSON alongside the matching durable native artifact.
    /// @param function_identity Stable function ID selected by the current query model.
    /// @param input_fingerprint Native input fingerprint that must still own the artifact row.
    /// @param presentation_json Versioned generated source, High-Pcode DTOs, locals, and source mappings.
    /// @return Success, or a stale-generation/storage diagnostic without changing canonical project state.
    [[nodiscard]] core::Result<void> cache_presentation_artifact(std::string_view function_identity,
                                                                   std::string_view input_fingerprint,
                                                                   std::string_view presentation_json) {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project dependency index is unavailable"));
        return dependency_index_->cache_presentation_artifact(function_identity, input_fingerprint, presentation_json);
    }

    /// Rebuilds the type/field page index after migration publishes generated-source member records.
    [[nodiscard]] core::Result<void> rebuild_type_search_page_projection() {
        std::scoped_lock lock{mutex_};
        if (state_.status == ProjectStatus::closed || !projection_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::project_closed,
                "Type-search page projection rebuild requires an open project session"));
        return projection_store_->rebuild_type_search_page_projection();
    }

    /// Streams normalized migration rows into the ordinary project event and listing-chunk stores.
    /// @param read_entity Pulls the next provider-neutral entity from a bounded stream; empty means end-of-stream.
    /// @param format_id Stable migration format identity registered by a provider.
    /// @param source_name Display-safe source Program name.
    /// @param source_path Canonical file or folder path selected for migration.
    /// @param source_snapshot_id Provider identity or digest describing the exported source state.
    /// @param extraction_entities Source-side family totals and current extraction progress.
    /// @param source_metadata_json Provider-neutral source metadata retained for the completion response only.
    /// @return Durable revision and measured project storage totals, or a model/event diagnostic.
    [[nodiscard]] core::Result<ProjectMigrationCommitSummary> import_migration_stream(
        const core::contracts::MigrationEntityReader& read_entity, std::string format_id, std::string source_name,
        std::string source_path, std::string source_snapshot_id,
        std::string source_metadata_json,
        const std::vector<core::contracts::MigrationEntityProgress>& extraction_entities,
        const core::contracts::MigrationEntityProgressReader& extraction_progress,
        const core::contracts::MigrationProgressHandler& report) {
        std::scoped_lock lock{mutex_};
        if (state_.status == ProjectStatus::closed || !object_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::project_closed, "Project migration requires an open project session"));
        if (!projection_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Project migration requires an open SQLite projection store"));
        project_session_detail::BulkProjectionBuildCacheScope projection_cache_scope{projection_store_.get()};
        const auto bulk_projection_build = projection_store_->begin_bulk_projection_build();
        const bool bulk_projection_build_enabled = bulk_projection_build.has_value();
        if (!bulk_projection_build)
            telemetry::log(telemetry::Severity::warning, "storage",
                           "Continuing project migration without the optional bulk SQLite cache reservation",
                           std::array{telemetry::Field{"recode.error.message", bulk_projection_build.error().message}});
        telemetry::Span span{"project.migration.materialize_project_entities", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.migration.format_id", format_id);
        static_cast<void>(source_name);
        static_cast<void>(source_path);
        static_cast<void>(source_metadata_json);
        if (!read_entity)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Project migration requires a normalized entity stream"));
        const auto correlation = core::CorrelationId{core::make_identifier("migration", next_operation_++)};
        // Migration is a single explicit bulk operation, so one bounded atomic batch avoids repeated event-log flushes
        // and SQLite transactions. The payload cap stays below the event store's 64 MiB input limit.
        constexpr std::size_t maximum_event_batch_count{16'384U};
        // Reference parts average a few MiB; 48 MiB reduces commit frequency while keeping the extra transient
        // payload and encoding buffers bounded to 16 MiB each over the previous 32 MiB ceiling.
        constexpr std::size_t maximum_event_batch_payload_bytes{48U * 1024U * 1024U};
        std::vector<core::events::EventDraft> event_batch;
        event_batch.reserve(maximum_event_batch_count);
        std::size_t event_batch_payload_bytes{};
        std::size_t queued_events_since_progress{};
        std::string last_queued_entity_kind;
        std::uint64_t materialized_entity_count{};
        std::uint64_t unsupported_entity_count{};
        std::uint64_t instruction_count{};
        std::uint64_t committed_event_batch_count{};
        std::uint64_t maximum_committed_event_batch_payload_bytes{};
        std::uint64_t transformed_event_batch_split_count{};
        std::size_t transformed_event_batch_max_split_depth{};
        std::uint64_t extraction_work{};
        for (const auto& entity : extraction_entities)
            extraction_work = entity.total > std::numeric_limits<std::uint64_t>::max() - extraction_work
                                  ? std::numeric_limits<std::uint64_t>::max()
                                  : extraction_work + entity.total;
        const auto base_total_work = extraction_work > std::numeric_limits<std::uint64_t>::max() / 2U
                                         ? std::numeric_limits<std::uint64_t>::max()
                                         : extraction_work * 2U;
        const auto current_extraction_entities = [&] {
            auto entities = extraction_progress ? extraction_progress() : extraction_entities;
            return entities.empty() ? extraction_entities : entities;
        };
        const auto completed_extraction_work = [&] {
            std::uint64_t completed{};
            for (const auto& entity : current_extraction_entities())
                completed = entity.completed > std::numeric_limits<std::uint64_t>::max() - completed
                                ? std::numeric_limits<std::uint64_t>::max()
                                : completed + entity.completed;
            return completed;
        };
        auto projection_entities = extraction_entities;
        for (auto& entity : projection_entities) {
            entity.completed = 0U;
            entity.complete = entity.total == 0U;
        }
        std::optional<std::size_t> search_index_progress_index;
        std::uint64_t total_work = base_total_work;
        if (bulk_projection_build_enabled) {
            const auto symbol_entity = std::ranges::find(
                extraction_entities, "symbol", &core::contracts::MigrationEntityProgress::kind);
            if (symbol_entity != extraction_entities.end() && symbol_entity->total > 0U) {
                search_index_progress_index = projection_entities.size();
                projection_entities.push_back(core::contracts::MigrationEntityProgress{
                    .kind = "symbol_search_index",
                    .display_name = "Global search index",
                    .completed = 0U,
                    .total = symbol_entity->total,
                    .complete = false});
                total_work = symbol_entity->total > std::numeric_limits<std::uint64_t>::max() - total_work
                                 ? std::numeric_limits<std::uint64_t>::max()
                                 : total_work + symbol_entity->total;
            }
        }
        std::map<std::string, std::size_t, std::less<>> projection_entity_indices;
        for (std::size_t index{}; index < projection_entities.size(); ++index)
            projection_entity_indices.emplace(projection_entities[index].kind, index);
        std::vector<std::uint64_t> pending_projection_counts(projection_entities.size());
        const auto expected_reference = std::ranges::find(
            extraction_entities, "reference", &core::contracts::MigrationEntityProgress::kind);
        if (expected_reference == extraction_entities.end())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::event_corrupt, "The migration plan does not contain a reference count"));
        const auto expected_reference_count = expected_reference->total;
        // Two thousand rows halve the reference event count while keeping ample headroom under the 4 MiB part cap;
        // the exact payload size is still validated by analyzer_reference_set_part before each event is queued.
        constexpr std::size_t reference_part_row_limit{
            std::min(core::contracts::maximum_migration_reference_batch_rows,
                     core::events::maximum_analyzer_reference_set_part_rows)};
        const auto reference_part_count_u64 = expected_reference_count / reference_part_row_limit +
                                              (expected_reference_count % reference_part_row_limit == 0U ? 0U : 1U);
        if (reference_part_count_u64 > core::events::maximum_analyzer_reference_set_parts)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The imported reference set exceeds the normal bounded publication manifest"));
        const auto reference_part_count = static_cast<std::size_t>(reference_part_count_u64);
        const auto reference_scope = config_.primary_artifact.sha256.empty()
                                         ? config_.id.value() + ":" + config_.primary_artifact.id.value()
                                         : config_.primary_artifact.sha256;
        const std::string reference_producer{"project-migrator.ghidra-gzf.references"};
        const std::string reference_producer_version{"ghidra-gzf-reference-import.v1"};
        const auto reference_read_set = core::sha256_digest_hex(source_snapshot_id);
        const auto reference_set_id = core::events::analyzer_reference_set_publication_id(
            reference_scope, reference_producer, reference_producer_version, reference_read_set, correlation);
        std::vector<core::Reference> reference_part;
        reference_part.reserve(reference_part_row_limit);
        std::vector<std::string> reference_part_digests;
        reference_part_digests.reserve(reference_part_count);
        std::size_t next_reference_part_index{};
        std::uint64_t imported_reference_count{};
        std::vector<core::Instruction> instruction_scope;
        instruction_scope.reserve(listing::instruction_chunk_scope_size);
        std::optional<std::uint64_t> active_instruction_scope;
        std::optional<core::Address> previous_instruction_address;
        // Symbol-name normalization can add correction events for earlier globals. If that expansion alone crosses
        // the event-store frame limit, retry this ordered migration batch as bounded halves. The failed append is
        // rejected before durable history changes; any successful prefix remains private to this new migration and
        // is discarded by the migration rollback path if a later half fails.
        constexpr std::string_view transformed_event_count_limit_message{
            "An event append exceeds the supported per-frame event count"};
        const auto commit_migration_batch =
            [this, &span, transformed_event_count_limit_message, &transformed_event_batch_split_count,
             &transformed_event_batch_max_split_depth](
                auto&& self, std::span<const core::events::EventDraft> drafts,
                std::size_t split_depth) -> core::Result<void> {
            const auto appended = commit(drafts, std::nullopt);
            if (appended)
                return {};
            const auto& error = appended.error();
            if (drafts.size() <= 1U || error.code != core::DiagnosticCode::resource_unavailable ||
                error.message != transformed_event_count_limit_message)
                return std::unexpected(error);

            ++transformed_event_batch_split_count;
            transformed_event_batch_max_split_depth =
                std::max(transformed_event_batch_max_split_depth, split_depth + 1U);
            span.attribute("recode.migration.transformed_event_batch_split_count",
                           static_cast<std::int64_t>(transformed_event_batch_split_count));
            span.attribute("recode.migration.transformed_event_batch_max_split_depth",
                           static_cast<std::int64_t>(transformed_event_batch_max_split_depth));
            const auto middle = drafts.size() / 2U;
            if (const auto first = self(self, drafts.first(middle), split_depth + 1U); !first)
                return first;
            return self(self, drafts.subspan(middle), split_depth + 1U);
        };
        const auto flush_events = [&]() -> core::Result<void> {
            const bool has_pending_entity_counts = std::ranges::any_of(
                pending_projection_counts, [](std::uint64_t count) { return count != 0U; });
            if (event_batch.empty() && !has_pending_entity_counts)
                return {};
            if (!event_batch.empty()) {
                ++committed_event_batch_count;
                maximum_committed_event_batch_payload_bytes =
                    std::max(maximum_committed_event_batch_payload_bytes,
                             static_cast<std::uint64_t>(event_batch_payload_bytes));
                const auto appended = commit_migration_batch(commit_migration_batch, event_batch, 0U);
                if (!appended)
                    return std::unexpected(appended.error());
                event_batch.clear();
                event_batch_payload_bytes = 0U;
                queued_events_since_progress = 0U;
            }
            for (std::size_t index{}; index < pending_projection_counts.size(); ++index) {
                auto& entity = projection_entities[index];
                const auto remaining = entity.total > entity.completed ? entity.total - entity.completed : 0U;
                entity.completed += std::min(remaining, pending_projection_counts[index]);
                entity.complete = entity.completed >= entity.total;
                pending_projection_counts[index] = 0U;
            }
            if (report) {
                std::uint64_t completed_projection_work{};
                for (const auto& entity : projection_entities)
                    completed_projection_work = entity.completed >
                                                        std::numeric_limits<std::uint64_t>::max() - completed_projection_work
                                                    ? std::numeric_limits<std::uint64_t>::max()
                                                    : completed_projection_work + entity.completed;
                const auto extraction_completed = completed_extraction_work();
                const auto completed_work = extraction_completed >
                                                    std::numeric_limits<std::uint64_t>::max() - completed_projection_work
                                                ? std::numeric_limits<std::uint64_t>::max()
                                                : extraction_completed + completed_projection_work;
                report(core::contracts::MigrationProgressSnapshot{
                    .phase = "projection",
                    .message = "Writing canonical events and updating the SQLite projection",
                    .active_kind = {},
                    .completed_work = std::min(completed_work, total_work),
                    .total_work = total_work,
                    .entities = current_extraction_entities(),
                    .projection_entities = projection_entities});
            }
            return {};
        };
        const auto report_staged_projection_progress = [&](std::string_view active_kind) {
            if (!report)
                return;
            // Show visible per-family progress while the one atomic transaction is being prepared. Keep complete flags
            // tied to committed counts so the UI does not claim persistence before the event log and SQLite commit.
            auto staged_entities = projection_entities;
            std::uint64_t completed_projection_work{};
            for (std::size_t index{}; index < staged_entities.size(); ++index) {
                const auto remaining = staged_entities[index].total > staged_entities[index].completed
                                           ? staged_entities[index].total - staged_entities[index].completed
                                           : 0U;
                staged_entities[index].completed += std::min(remaining, pending_projection_counts[index]);
                completed_projection_work = staged_entities[index].completed >
                                                    std::numeric_limits<std::uint64_t>::max() - completed_projection_work
                                                ? std::numeric_limits<std::uint64_t>::max()
                                                : completed_projection_work + staged_entities[index].completed;
            }
            const auto extraction_completed = completed_extraction_work();
            const auto completed_work = extraction_completed >
                                                std::numeric_limits<std::uint64_t>::max() - completed_projection_work
                                            ? std::numeric_limits<std::uint64_t>::max()
                                            : extraction_completed + completed_projection_work;
            const auto message = active_kind.empty()
                                     ? std::string{"Preparing the bounded event batch for its atomic log and SQLite commit"}
                                     : "Preparing the " + std::string{active_kind} +
                                           " event batch for its atomic log and SQLite commit";
            report(core::contracts::MigrationProgressSnapshot{
                .phase = "projection",
                .message = message,
                .active_kind = std::string{active_kind},
                .completed_work = std::min(completed_work, total_work),
                .total_work = total_work,
                .entities = current_extraction_entities(),
                .projection_entities = staged_entities});
        };
        const auto queue_event = [&](core::events::EventDraft event, std::string_view entity_kind = {},
                                     std::uint64_t entity_count = 0U) -> core::Result<void> {
            if (!event_batch.empty() &&
                (event_batch.size() >= maximum_event_batch_count ||
                 event.payload.size() > maximum_event_batch_payload_bytes -
                                            std::min(event_batch_payload_bytes, maximum_event_batch_payload_bytes))) {
                if (const auto flushed = flush_events(); !flushed)
                    return flushed;
            }
            event_batch_payload_bytes += event.payload.size();
            event_batch.push_back(std::move(event));
            if (!entity_kind.empty())
                last_queued_entity_kind.assign(entity_kind);
            if (!entity_kind.empty() && entity_count > 0U) {
                const auto family = projection_entity_indices.find(entity_kind);
                if (family != projection_entity_indices.end()) {
                    auto& pending_count = pending_projection_counts[family->second];
                    pending_count = entity_count > std::numeric_limits<std::uint64_t>::max() - pending_count
                                        ? std::numeric_limits<std::uint64_t>::max()
                                        : pending_count + entity_count;
                }
            }
            if (++queued_events_since_progress >= 1024U) {
                report_staged_projection_progress(last_queued_entity_kind);
                queued_events_since_progress = 0U;
            }
            if (event_batch.size() >= maximum_event_batch_count ||
                event_batch_payload_bytes >= maximum_event_batch_payload_bytes)
                return flush_events();
            return {};
        };
        const auto flush_reference_part = [&]() -> core::Result<void> {
            if (reference_part.empty())
                return {};
            if (next_reference_part_index >= reference_part_count)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "The normalized GZF reference count exceeds its declared manifest total"));
            for (auto& reference : reference_part) {
                reference.provenance = core::events::analyzer_reference_provenance(
                    reference_scope, reference_producer);
            }
            const auto event = core::events::analyzer_reference_set_part(
                config_.id, reference_set_id, next_reference_part_index, reference_part_count,
                reference_scope, reference_producer, reference_producer_version, reference_read_set,
                reference_part, correlation);
            if (!event)
                return std::unexpected(event.error());
            reference_part_digests.push_back(core::sha256_digest_hex(event->payload));
            const auto part_size = static_cast<std::uint64_t>(reference_part.size());
            ++next_reference_part_index;
            if (const auto queued = queue_event(std::move(*event), "reference", part_size); !queued)
                return queued;
            reference_part.clear();
            return {};
        };
        const auto flush_instruction_scope = [&]() -> core::Result<void> {
            if (!active_instruction_scope || instruction_scope.empty())
                return {};
            const auto start = *active_instruction_scope;
            const auto end = start + listing::instruction_chunk_scope_size - 1U;
            const auto input_digest = core::sha256_digest_hex(source_snapshot_id);
            const auto decoder_fingerprint = core::sha256_digest_hex(format_id + ":listing-snapshot-v1");
            // Publish the normalized instruction stream through the same immutable scope format used by other
            // producers. Import ordering guarantees exactly one instruction row at each address.
            const auto module_id = config_.primary_artifact.id.value();
            listing::InstructionChunkHeader header{instruction_scope.front().key.address.space, module_id, start, end,
                                                    "sleigh", "primary-binary", input_digest, decoder_fingerprint};
            const auto publication = listing::publish_instruction_chunk(
                *object_store_, config_.id, header, instruction_scope,
                core::events::ListingChunkReplacementSemantics::replace_producer_scope, correlation);
            if (!publication)
                return std::unexpected(publication.error());
            // Keep the normal immutable object and publication event, but batch its durable event commit with nearby
            // migrated entities. One commit per chunk needlessly amplifies event-log flushes and SQLite transactions
            // for binaries containing millions of instructions; queue_event preserves event order and the existing
            // count/byte caps bound memory independently of the project size.
            if (const auto queued = queue_event(std::move(*publication), "instruction",
                                                static_cast<std::uint64_t>(instruction_scope.size())); !queued)
                return queued;
            instruction_scope.clear();
            active_instruction_scope.reset();
            return {};
        };
        const auto append_instruction = [&](core::Instruction instruction) -> core::Result<void> {
            if (previous_instruction_address && instruction.key.address <= *previous_instruction_address)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "Migrated instructions are not ordered by address for bounded chunk publication"));
            const auto scope_start = instruction.key.address.offset -
                                     instruction.key.address.offset % listing::instruction_chunk_scope_size;
            if (active_instruction_scope &&
                (*active_instruction_scope != scope_start ||
                 instruction_scope.front().key.address.space != instruction.key.address.space)) {
                if (const auto flushed = flush_instruction_scope(); !flushed)
                    return std::unexpected(flushed.error());
            }
            if (!active_instruction_scope)
                active_instruction_scope = scope_start;
            instruction_scope.push_back(std::move(instruction));
            previous_instruction_address = instruction_scope.back().key.address;
            ++instruction_count;
            if (instruction_scope.size() == listing::instruction_chunk_maximum_record_count)
                return flush_instruction_scope();
            return {};
        };

        telemetry::Span materialize_span{"project.migration.canonical_entities", telemetry::current_operation_id(),
                                         telemetry::SpanKind::internal, "project"};
        constexpr std::size_t normalization_batch_record_limit{8192U};
        constexpr std::size_t normalization_batch_accounted_bytes_limit{16U * 1024U * 1024U};
        constexpr std::size_t normalization_worker_limit{16U};
        const auto hardware_worker_count = static_cast<std::size_t>(std::thread::hardware_concurrency());
        const auto normalization_worker_count = std::min(
            normalization_worker_limit, std::max<std::size_t>(1U, hardware_worker_count));
        std::unique_ptr<project_session_detail::MigrationNormalizationPool> normalization_pool;
        if (normalization_worker_count > 1U)
            normalization_pool = std::make_unique<project_session_detail::MigrationNormalizationPool>(
                normalization_worker_count, config_.id.value(), config_.id, correlation);
        std::vector<core::contracts::MigrationEntity> entity_batch;
        entity_batch.reserve(normalization_batch_record_limit);
        std::vector<std::uint64_t> entity_batch_accounted_bytes;
        entity_batch_accounted_bytes.reserve(normalization_batch_record_limit);
        std::optional<core::contracts::MigrationEntity> pending_entity;
        std::map<std::string, std::uint64_t, std::less<>> observed_entity_counts;
        std::uint64_t entity_stream_wait_ms{};
        std::uint64_t normalization_wall_ms{};
        std::uint64_t normalization_worker_ms{};
        std::uint64_t ordered_materialization_ms{};
        std::uint64_t prepared_function_event_count{};
        std::uint64_t prepared_function_event_bytes{};
        std::uint64_t function_event_preparation_ms{};
        std::uint64_t normalized_record_count{};
        std::uint64_t normalized_entity_bytes{};
        std::uint64_t normalization_batch_count{};
        std::uint64_t normalization_maximum_batch_bytes{};
        std::uint64_t normalization_maximum_batch_records{};
        bool stream_complete{};
        while (true) {
            entity_batch.clear();
            entity_batch_accounted_bytes.clear();
            std::uint64_t batch_bytes{};
            std::uint64_t batch_records{};
            while (batch_records < normalization_batch_record_limit) {
                std::optional<core::contracts::MigrationEntity> next_entity;
                if (pending_entity) {
                    next_entity = std::move(pending_entity);
                    pending_entity.reset();
                } else if (!stream_complete) {
                    const auto read_started = std::chrono::steady_clock::now();
                    auto next = read_entity();
                    entity_stream_wait_ms += static_cast<std::uint64_t>(
                        std::chrono::duration_cast<std::chrono::milliseconds>(
                            std::chrono::steady_clock::now() - read_started)
                            .count());
                    if (!next) {
                        materialize_span.fail(next.error(), "read_entity_stream");
                        return std::unexpected(next.error());
                    }
                    if (!next->has_value()) {
                        stream_complete = true;
                        break;
                    }
                    next_entity = std::move(**next);
                } else {
                    break;
                }
                const auto entity_records = static_cast<std::uint64_t>(next_entity->record_count());
                const auto entity_bytes = static_cast<std::uint64_t>(next_entity->accounted_bytes());
                if (!entity_batch.empty() &&
                    (entity_records > normalization_batch_record_limit -
                                          std::min<std::uint64_t>(batch_records, normalization_batch_record_limit) ||
                     entity_bytes > normalization_batch_accounted_bytes_limit -
                                        std::min<std::uint64_t>(batch_bytes,
                                                                normalization_batch_accounted_bytes_limit))) {
                    pending_entity = std::move(next_entity);
                    break;
                }
                auto& observed_count = observed_entity_counts[next_entity->kind];
                observed_count = entity_records > std::numeric_limits<std::uint64_t>::max() - observed_count
                                     ? std::numeric_limits<std::uint64_t>::max()
                                     : observed_count + entity_records;
                batch_records = entity_records > std::numeric_limits<std::uint64_t>::max() - batch_records
                                    ? std::numeric_limits<std::uint64_t>::max()
                                    : batch_records + entity_records;
                batch_bytes = entity_bytes > std::numeric_limits<std::uint64_t>::max() - batch_bytes
                                  ? std::numeric_limits<std::uint64_t>::max()
                                  : batch_bytes + entity_bytes;
                entity_batch_accounted_bytes.push_back(entity_bytes);
                entity_batch.push_back(std::move(*next_entity));
                if (batch_bytes >= normalization_batch_accounted_bytes_limit)
                    break;
            }
            if (entity_batch.empty()) {
                if (stream_complete)
                    break;
                continue;
            }
            const auto entity_count = entity_batch.size();
            if (entity_count == 0U)
                break;
            ++normalization_batch_count;
            normalized_entity_bytes = batch_bytes > std::numeric_limits<std::uint64_t>::max() - normalized_entity_bytes
                                         ? std::numeric_limits<std::uint64_t>::max()
                                         : normalized_entity_bytes + batch_bytes;
            normalization_maximum_batch_bytes = std::max(normalization_maximum_batch_bytes, batch_bytes);
            normalization_maximum_batch_records = std::max(
                normalization_maximum_batch_records, batch_records);

            telemetry::Span batch_span{"project.migration.normalize_batch", telemetry::current_operation_id(),
                                        telemetry::SpanKind::internal, "project"};
            batch_span.attribute("recode.migration.batch.index", static_cast<std::int64_t>(normalization_batch_count));
            batch_span.attribute("recode.migration.batch.input_records", static_cast<std::int64_t>(entity_count));
            batch_span.attribute("recode.migration.batch.input_bytes", static_cast<std::int64_t>(batch_bytes));
            batch_span.attribute("recode.migration.normalization.worker_count",
                                 static_cast<std::int64_t>(normalization_worker_count));

            const auto normalization_started = std::chrono::steady_clock::now();
            auto normalized = [&]() -> core::Result<
                std::vector<std::shared_ptr<project_session_detail::MigrationNormalizationWorkerBatch>>> {
                if (normalization_pool)
                    return normalization_pool->normalize(entity_batch, entity_batch_accounted_bytes, entity_count, format_id,
                                                         normalization_batch_count,
                                                         telemetry::capture_context());
                auto batch = std::make_shared<project_session_detail::MigrationNormalizationWorkerBatch>();
                try {
                    batch->records.reserve(entity_count);
                    const auto started = std::chrono::steady_clock::now();
                    for (std::size_t index{}; index < entity_count; ++index) {
                        const auto& entity = entity_batch[index];
                        batch->input_bytes += entity_batch_accounted_bytes[index];
                        auto prepared = project_session_detail::prepare_migration_entity(entity, format_id, index);
                        if (prepared.error) {
                            batch->error = std::move(prepared.error);
                            batch->failure_stage = std::move(prepared.failure_stage);
                            break;
                        }
                        const auto event_started = std::chrono::steady_clock::now();
                        const auto function_event = project_session_detail::prepare_function_event(
                            prepared, config_.id, correlation);
                        batch->function_event_preparation_ms += static_cast<std::uint64_t>(
                            std::chrono::duration_cast<std::chrono::milliseconds>(
                                std::chrono::steady_clock::now() - event_started)
                                .count());
                        if (!function_event) {
                            batch->error = function_event.error();
                            batch->failure_stage = "encode_function_event";
                            break;
                        }
                        const auto bookmark_event = project_session_detail::prepare_bookmark_event(
                            prepared, config_.id, correlation);
                        if (!bookmark_event) {
                            batch->error = bookmark_event.error();
                            batch->failure_stage = "encode_bookmark_event";
                            break;
                        }
                        if (prepared.prepared_function_event) {
                            batch->function_event_bytes += static_cast<std::uint64_t>(
                                prepared.prepared_function_event->payload.size());
                            ++batch->function_event_count;
                        }
                        batch->records.push_back(std::move(prepared));
                    }
                    batch->worker_duration_ms = static_cast<std::uint64_t>(
                        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started)
                            .count());
                } catch (const std::exception& error) {
                    batch->error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "The migration importer could not prepare a bounded entity batch", error.what());
                    batch->failure_stage = "normalize_inline_exception";
                } catch (...) {
                    batch->error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "The migration importer failed to normalize a snapshot batch");
                    batch->failure_stage = "normalize_inline_exception";
                }
                return std::vector<std::shared_ptr<project_session_detail::MigrationNormalizationWorkerBatch>>{
                    std::move(batch)};
            }();
            const auto batch_normalization_wall_ms = static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - normalization_started)
                    .count());
            normalization_wall_ms = batch_normalization_wall_ms >
                                            std::numeric_limits<std::uint64_t>::max() - normalization_wall_ms
                                        ? std::numeric_limits<std::uint64_t>::max()
                                        : normalization_wall_ms + batch_normalization_wall_ms;
            if (!normalized) {
                batch_span.fail(normalized.error(), "normalize_worker_exception");
                materialize_span.fail(normalized.error(), "normalize_worker_exception");
                return std::unexpected(normalized.error());
            }
            auto normalized_batches = std::move(*normalized);
            std::uint64_t batch_worker_work_ms{};
            for (const auto& batch : normalized_batches) {
                batch_worker_work_ms = batch->worker_duration_ms >
                                               std::numeric_limits<std::uint64_t>::max() - batch_worker_work_ms
                                           ? std::numeric_limits<std::uint64_t>::max()
                                           : batch_worker_work_ms + batch->worker_duration_ms;
                if (batch->error) {
                    batch_span.fail(*batch->error, batch->failure_stage);
                    materialize_span.fail(*batch->error, batch->failure_stage);
                    return std::unexpected(*batch->error);
                }
                prepared_function_event_count = batch->function_event_count >
                        std::numeric_limits<std::uint64_t>::max() - prepared_function_event_count
                    ? std::numeric_limits<std::uint64_t>::max()
                    : prepared_function_event_count + batch->function_event_count;
                prepared_function_event_bytes = batch->function_event_bytes >
                        std::numeric_limits<std::uint64_t>::max() - prepared_function_event_bytes
                    ? std::numeric_limits<std::uint64_t>::max()
                    : prepared_function_event_bytes + batch->function_event_bytes;
                function_event_preparation_ms = batch->function_event_preparation_ms >
                        std::numeric_limits<std::uint64_t>::max() - function_event_preparation_ms
                    ? std::numeric_limits<std::uint64_t>::max()
                    : function_event_preparation_ms + batch->function_event_preparation_ms;
            }
            normalization_worker_ms = batch_worker_work_ms >
                                              std::numeric_limits<std::uint64_t>::max() - normalization_worker_ms
                                          ? std::numeric_limits<std::uint64_t>::max()
                                          : normalization_worker_ms + batch_worker_work_ms;
            batch_span.attribute("recode.migration.batch.worker_wall_ms",
                                 static_cast<std::int64_t>(batch_normalization_wall_ms));
            batch_span.attribute("recode.migration.batch.worker_work_ms",
                                 static_cast<std::int64_t>(batch_worker_work_ms));
            batch_span.result("normalized");

            const auto ordered_started = std::chrono::steady_clock::now();
            for (auto& normalized_batch : normalized_batches) {
                for (auto& entity : normalized_batch->records) {
                    core::Result<void> promoted;
                    bool string_materialized{};
                    if (entity.typed_reference_batch && entity.source_index >= entity_batch.size()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "A typed migration reference batch lost its source position");
                        materialize_span.fail(error, "materialize_reference_batch");
                        return std::unexpected(error);
                    }
                    const auto source_record_count = entity.typed_reference_batch || entity.typed_instruction_batch
                        ? static_cast<std::uint64_t>(entity_batch[entity.source_index].record_count())
                        : 1U;
                    if (entity.kind == "instruction") {
                        if (entity.typed_instruction_batch) {
                            auto& instructions = entity_batch[entity.source_index].instruction_batch;
                            for (auto& instruction : instructions) {
                                const auto appended = append_instruction(std::move(instruction));
                                if (!appended) {
                                    materialize_span.fail(appended.error(), "publish_instruction_chunk");
                                    return std::unexpected(appended.error());
                                }
                            }
                        } else {
                            auto instruction = std::move(std::get<core::Instruction>(entity.value));
                            const auto appended = append_instruction(std::move(instruction));
                            if (!appended) {
                                materialize_span.fail(appended.error(), "publish_instruction_chunk");
                                return std::unexpected(appended.error());
                            }
                        }
                    } else if (entity.kind == "memory_bytes") {
                        if (!entity.typed_memory_region || entity.source_index >= entity_batch.size() ||
                            !entity_batch[entity.source_index].memory_region) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "A normalized memory region lost its bounded source bytes");
                            materialize_span.fail(error, "publish_memory_region");
                            return std::unexpected(error);
                        }
                        auto imported = std::move(*entity_batch[entity.source_index].memory_region);
                        if (imported.bytes.size() != imported.region.range.end.offset -
                                                         imported.region.range.start.offset + 1U) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "A normalized memory region byte count disagrees with its address range");
                            materialize_span.fail(error, "validate_memory_region_bytes");
                            return std::unexpected(error);
                        }
                        const auto stored = object_store_->write_bytes("project-memory", 1U, imported.bytes);
                        if (!stored) {
                            materialize_span.fail(stored.error(), "store_memory_region_bytes");
                            return std::unexpected(stored.error());
                        }
                        imported.region.content_object_id = stored->reference.object_id.value();
                        imported.region.content_object_namespace = stored->reference.object_namespace;
                        imported.region.content_object_schema_version = stored->reference.schema_version;
                        imported.region.content_object_byte_length = stored->reference.byte_length;
                        promoted = queue_event(
                            core::events::memory_state_changed(config_.id, imported.region, correlation, "ghidra_gzf"),
                            entity.kind, 1U);
                    } else if (entity.kind == "function") {
                        if (!entity.prepared_function_event) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "A normalized function is missing its prepared migration event");
                            materialize_span.fail(error, "validate_prepared_function_event");
                            return std::unexpected(error);
                        }
                        promoted = queue_event(std::move(*entity.prepared_function_event), entity.kind, 1U);
                    } else if (entity.kind == "symbol") {
                        auto& symbol = std::get<core::Symbol>(entity.value);
                        promoted = queue_event(core::events::symbol_state_changed(config_.id, symbol, correlation),
                                               entity.kind, 1U);
                    } else if (entity.kind == "bookmark") {
                        if (!entity.prepared_bookmark_event) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "A normalized bookmark is missing its prepared migration event");
                            materialize_span.fail(error, "validate_prepared_bookmark_event");
                            return std::unexpected(error);
                        }
                        promoted = queue_event(std::move(*entity.prepared_bookmark_event), entity.kind, 1U);
                    } else if (entity.kind == "data_type") {
                        auto& type = std::get<core::DataTypeDescriptor>(entity.value);
                        promoted = queue_event(core::events::type_state_changed(config_.id, type, correlation),
                                               entity.kind, 1U);
                    } else if (entity.kind == "generated_source_file") {
                        auto& file = std::get<core::GeneratedSourceFile>(entity.value);
                        promoted = queue_event(core::events::generated_source_file_state_changed(
                                                   config_.id, file, correlation, true),
                                               entity.kind, 1U);
                    } else if (entity.kind == "string") {
                        auto& string = std::get<std::optional<core::DataObject>>(entity.value);
                        if (string.has_value()) {
                            promoted = queue_event(core::events::data_object_state_changed(
                                config_.id, *string, correlation, "project-migrator.ghidra-gzf"), entity.kind, 1U);
                            string_materialized = true;
                        } else {
                            ++unsupported_entity_count;
                        }
                    } else if (entity.kind == "defined_data") {
                        auto& data = std::get<std::optional<core::DataObject>>(entity.value);
                        if (data.has_value()) {
                            promoted = queue_event(core::events::data_object_state_changed(
                                config_.id, *data, correlation, "project-migrator.ghidra-gzf"), entity.kind, 1U);
                            string_materialized = true;
                        } else {
                            ++unsupported_entity_count;
                        }
                    } else if (entity.kind == "reference") {
                        if (entity.typed_reference_batch) {
                            auto& references = entity_batch[entity.source_index].reference_batch;
                            for (auto& reference : references) {
                                reference_part.push_back(std::move(reference));
                                ++imported_reference_count;
                                if (reference_part.size() == reference_part_row_limit) {
                                    promoted = flush_reference_part();
                                    if (!promoted)
                                        break;
                                }
                            }
                        } else {
                            reference_part.push_back(std::move(std::get<core::Reference>(entity.value)));
                            ++imported_reference_count;
                            if (reference_part.size() == reference_part_row_limit)
                                promoted = flush_reference_part();
                        }
                    } else {
                        // Families without a canonical ReCode event are not copied into a parallel migration-only table.
                        ++unsupported_entity_count;
                    }
                    if (!promoted) {
                        materialize_span.fail(promoted.error(), "commit_entity_batch");
                        return std::unexpected(promoted.error());
                    }
                    if (entity.kind == "instruction" || entity.kind == "function" || entity.kind == "symbol" ||
                        entity.kind == "data_type" || entity.kind == "generated_source_file" || string_materialized ||
                        entity.kind == "reference" || entity.kind == "bookmark" || entity.kind == "memory_bytes")
                        materialized_entity_count = source_record_count >
                                                           std::numeric_limits<std::uint64_t>::max() -
                                                               materialized_entity_count
                                                       ? std::numeric_limits<std::uint64_t>::max()
                                                       : materialized_entity_count + source_record_count;
                    if (entity.kind != "instruction" && entity.kind != "reference" &&
                        entity.kind != "function" && entity.kind != "symbol" && entity.kind != "data_type" &&
                        entity.kind != "generated_source_file" && entity.kind != "bookmark" &&
                        entity.kind != "memory_bytes" && !string_materialized) {
                        const auto family = projection_entity_indices.find(entity.kind);
                        if (family != projection_entity_indices.end())
                            ++pending_projection_counts[family->second];
                    }
                }
            }
            ordered_materialization_ms += static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now() - ordered_started)
                    .count());
            normalized_record_count = batch_records > std::numeric_limits<std::uint64_t>::max() - normalized_record_count
                                          ? std::numeric_limits<std::uint64_t>::max()
                                          : normalized_record_count + batch_records;
        }
        // Extraction providers may add derived rows after the initial source-table plan. Their progress reader is the
        // authoritative final denominator for exact stream accounting, just as it is for live progress reporting.
        const auto final_extraction_entities = current_extraction_entities();
        for (const auto& entity : final_extraction_entities) {
            const auto found = observed_entity_counts.find(entity.kind);
            const auto observed = found == observed_entity_counts.end() ? 0U : found->second;
            if (observed != entity.total) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "The streamed migration entity count disagrees with the extraction plan",
                    "Retry the import with a compatible source archive.");
                materialize_span.fail(error, "validate_streamed_entity_count");
                return std::unexpected(error);
            }
        }
        for (const auto& [kind, observed] : observed_entity_counts) {
            if (observed == 0U)
                continue;
            const auto planned = std::ranges::find(
                final_extraction_entities, kind, &core::contracts::MigrationEntityProgress::kind);
            if (planned == final_extraction_entities.end()) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "The entity stream contains a family that is missing from the extraction plan");
                materialize_span.fail(error, "validate_unplanned_entity_family");
                return std::unexpected(error);
            }
        }
        materialize_span.attribute("recode.migration.normalization.worker_count",
                                   static_cast<std::int64_t>(normalization_worker_count));
        materialize_span.attribute("recode.migration.normalization.batch_count",
                                   static_cast<std::int64_t>(normalization_batch_count));
        materialize_span.attribute("recode.migration.normalization.record_count",
                                   static_cast<std::int64_t>(normalized_record_count));
        materialize_span.attribute("recode.migration.normalization.input_bytes",
                                   static_cast<std::int64_t>(normalized_entity_bytes));
        materialize_span.attribute("recode.migration.normalization.batch_max_records",
                                   static_cast<std::int64_t>(normalization_maximum_batch_records));
        materialize_span.attribute("recode.migration.normalization.batch_max_bytes",
                                   static_cast<std::int64_t>(normalization_maximum_batch_bytes));
        materialize_span.attribute("recode.migration.normalization.stream_wait_ms",
                                   static_cast<std::int64_t>(entity_stream_wait_ms));
        materialize_span.attribute("recode.migration.normalization.parallel_wall_ms",
                                   static_cast<std::int64_t>(normalization_wall_ms));
        materialize_span.attribute("recode.migration.normalization.worker_work_ms",
                                   static_cast<std::int64_t>(normalization_worker_ms));
        materialize_span.attribute("recode.migration.normalization.ordered_materialization_ms",
                                   static_cast<std::int64_t>(ordered_materialization_ms));
        materialize_span.attribute("recode.migration.function_event.prepared_count",
                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                       prepared_function_event_count,
                                       static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        materialize_span.attribute("recode.migration.function_event.prepared_payload_bytes",
                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                       prepared_function_event_bytes,
                                       static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        materialize_span.attribute("recode.migration.function_event.preparation_worker_ms",
                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                       function_event_preparation_ms,
                                       static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        if (const auto flushed = flush_instruction_scope(); !flushed) {
            materialize_span.fail(flushed.error(), "publish_final_instruction_chunk");
            return std::unexpected(flushed.error());
        }
        if (const auto flushed = flush_reference_part(); !flushed) {
            materialize_span.fail(flushed.error(), "publish_final_reference_part");
            return std::unexpected(flushed.error());
        }
        if (imported_reference_count != expected_reference_count ||
            next_reference_part_index != reference_part_count) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "The imported reference rows disagree with the migration manifest count");
            materialize_span.fail(error, "validate_reference_count");
            return std::unexpected(error);
        }
        const auto reference_manifest = core::events::analyzer_reference_set_manifest(
            config_.id, reference_set_id, reference_scope, reference_producer, reference_producer_version,
            reference_read_set, imported_reference_count, reference_part_digests, correlation);
        if (!reference_manifest) {
            materialize_span.fail(reference_manifest.error(), "build_reference_manifest");
            return std::unexpected(reference_manifest.error());
        }
        if (const auto queued = queue_event(std::move(*reference_manifest)); !queued) {
            materialize_span.fail(queued.error(), "queue_reference_manifest");
            return std::unexpected(queued.error());
        }
        if (const auto flushed = flush_events(); !flushed) {
            materialize_span.fail(flushed.error(), "commit_final_entity_batch");
            return std::unexpected(flushed.error());
        }
        if (search_index_progress_index && report) {
            std::uint64_t completed_projection_work{};
            for (const auto& entity : projection_entities)
                completed_projection_work = entity.completed >
                                                    std::numeric_limits<std::uint64_t>::max() - completed_projection_work
                                                ? std::numeric_limits<std::uint64_t>::max()
                                                : completed_projection_work + entity.completed;
            const auto extraction_completed = completed_extraction_work();
            const auto completed_work = extraction_completed >
                                                std::numeric_limits<std::uint64_t>::max() - completed_projection_work
                                            ? std::numeric_limits<std::uint64_t>::max()
                                            : extraction_completed + completed_projection_work;
            report(core::contracts::MigrationProgressSnapshot{
                .phase = "projection",
                .message = "Building the global search index",
                .active_kind = "symbol_search_index",
                .completed_work = std::min(completed_work, total_work),
                .total_work = total_work,
                .entities = current_extraction_entities(),
                .projection_entities = projection_entities});
        }
        const auto restored = projection_cache_scope.finish();
        if (!restored) {
            materialize_span.fail(restored.error(), "finalize_sqlite_projection");
            return std::unexpected(restored.error());
        }
        if (search_index_progress_index) {
            auto& search_index = projection_entities[*search_index_progress_index];
            search_index.completed = search_index.total;
            search_index.complete = true;
            if (report)
                report(core::contracts::MigrationProgressSnapshot{
                    .phase = "projection",
                    .message = "Global search index is ready",
                    .active_kind = {},
                    .completed_work = total_work,
                    .total_work = total_work,
                    .entities = extraction_entities,
                    .projection_entities = projection_entities});
        }
        materialize_span.attribute("recode.migration.canonical_entity_count",
                                   static_cast<std::int64_t>(materialized_entity_count));
        materialize_span.attribute("recode.migration.unsupported_entity_count",
                                   static_cast<std::int64_t>(unsupported_entity_count));
        materialize_span.attribute("recode.migration.instruction_count",
                                   static_cast<std::int64_t>(instruction_count));
        materialize_span.attribute("recode.migration.reference_count",
                                   static_cast<std::int64_t>(imported_reference_count));
        materialize_span.attribute("recode.migration.event_batch_count",
                                   static_cast<std::int64_t>(committed_event_batch_count));
        materialize_span.attribute("recode.migration.maximum_event_batch_payload_bytes",
                                   static_cast<std::int64_t>(maximum_committed_event_batch_payload_bytes));
        materialize_span.result("canonical_event_import_completed");
        std::error_code error;
        span.attribute("recode.migration.snapshot_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(
                           normalized_entity_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        span.attribute("recode.migration.stream_payload_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(
                           normalized_entity_bytes, static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
        span.attribute("recode.migration.intermediate_snapshot_file_bytes", std::int64_t{0});
        span.attribute("recode.migration.unsupported_entity_count",
                       static_cast<std::int64_t>(unsupported_entity_count));

        const auto file_size = [&error](const std::filesystem::path& path) -> core::Result<std::uint64_t> {
            if (!std::filesystem::exists(path, error)) {
                if (error)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::io_failure, "Unable to inspect a project migration output file"));
                return 0U;
            }
            const auto size = std::filesystem::file_size(path, error);
            if (error)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::io_failure, "Unable to measure a project migration output file"));
            return size;
        };
        std::uint64_t projection_bytes{};
        for (const auto suffix : {"projection.sqlite", "projection.sqlite-wal", "projection.sqlite-shm"}) {
            const auto size = file_size(config_.directory / suffix);
            if (!size)
                return std::unexpected(size.error());
            projection_bytes += *size;
        }
        std::uint64_t object_store_bytes{};
        for (std::filesystem::recursive_directory_iterator iterator{config_.directory / "objects", error}, end;
             iterator != end && !error; iterator.increment(error)) {
            if (iterator->is_regular_file(error) && !error) {
                const auto size = iterator->file_size(error);
                if (!error)
                    object_store_bytes += size;
            }
        }
        if (error) {
            const auto failure = core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to measure the immutable migration object store");
            span.fail(failure, "measure_object_store");
            return std::unexpected(failure);
        }
        const auto log_bytes = file_size(config_.directory / "events.log");
        if (!log_bytes)
            return std::unexpected(log_bytes.error());
        std::uint64_t project_bytes{};
        const auto metadata_root = config_.directory.parent_path();
        for (std::filesystem::recursive_directory_iterator iterator{metadata_root, error}, end;
             iterator != end && !error; iterator.increment(error)) {
            if (iterator->is_regular_file(error) && !error) {
                const auto size = iterator->file_size(error);
                if (!error)
                    project_bytes += size;
            }
        }
        if (error) {
            const auto failure = core::Error::make(
                core::DiagnosticCode::io_failure, "Unable to measure completed project migration storage");
            span.fail(failure, "measure_project_size");
            return std::unexpected(failure);
        }
        span.attribute("recode.project.migration.revision", static_cast<std::int64_t>(state_.revision.value));
        span.attribute("recode.project.migration.events_log_bytes", static_cast<std::int64_t>(*log_bytes));
        span.attribute("recode.project.migration.projection_bytes", static_cast<std::int64_t>(projection_bytes));
        span.attribute("recode.project.migration.object_store_bytes", static_cast<std::int64_t>(object_store_bytes));
        span.attribute("recode.project.migration.project_bytes", static_cast<std::int64_t>(project_bytes));
        span.result("canonical_entities_committed");
        return ProjectMigrationCommitSummary{state_.revision, normalized_entity_bytes, 0U, *log_bytes, projection_bytes,
                                             object_store_bytes, project_bytes};
    }

private:
    /// Starts the resumable exact-rank worker only when the active SQLite projection needs compatibility repair.
    [[nodiscard]] core::Result<void> start_listing_rank_backfill_worker() {
        if (listing_rank_backfill_thread_.joinable())
            return {};
        if (!projection_store_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Listing rank backfill has no SQLite projection store"));
        const auto ready = projection_store_->listing_rank_index_ready();
        if (!ready)
            return std::unexpected(ready.error());
        if (*ready)
            return {};
        const auto parent_context = telemetry::capture_context();
        try {
            listing_rank_backfill_thread_ = std::jthread([this, parent_context](std::stop_token stop) {
                telemetry::ContextScope context_scope{parent_context};
                run_listing_rank_backfill(stop);
            });
        } catch (const std::system_error& error) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Unable to start Listing rank backfill worker",
                error.what()));
        }
        telemetry::log(telemetry::Severity::info, "listing", "Started bounded Listing rank compatibility backfill",
                       std::array{telemetry::Field{"recode.project.id", config_.id.value()}});
        return {};
    }

    /// Stops and joins the rank builder before the SQLite writer connection is closed.
    void stop_listing_rank_backfill_worker() noexcept {
        if (!listing_rank_backfill_thread_.joinable())
            return;
        listing_rank_backfill_thread_.request_stop();
        if (listing_rank_backfill_thread_.get_id() == std::this_thread::get_id())
            return;
        try {
            listing_rank_backfill_thread_.join();
        } catch (...) {
            telemetry::log(telemetry::Severity::error, "listing",
                           "Listing rank backfill worker could not be joined cleanly",
                           std::array{telemetry::Field{"recode.project.id", config_.id.value()}});
        }
    }

    /// Builds at most one bounded scope batch per SQLite transaction and persists resumable progress between batches.
    void run_listing_rank_backfill(std::stop_token stop) noexcept {
        std::uint64_t last_reported_completed{};
        bool error_reported{};
        while (!stop.stop_requested()) {
            const auto progress = projection_store_->backfill_listing_rank_batch(16U, stop);
            if (!progress) {
                if (progress.error().code == core::DiagnosticCode::cancelled || stop.stop_requested())
                    return;
                if (!error_reported) {
                    telemetry::log_diagnostic(telemetry::Severity::warning, "listing",
                                              "Listing rank compatibility backfill failed; it will retry", progress.error());
                    error_reported = true;
                }
                for (unsigned attempt = 0U; attempt < 20U && !stop.stop_requested(); ++attempt)
                    std::this_thread::sleep_for(std::chrono::milliseconds{50});
                continue;
            }
            error_reported = false;
            if (progress->ready) {
                telemetry::log(telemetry::Severity::info, "listing", "Listing rank compatibility backfill completed",
                               std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                          telemetry::Field{"recode.listing.rank_backfill.completed_scopes",
                                                           static_cast<std::int64_t>(progress->completed_scopes)},
                                          telemetry::Field{"recode.listing.rank_backfill.total_scopes",
                                                           static_cast<std::int64_t>(progress->total_scopes)}});
                return;
            }
            if (progress->completed_scopes >= last_reported_completed + 1024U) {
                last_reported_completed = progress->completed_scopes;
                telemetry::log(telemetry::Severity::info, "listing", "Listing rank compatibility backfill progress",
                               std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                          telemetry::Field{"recode.listing.rank_backfill.completed_scopes",
                                                           static_cast<std::int64_t>(progress->completed_scopes)},
                                          telemetry::Field{"recode.listing.rank_backfill.total_scopes",
                                                           static_cast<std::int64_t>(progress->total_scopes)}});
            }
            std::this_thread::sleep_for(std::chrono::milliseconds{2});
        }
    }

    /// Starts the resumable scanner after recovery; deferred compositions gate admission at the initialization barrier.
    /// @return Success when the worker thread is created, or a resource diagnostic when the runtime cannot start it.
    [[nodiscard]] core::Result<void> start_dependency_backfill_worker() {
        if (dependency_backfill_thread_.joinable())
            return {};
        // The scanner outlives project-open and must retain its trace and bounded test-capture state for page-level
        // diagnostics; without this snapshot its asynchronous spans are detached from the migration operation.
        const auto parent_context = telemetry::capture_context();
        try {
            dependency_backfill_thread_ = std::jthread([this, parent_context](std::stop_token stop) {
                telemetry::ContextScope context_scope{parent_context};
                run_dependency_backfill(stop);
            });
        } catch (const std::system_error& error) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Unable to start dependency backfill worker",
                error.what()));
        }
        return {};
    }

    /// Publishes shared headers and opens dependency enumeration after startup analysis has drained.
    /// @return Whether the resumable backfill may proceed; deferred function workers remain gated until its stable end.
    [[nodiscard]] bool activate_decompilation_runtime_if_ready() {
        // Worker threads can reach the startup gate concurrently. Serialize the shared-header prerequisite so only
        // one publisher scans and writes the project headers; waiters recheck the completed state afterward.
        std::scoped_lock activation_lock{decompilation_activation_mutex_};
        if (decompilation_dispatch_enabled_.load(std::memory_order_acquire))
            return true;
        if (!decompilation_activation_requested_.load(std::memory_order_acquire)) {
            report_decompilation_gate_wait("activation_not_requested");
            return false;
        }

        {
            // Analysis owns this mutex while publishing canonical changes, so a ready check cannot race a commit wave.
            std::scoped_lock session_lock{mutex_};
            if (analysis_running_ || state_.status == ProjectStatus::analyzing ||
                state_.status == ProjectStatus::closing || state_.status == ProjectStatus::closed)
                { report_decompilation_gate_wait("analysis_or_project_lifecycle_active"); return false; }
            // Preserve the same session-then-mailbox lock order used by analysis completion and event callbacks.
            std::scoped_lock trigger_lock{automatic_analysis_mutex_};
            if (automatic_analysis_worker_scheduled_ || !automatic_analysis_pending_events_.empty() ||
                automatic_analysis_full_refresh_required_)
                { report_decompilation_gate_wait("automatic_analysis_pending"); return false; }
        }
        if (source_regeneration_enabled()) {
            std::scoped_lock publisher_lock{generated_source_task_publisher_mutex_};
            if (!generated_project_headers_publisher_) {
                report_decompilation_gate_wait("generated_header_publisher_missing");
                return false;
            }
        }

        if (source_regeneration_enabled() &&
            !generated_project_headers_published_.load(std::memory_order_acquire)) {
            const auto queued_headers = runtime_project_headers_task();
            if (!queued_headers) {
                report_decompilation_gate_wait("project_headers_task_lookup_failed");
                return false;
            }
            if (queued_headers->has_value()) {
                const auto& task = queued_headers->value();
                if (task.status == "pending" || task.status == "running" || task.status == "retry_wait") {
                    report_decompilation_gate_wait("project_headers_task_" + task.status);
                    return false;
                }
                if (task.status == "failed" || task.status == "cancelled" || task.status == "superseded") {
                    report_decompilation_gate_wait("project_headers_task_" + task.status);
                    return false;
                }
                const auto state = project_session_detail::parse_project_headers_task(task.payload_json);
                const auto query = projection_->pinned_snapshot();
                if (task.status == "completed" && task.result_key == "project_headers_complete" && state && query &&
                    state->completed_project_revision == query->current_revision().value) {
                    // The queued run already wrote every file and its manifests. The regular publisher's indexed
                    // currentness path restores its process-local fingerprint without rendering the full type set.
                }
                // A completed old header task is a valid migration-time generation only at the revision it stored.
                // Later project edits resume the ordinary startup publisher for the new revision.
            }
            GeneratedProjectHeadersPublisher publisher;
            {
                std::scoped_lock publisher_lock{generated_source_task_publisher_mutex_};
                publisher = generated_project_headers_publisher_;
            }
            if (!publisher) {
                report_decompilation_gate_wait("generated_header_publisher_missing");
                return false;
            }
            try {
                const auto published = publisher();
                if (!published) {
                    if (!generated_project_headers_failure_reported_.exchange(true, std::memory_order_acq_rel))
                        telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                                  "Initial generated project headers could not be published",
                                                  published.error());
                    { report_decompilation_gate_wait("generated_header_publication_failed"); return false; }
                }
                generated_project_headers_failure_reported_.store(false, std::memory_order_release);
                generated_project_headers_published_.store(true, std::memory_order_release);
            } catch (const std::exception& error) {
                if (!generated_project_headers_failure_reported_.exchange(true, std::memory_order_acq_rel)) {
                    const auto diagnostic = core::Error::make(
                        core::DiagnosticCode::io_failure, "Initial generated project headers could not be published",
                        error.what());
                    telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                              "Initial generated project headers could not be published", diagnostic);
                }
                { report_decompilation_gate_wait("generated_header_publication_failed"); return false; }
            } catch (...) {
                if (!generated_project_headers_failure_reported_.exchange(true, std::memory_order_acq_rel)) {
                    const auto diagnostic = core::Error::make(
                        core::DiagnosticCode::io_failure, "Initial generated project headers could not be published",
                        "The source publisher raised an unknown exception.");
                    telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                              "Initial generated project headers could not be published", diagnostic);
                }
                { report_decompilation_gate_wait("generated_header_publication_failed"); return false; }
            }
        }
        // Mutation hooks can now enqueue current work, but the durable lane stays paused until the scanner has
        // admitted every function from this stable project revision. This avoids running stale startup generations.
        initial_decompilation_backfill_ready_.store(true, std::memory_order_release);
        return true;
    }

    /// Opens deferred workers only after every function in the current stable revision has been admitted.
    /// @return Whether the backfill cursor is complete at the same revision that is still visible under the session
    /// lock.
    [[nodiscard]] bool enable_decompilation_dispatch_after_backfill_if_ready() {
        if (decompilation_dispatch_enabled_.load(std::memory_order_acquire))
            return true;
        if (!initial_decompilation_backfill_ready_.load(std::memory_order_acquire) || !dependency_index_ ||
            !projection_ || !task_dispatcher_) {
            report_decompilation_gate_wait("backfill_prerequisite_unavailable");
            return false;
        }
        if (source_regeneration_enabled() &&
            !generated_project_headers_published_.load(std::memory_order_acquire)) {
            report_decompilation_gate_wait("generated_headers_not_published");
            return false;
        }

        const auto progress = dependency_index_->backfill_progress();
        if (!progress || !progress->has_value()) {
            report_decompilation_gate_wait("backfill_progress_unavailable");
            return false;
        }
        if (!progress->value().registry_initialized) {
            report_decompilation_gate_wait("backfill_registry_not_initialized");
            return false;
        }
        if (progress->value().extractor_version != project_session_detail::dependency_extractor_version) {
            report_decompilation_gate_wait("backfill_extractor_version_mismatch");
            return false;
        }
        if (!progress->value().enumeration_complete) {
            report_decompilation_gate_wait("backfill_enumeration_incomplete");
            return false;
        }
        const auto completed_revision = progress->value().project_revision;

        bool enabled{};
        {
            // Serialize the stable-revision check with commits so a mutation cannot slip between validation and open.
            std::scoped_lock session_lock{mutex_};
            if (analysis_running_ || state_.status == ProjectStatus::analyzing ||
                state_.status == ProjectStatus::closing || state_.status == ProjectStatus::closed)
                { report_decompilation_gate_wait("analysis_or_project_lifecycle_active"); return false; }
            std::scoped_lock trigger_lock{automatic_analysis_mutex_};
            if (automatic_analysis_worker_scheduled_ || !automatic_analysis_pending_events_.empty() ||
                automatic_analysis_full_refresh_required_)
                { report_decompilation_gate_wait("automatic_analysis_pending"); return false; }
            const auto snapshot = projection_->pinned_snapshot();
            if (!snapshot || snapshot->current_revision().value != completed_revision) {
                report_decompilation_gate_wait("project_revision_not_stable", completed_revision,
                                               snapshot ? snapshot->current_revision().value : 0U);
                return false;
            }
            enabled = !decompilation_dispatch_enabled_.exchange(true, std::memory_order_acq_rel);
        }
        if (!enabled)
            return true;

        task_dispatcher_->enable_dispatch();
        telemetry::log(telemetry::Severity::info, "task_queue",
                       "Initial decompilation workers activated after stable dependency backfill",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.project.revision",
                                                   static_cast<std::int64_t>(completed_revision)}});
        telemetry::Span span{"project.decompilation.dispatch_enabled", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.project.revision", static_cast<std::int64_t>(completed_revision));
        span.result("enabled");
        return true;
    }

    /// Emits a rate-limited diagnostic describing why the startup dispatch gate cannot open.
    void report_decompilation_gate_wait(std::string_view reason, std::uint64_t indexed_revision = 0U,
                                        std::uint64_t current_revision = 0U) const {
        const auto now = std::chrono::steady_clock::now();
        {
            std::scoped_lock lock{decompilation_gate_telemetry_mutex_};
            if (reason == last_decompilation_gate_reason_ &&
                now - last_decompilation_gate_report_ < std::chrono::seconds{15})
                return;
            last_decompilation_gate_reason_ = reason;
            last_decompilation_gate_report_ = now;
        }
        telemetry::Span span{"project.decompilation.dispatch_gate_wait", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task_queue.dispatch_gate.reason", reason);
        span.attribute("recode.task_queue.activation_requested",
                       decompilation_activation_requested_.load(std::memory_order_acquire));
        span.attribute("recode.task_queue.initial_backfill_ready",
                       initial_decompilation_backfill_ready_.load(std::memory_order_acquire));
        span.attribute("recode.source.generated_project_headers_published",
                       generated_project_headers_published_.load(std::memory_order_acquire));
        span.attribute("recode.dependency.backfill.indexed_revision", static_cast<std::int64_t>(indexed_revision));
        span.attribute("recode.project.revision", static_cast<std::int64_t>(current_revision));
        span.result("waiting");
        telemetry::log(telemetry::Severity::info, "task_queue",
                       "Decompilation dispatcher is waiting for its startup gate",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.task_queue.dispatch_gate.reason", std::string{reason}},
                                  telemetry::Field{"recode.task_queue.activation_requested",
                                                   decompilation_activation_requested_.load()},
                                  telemetry::Field{"recode.task_queue.initial_backfill_ready",
                                                   initial_decompilation_backfill_ready_.load()},
                                  telemetry::Field{"recode.source.generated_project_headers_published",
                                                   generated_project_headers_published_.load()},
                                  telemetry::Field{"recode.dependency.backfill.indexed_revision",
                                                   static_cast<std::int64_t>(indexed_revision)},
                                  telemetry::Field{"recode.project.revision",
                                                   static_cast<std::int64_t>(current_revision)}});
    }

    /// Stops and joins the project-owned scanner before closing its SQLite and projection resources.
    void stop_dependency_backfill_worker() noexcept {
        if (!dependency_backfill_thread_.joinable())
            return;
        dependency_backfill_thread_.request_stop();
        if (dependency_backfill_thread_.get_id() == std::this_thread::get_id())
            return;
        try {
            dependency_backfill_thread_.join();
        } catch (...) {
            telemetry::log(telemetry::Severity::error, "task_queue",
                           "Dependency backfill worker could not be joined cleanly",
                           std::array{telemetry::Field{"recode.project.id", config_.id.value()}});
        }
    }

    /// Keeps backfill and coverage watermarks current across safe non-function event batches.
    /// @param previous_revision Indexed revision before the safe non-function event batch.
    /// @param current_revision Project revision committed by the safe non-function event batch.
    void advance_dependency_index_across_non_function_revision(std::uint64_t previous_revision,
                                                               std::uint64_t current_revision) {
        if (!dependency_index_)
            return;
        const auto advanced = dependency_index_->advance_non_function_revision(previous_revision, current_revision);
        if (!advanced)
            telemetry::log(telemetry::Severity::warning, "decompilation_index",
                           "Unable to advance dependency coverage across safe non-function project metadata",
                           std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                      telemetry::Field{"recode.project.previous_revision",
                                                       static_cast<std::int64_t>(previous_revision)},
                                      telemetry::Field{"recode.project.current_revision",
                                                       static_cast<std::int64_t>(current_revision)}});
    }

    /// Reconciles coverage once the current revision's full function registry has been enumerated.
    /// The O(function-count) aggregate runs on this background worker once per registry generation, not on RPCs.
    /// @return Success when coverage is current or still waiting for a complete current-revision registry.
    [[nodiscard]] core::Result<void> reconcile_dependency_coverage_if_indexed() {
        if (!dependency_index_ || !projection_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Dependency coverage providers are unavailable"));
        const auto progress = dependency_index_->backfill_progress();
        if (!progress)
            return std::unexpected(progress.error());
        const auto snapshot = projection_->pinned_snapshot();
        if (!snapshot)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Cannot reconcile dependency coverage without a pinned project query"));
        const auto revision = snapshot->current_revision().value;
        if (!progress->has_value() || !progress->value().enumeration_complete ||
            progress->value().project_revision != revision)
            return {};
        const auto current = dependency_index_->coverage();
        if (current && current->indexed_revision == revision &&
            current->total_functions == progress->value().total_functions)
            return {};
        telemetry::Span span{"runtime.dependency_backfill.coverage_reconcile", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "dependency_backfill"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.project.revision", static_cast<std::int64_t>(revision));
        span.attribute("recode.backfill.total_functions",
                       static_cast<std::int64_t>(progress->value().total_functions));
        const auto reconciled = dependency_index_->reconcile_coverage(revision);
        if (!reconciled) {
            span.fail(reconciled.error(), "coverage_reconcile");
            return std::unexpected(reconciled.error());
        }
        span.result("reconciled");
        return {};
    }

    /// Reconciles coverage after claimable child work is terminal, even when a yielded source-refresh coordinator is
    /// waiting for this index update before it can discover its next bounded function page.
    /// @return Success when coverage is current or the queue still owns work.
    [[nodiscard]] core::Result<void> reconcile_dependency_coverage_if_idle() {
        if (!task_queue_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Dependency task queue is unavailable"));
        const auto counts = task_queue_->counts("decompilation");
        if (!counts)
            return std::unexpected(counts.error());
        if (counts->active_excluding_source_refresh_retries() != 0U)
            return {};
        return reconcile_dependency_coverage_if_indexed();
    }

    /// Runs a restart-safe, keyset-paged dependency scan and schedules every page before persisting its cursor.
    /// @param stop Cooperative project-close signal observed between bounded page operations.
    void run_dependency_backfill(std::stop_token stop) noexcept {
        constexpr auto extractor_version = project_session_detail::dependency_extractor_version;
        constexpr std::size_t page_size{64U};
        const auto lease_owner = runtime_session_id_ + ":dependency-backfill";
        const auto wait_briefly = [&] {
            for (unsigned attempt = 0; attempt < 10U && !stop.stop_requested(); ++attempt)
                std::this_thread::sleep_for(std::chrono::milliseconds{50});
        };
        const auto report_error = [&](std::string_view operation, const core::Error& error) {
            telemetry::log_diagnostic(telemetry::Severity::warning, "dependency_backfill", operation, error);
        };

        while (!stop.stop_requested()) {
            if (!activate_decompilation_runtime_if_ready()) {
                wait_briefly();
                continue;
            }
            bool owns_lease{};
            try {
                const auto initial_snapshot = projection_->pinned_snapshot();
                if (!initial_snapshot) {
                    wait_briefly();
                    continue;
                }
                const auto prior_progress = dependency_index_->backfill_progress();
                if (!prior_progress)
                    throw std::runtime_error(prior_progress.error().message);
                if (prior_progress->has_value() &&
                    prior_progress->value().extractor_version < extractor_version) {
                    if (prior_progress->value().extractor_version != 1U || extractor_version != 2U)
                        throw std::runtime_error("No cached dependency migration is available for this extractor version");
                    std::uint64_t migrated_artifacts{};
                    std::uint64_t inserted_dependencies{};
                    while (!stop.stop_requested()) {
                        telemetry::Span migration_span{"runtime.dependency_backfill.cached_global_migration_page",
                                                       telemetry::current_operation_id(),
                                                       telemetry::SpanKind::internal, "dependency_backfill"};
                        migration_span.attribute("recode.project.id", config_.id.value());
                        migration_span.attribute("recode.backfill.migration.page.limit", std::int64_t{64});
                        const auto migration = dependency_index_->migrate_cached_global_dependencies_page(64U);
                        if (!migration) {
                            migration_span.fail(migration.error(), "cached_artifact_migration");
                            throw std::runtime_error(migration.error().message);
                        }
                        migrated_artifacts += migration->artifact_count;
                        inserted_dependencies += migration->dependency_count;
                        migration_span.attribute("recode.backfill.migration.artifact_count",
                                                 static_cast<std::int64_t>(migration->artifact_count));
                        migration_span.attribute("recode.backfill.migration.dependency_count",
                                                 static_cast<std::int64_t>(migration->dependency_count));
                        migration_span.result(migration->complete ? "complete" : "page_committed");
                        if (migration->complete)
                            break;
                    }
                    if (stop.stop_requested())
                        break;
                    telemetry::log(telemetry::Severity::info, "dependency_backfill",
                                   "Cached global-symbol dependency migration completed without native decompilation",
                                   std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                              telemetry::Field{"recode.backfill.migration.artifacts",
                                                               static_cast<std::int64_t>(migrated_artifacts)},
                                              telemetry::Field{"recode.backfill.migration.dependencies",
                                                               static_cast<std::int64_t>(inserted_dependencies)}});
                }
                auto claimed = dependency_index_->claim_backfill(lease_owner,
                                                                  initial_snapshot->current_revision().value,
                                                                  extractor_version);
                if (!claimed) {
                    report_error("claim", claimed.error());
                    wait_briefly();
                    continue;
                }
                owns_lease = *claimed;
                if (!owns_lease) {
                    // Coverage aggregation scans the full staged-function registry. Poll the queue from this
                    // background worker and defer that aggregate until all decompilation work, including the
                    // project coordinator, has drained; function workers must not block on it at page boundaries.
                    const auto reconciled = reconcile_dependency_coverage_if_idle();
                    if (!reconciled)
                        report_error("idle_coverage_reconcile", reconciled.error());
                    static_cast<void>(enable_decompilation_dispatch_after_backfill_if_ready());
                    wait_briefly();
                    continue;
                }
                auto active_revision = initial_snapshot->current_revision().value;
                if (const auto invalidated = dependency_index_->reconcile_coverage(active_revision); !invalidated)
                    report_error("coverage_invalidate", invalidated.error());

                while (!stop.stop_requested()) {
                    const auto snapshot = projection_->pinned_snapshot();
                    if (!snapshot)
                        throw std::runtime_error("Pinned project query is unavailable");
                    const auto revision = snapshot->current_revision().value;
                    const auto renewed = dependency_index_->claim_backfill(lease_owner, revision, extractor_version);
                    if (!renewed)
                        throw std::runtime_error(renewed.error().message);
                    if (!*renewed) {
                        owns_lease = false;
                        break;
                    }
                    if (revision != active_revision) {
                        active_revision = revision;
                        if (const auto invalidated = dependency_index_->reconcile_coverage(active_revision);
                            !invalidated)
                            report_error("coverage_invalidate", invalidated.error());
                    }
                    const auto progress = dependency_index_->backfill_progress();
                    if (!progress || !progress->has_value())
                        throw std::runtime_error(progress ? "Backfill progress disappeared" : progress.error().message);
                    if (progress->value().project_revision != revision)
                        continue;
                    if (progress->value().enumeration_complete) {
                        const auto reconciled = reconcile_dependency_coverage_if_indexed();
                        if (!reconciled)
                            report_error("coverage_reconcile", reconciled.error());
                        static_cast<void>(enable_decompilation_dispatch_after_backfill_if_ready());
                        owns_lease = false;
                        break;
                    }

                    core::contracts::ProjectModelFunctionTextSearchRequest request;
                    request.limit = page_size;
                    request.cursor_last_modified_at = progress->value().cursor_last_modified_at;
                    request.cursor_entity_id = progress->value().cursor_function_identity;
                    telemetry::Span page_span{"runtime.dependency_backfill.page", telemetry::current_operation_id(),
                                              telemetry::SpanKind::internal, "dependency_backfill"};
                    page_span.attribute("recode.project.id", config_.id.value());
                    page_span.attribute("recode.project.revision", static_cast<std::int64_t>(revision));
                    page_span.attribute("recode.backfill.page.limit", static_cast<std::int64_t>(page_size));
                    const auto page = snapshot->project_model_function_text_search_page(request);
                    if (!page)
                        throw std::runtime_error(page.error().message);
                    std::vector<std::pair<std::string, std::string>> staged_functions;
                    staged_functions.reserve(page->rows.size());
                    for (const auto& row : page->rows) {
                        if (row.function.external)
                            continue;
                        const auto identity = row.function.key.entity.value();
                        const auto fingerprint = decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(
                            row.function);
                        staged_functions.emplace_back(identity, fingerprint);
                    }
                    const auto unresolved = dependency_index_->stage_backfill_functions(lease_owner, staged_functions);
                    if (!unresolved)
                        throw std::runtime_error(unresolved.error().message);

                    const bool enumeration_complete = page->rows.size() < page_size;
                    std::optional<std::uint64_t> cursor_timestamp;
                    std::string cursor_identity;
                    if (!page->rows.empty()) {
                        cursor_timestamp = page->rows.back().last_modified_at;
                        cursor_identity = page->rows.back().function.key.entity.value();
                    }
                    if (const auto advanced = dependency_index_->advance_backfill(
                            lease_owner, cursor_timestamp, cursor_identity, enumeration_complete, 0U);
                        !advanced)
                        throw std::runtime_error(advanced.error().message);
                    page_span.attribute("recode.backfill.page.total_functions",
                                        static_cast<std::int64_t>(page->total_count));
                    page_span.attribute("recode.backfill.page.decompilation_admissions", std::int64_t{0});
                    page_span.attribute("recode.backfill.page.returned_functions",
                                        static_cast<std::int64_t>(page->rows.size()));
                    page_span.result(enumeration_complete ? "enumeration_complete" : "advanced");
                    if (enumeration_complete) {
                        static_cast<void>(enable_decompilation_dispatch_after_backfill_if_ready());
                        owns_lease = false;
                        const auto reconciled = reconcile_dependency_coverage_if_idle();
                        if (!reconciled)
                            report_error("coverage_reconcile", reconciled.error());
                        break;
                    }
                }
            } catch (const std::exception& error) {
                const auto diagnostic = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Dependency backfill page could not be committed and will be retried", error.what());
                telemetry::Span failure_span{"runtime.dependency_backfill.failure", telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "dependency_backfill"};
                failure_span.attribute("recode.project.id", config_.id.value());
                failure_span.fail(error.what());
                report_error("page", diagnostic);
                if (owns_lease)
                    static_cast<void>(dependency_index_->release_backfill(lease_owner));
                owns_lease = false;
            } catch (...) {
                const auto diagnostic = core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Dependency backfill failed with an unknown runtime error");
                telemetry::Span failure_span{"runtime.dependency_backfill.failure", telemetry::current_operation_id(),
                                             telemetry::SpanKind::internal, "dependency_backfill"};
                failure_span.attribute("recode.project.id", config_.id.value());
                failure_span.fail(diagnostic.message);
                report_error("page", diagnostic);
                if (owns_lease)
                    static_cast<void>(dependency_index_->release_backfill(lease_owner));
                owns_lease = false;
            }
            if (stop.stop_requested() && owns_lease)
                static_cast<void>(dependency_index_->release_backfill(lease_owner));
            wait_briefly();
        }
    }

    /// Advances one bounded page of the permanent project-wide internal-function decompilation task.
    /// @param task Claimed persistent coordinator row, including the active run and durable page state.
    /// @param stop Cooperative shutdown signal checked before any new page work is admitted.
    /// @return A completed scan result or one persisted yield while bounded discovery/child work continues.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_decompile_all_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.decompile_all_functions", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.task.run_id", task.active_run_id);
        constexpr auto page_limit = project_session_detail::maximum_decompile_all_page_size;
        // Full-project child pages run for many seconds; avoid repeated coordinator claims and child-count queries
        // while preserving a one-second upper bound on noticing that each function/source page has drained.
        constexpr auto child_task_poll_interval{std::chrono::milliseconds{1'000}};
        const auto parsed = project_session_detail::parse_decompile_all_task(task.payload_json);
        const auto all_functions_scope =
            task.parameters_json == project_session_detail::serialize_decompile_all_parameters();
        const auto all_source_artifacts_scope =
            task.parameters_json == project_session_detail::serialize_full_source_regeneration_parameters(false);
        const auto masm_only_scope =
            task.parameters_json == project_session_detail::serialize_full_source_regeneration_parameters(true);
        const auto function_asm_only_scope =
            task.parameters_json == project_session_detail::serialize_function_asm_regeneration_parameters();
        const auto source_only_scope = all_source_artifacts_scope || masm_only_scope || function_asm_only_scope;
        if (task.task_kind != "source_refresh" || (!all_functions_scope && !source_only_scope) ||
            (parsed && parsed->source_only != source_only_scope) ||
            (parsed && parsed->masm_only != (masm_only_scope || function_asm_only_scope)) ||
            (parsed && parsed->function_asm_only != function_asm_only_scope) ||
            task.function_identity.size() != 0U || !task.persistent ||
            !parsed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Project-wide decompilation received an unsupported task payload"));
        if (!task_queue_ || !dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project decompilation providers are unavailable"));
        if (task.current_run_id != 0 && task.current_run_id != task.active_run_id) {
            span.result("superseded_before_step");
            return task_queue::TaskHandlerResult{"superseded", false};
        }
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Project-wide decompilation stopped before its next bounded page"));

        auto state = *parsed;
        span.attribute("recode.source_refresh.all_functions.force_all", state.force_all);
        span.attribute("recode.source_refresh.source_only", state.source_only);
        span.attribute("recode.source_refresh.masm_only", state.masm_only);
        if (state.worklist_run_id == 0U)
            state.worklist_run_id = task.active_run_id;
        const auto backfill = dependency_index_->backfill_progress();
        if (!backfill)
            return std::unexpected(backfill.error());
        auto query = projection_->pinned_snapshot();
        if (!query || !backfill->has_value() || !backfill->value().enumeration_complete ||
            backfill->value().project_revision != query->current_revision().value)
            return yield_decompile_all_task(task, state, child_task_poll_interval);
        auto work = dependency_index_->decompilation_work_summary();
        if (!work)
            return std::unexpected(work.error());
        auto current_revision = query->current_revision().value;
        if (work->indexed_revision != current_revision ||
            work->eligible_functions != backfill->value().total_functions) {
            // The backfill worker normally reconciles coverage once the queue is idle. This coordinator itself can
            // keep the queue non-idle while it waits, leaving the completed backfill denominator stale forever.
            // Reconcile from the now-complete registry here so this queued operation cannot deadlock against its
            // own retry-wait row. This aggregate is a one-time background recovery step, not RPC/open-path work.
            const auto latest_snapshot = projection_->pinned_snapshot();
            if (!latest_snapshot)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Pinned project query is unavailable during coverage reconciliation"));
            if (latest_snapshot->current_revision().value != current_revision)
                return yield_decompile_all_task(task, state, child_task_poll_interval);
            const auto reconciled = dependency_index_->reconcile_coverage(current_revision);
            if (!reconciled)
                return std::unexpected(reconciled.error());
            work = dependency_index_->decompilation_work_summary();
            if (!work)
                return std::unexpected(work.error());
            if (work->indexed_revision != current_revision ||
                work->eligible_functions != backfill->value().total_functions)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Completed dependency backfill did not reconcile the decompilation coverage denominator"));

            // A newly started coordinator can reach this reconciliation before it has admitted its first function
            // page. Its initial progress total was read from the stale coverage row, so refresh that denominator
            // together with coverage rather than reporting zero while this run decompiles the full pending set.
            if (state.completed_functions == 0U && state.cursor.empty() && state.page_start.empty() &&
                state.page_end.empty() && state.page_functions.empty() && !state.page_enqueued &&
                !state.function_scan_complete)
                state.total_functions = state.force_all ? work->eligible_functions : work->pending_functions;
        }

        if (state.project_revision != current_revision) {
            // A project mutation invalidates the future scan cursor. Restart from the beginning; the indexed
            // status filter skips already-current functions, while force-all intentionally redoes every page.
            if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id, state.worklist_run_id);
                !cleared)
                return std::unexpected(cleared.error());
            state.project_revision = current_revision;
            state.worklist_run_id = task.active_run_id;
            state.completed_functions = 0U;
            state.total_functions = state.force_all ? work->eligible_functions : work->pending_functions;
            state.cursor.clear();
            state.page_start.clear();
            state.page_end.clear();
            state.page_functions.clear();
            state.page_enqueued = false;
            state.function_scan_complete = state.source_only;
            state.source_layout_cursor.clear();
            state.source_layout_scan_complete = false;
            state.source_file_cursor = {};
            state.page_source_files.clear();
            state.source_file_page_enqueued = false;
            state.completed_source_files = 0U;
            state.failed_source_files = 0U;
            state.source_files_complete = state.masm_only;
            state.masm_companions_complete = false;
            state.masm_sections_enqueued = false;
            state.shared_headers_enqueued = false;
            state.artifact_source_run_id_exclusive_ceiling = 0;
        }

        // A coordinator run is discovery context, not part of a globally shared function's identity. New children
        // therefore use the provider's ordinary zero-watermark lookup; only legacy in-flight child payloads retain
        // their previously serialized watermark until that function row is next requested.
        state.artifact_source_run_id_exclusive_ceiling = 0;

        if (!state.function_scan_complete && state.page_functions.empty()) {
            const auto page = dependency_index_->decompilation_function_page(state.cursor, page_limit, state.force_all);
            if (!page)
                return std::unexpected(page.error());
            if (page->functions.empty()) {
                state.completed_functions = state.total_functions -
                                            std::min(state.total_functions, work->pending_functions);
                span.attribute("recode.task_queue.completed_functions", static_cast<std::int64_t>(state.completed_functions));
                span.attribute("recode.task_queue.total_functions", static_cast<std::int64_t>(state.total_functions));
                span.attribute("recode.task_queue.remaining_functions",
                               static_cast<std::int64_t>(work->pending_functions));
                if (work->pending_functions != 0U) {
                    static_cast<void>(dependency_index_->clear_source_refresh_files(task.task_id,
                                                                                   state.worklist_run_id));
                    span.result("scan_complete_with_incomplete_functions");
                    // Child decompilations have already reached terminal queue states. Keep their individual failures
                    // visible in task history, but complete the coordinator so the all-functions run does not become
                    // a failure just because one function needs another attempt. The existing start operation scans
                    // only pending functions on its next run and restarts their terminal child tasks.
                    return task_queue::TaskHandlerResult{"scan_complete_with_incomplete_functions", false};
                }
                state.function_scan_complete = true;
                span.result("function_artifacts_complete");
                return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
            }
            state.page_start = state.cursor;
            state.page_end = page->functions.back().function_identity;
            state.page_functions = page->functions;
            state.page_enqueued = false;
        }

        if (!state.function_scan_complete && !state.page_enqueued) {
            GeneratedSourceFunctionLayoutPreparer layout_preparer;
            {
                std::scoped_lock lock{generated_source_task_publisher_mutex_};
                layout_preparer = generated_source_function_layout_preparer_;
            }
            std::size_t prepared_layout_function_count{};
            if (layout_preparer && !state.page_functions.empty()) {
                constexpr auto layout_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
                auto latest_query = projection_->pinned_snapshot();
                if (!latest_query)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Project query is unavailable before generated function layout preparation"));
                if (latest_query->current_revision().value != current_revision)
                    return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
                query = std::move(latest_query);

                std::unordered_map<std::string, std::size_t> page_function_offsets;
                page_function_offsets.reserve(state.page_functions.size());
                for (std::size_t index{}; index < state.page_functions.size(); ++index)
                    page_function_offsets.emplace(state.page_functions[index].function_identity, index);

                for (std::size_t offset{}; offset < state.page_functions.size(); offset += layout_batch_size) {
                    if (stop.stop_requested())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::cancelled,
                            "Project-wide decompilation stopped during bounded source layout preparation"));
                    const auto count = std::min(layout_batch_size, state.page_functions.size() - offset);
                    std::vector<std::string> function_ids;
                    function_ids.reserve(count);
                    for (std::size_t index{}; index < count; ++index)
                        function_ids.push_back(state.page_functions[offset + index].function_identity);
                    const auto functions = query->function_snapshots_by_identity(function_ids);
                    if (!functions)
                        return std::unexpected(functions.error());
                    if (functions->size() != function_ids.size())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::conflict,
                            "A function selected for source layout preparation changed during the bounded page"));

                    for (const auto& function : *functions) {
                        const auto offset_entry = page_function_offsets.find(function.key.entity.value());
                        if (offset_entry == page_function_offsets.end())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::projection_failure,
                                "Source layout preparation returned a function outside its selected page"));
                        auto& work_item = state.page_functions[offset_entry->second];
                        const auto fingerprint =
                            decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(function);
                        if (work_item.input_fingerprint != fingerprint)
                            return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
                        work_item.input_fingerprint = fingerprint;
                    }

                    const auto expected_revision = query->current_revision();
                    const auto prepared = layout_preparer(*functions, expected_revision);
                    if (!prepared) {
                        if (prepared.error().code == core::DiagnosticCode::conflict)
                            return yield_decompile_all_task(task, state, std::chrono::milliseconds{100});
                        return std::unexpected(prepared.error());
                    }
                    current_revision = prepared->value;
                    state.project_revision = current_revision;
                    ++prepared_layout_function_count;

                    latest_query = projection_->pinned_snapshot();
                    if (!latest_query)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Project query is unavailable after generated function layout preparation"));
                    if (latest_query->current_revision().value != current_revision)
                        return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
                    query = std::move(latest_query);
                }
            }
            state.project_revision = current_revision;
            span.attribute("recode.task_queue.source_layout_prepared_function_count",
                           static_cast<std::int64_t>(prepared_layout_function_count));
            span.attribute("recode.task_queue.source_layout_batch_size",
                           static_cast<std::int64_t>(core::contracts::maximum_function_snapshot_identity_batch_size));
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(state.page_functions.size());
            std::vector<std::string> function_identities;
            function_identities.reserve(state.page_functions.size());
            for (const auto& function : state.page_functions)
                function_identities.push_back(function.function_identity);
            const auto task_names = project_session_detail::decompile_function_task_names(*query, function_identities);
            const auto source_line_counts = dependency_index_->decompilation_source_line_counts(function_identities);
            if (!source_line_counts)
                return std::unexpected(source_line_counts.error());
            for (const auto& function : state.page_functions) {
                const auto task_name = task_names.find(function.function_identity);
                requests.push_back(project_session_detail::make_decompile_function_task_request(
                    function.function_identity, current_revision,
                    project_session_detail::DurableTaskOptions{state.force_all},
                    project_session_detail::project_decompile_all_priority, std::nullopt, true,
                    project_session_detail::serialize_task_options(
                        project_session_detail::DurableTaskOptions{true}),
                    task_name == task_names.end() ? std::string{} : task_name->second,
                    project_session_detail::decompile_function_work_units(*source_line_counts,
                                                                          function.function_identity),
                    function.input_fingerprint));
            }
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            state.page_enqueued = true;
            if (task_dispatcher_)
                task_dispatcher_->wake();
            span.attribute("recode.task_queue.page_size", static_cast<std::int64_t>(state.page_functions.size()));
            span.attribute("recode.task_queue.child_poll_delay_ms",
                           static_cast<std::int64_t>(child_task_poll_interval.count()));
            span.result("page_admitted");
            return yield_decompile_all_task(task, state, child_task_poll_interval);
        }

        if (!state.function_scan_complete) {
        std::vector<std::string> page_function_identities;
        page_function_identities.reserve(state.page_functions.size());
        for (const auto& function : state.page_functions)
            page_function_identities.push_back(function.function_identity);
        const auto children = task_queue_->function_page_counts("decompilation", page_function_identities);
        if (!children)
            return std::unexpected(children.error());
        const auto active_children = children->active();
        span.attribute("recode.task_queue.child_poll_delay_ms",
                       static_cast<std::int64_t>(child_task_poll_interval.count()));
        if (active_children != 0U)
            return yield_decompile_all_task(task, state, child_task_poll_interval);
        const auto terminal_errors = children->failed + children->cancelled + children->superseded;
        span.attribute("recode.task_queue.page_completed_functions", static_cast<std::int64_t>(children->completed));
        span.attribute("recode.task_queue.page_terminal_error_count", static_cast<std::int64_t>(terminal_errors));
        if (children->total() != state.page_functions.size())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Project-wide task lost one or more child function rows"));

        if (const auto staged = stage_function_source_files(task.task_id, state.worklist_run_id,
                                                            page_function_identities);
            !staged)
            return std::unexpected(staged.error());

        state.cursor = state.page_end;
        state.completed_functions = std::min<std::uint64_t>(
            state.total_functions, state.completed_functions + children->completed);
        state.page_start.clear();
        state.page_end.clear();
        state.page_functions.clear();
        state.page_enqueued = false;
        span.attribute("recode.task_queue.completed_functions", static_cast<std::int64_t>(state.completed_functions));
        span.attribute("recode.task_queue.total_functions", static_cast<std::int64_t>(state.total_functions));
        span.result("page_complete");
        return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
        }

        if (!source_regeneration_enabled() && !state.masm_only) {
            if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id,
                                                                                   state.worklist_run_id);
                !cleared)
                return std::unexpected(cleared.error());
            return finish_decompile_all_masm_sections(task, state);
        }

        if (!state.source_layout_scan_complete) {
            telemetry::Span layout_span{"task_queue.decompile_all.source_layout_page",
                                        telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                        "task_queue"};
            const auto page = dependency_index_->decompilation_function_page(
                state.source_layout_cursor, page_limit, true);
            if (!page)
                return std::unexpected(page.error());
            layout_span.attribute("recode.task_queue.page_size",
                                  static_cast<std::int64_t>(page->functions.size()));
            if (page->functions.empty()) {
                state.source_layout_scan_complete = true;
                layout_span.result("layout_scan_complete");
                return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
            }

            std::vector<std::string> function_ids;
            function_ids.reserve(page->functions.size());
            for (const auto& function : page->functions)
                function_ids.push_back(function.function_identity);

            GeneratedSourceFunctionLayoutPreparer layout_preparer;
            {
                std::scoped_lock lock{generated_source_task_publisher_mutex_};
                layout_preparer = generated_source_function_layout_preparer_;
            }
            auto query = projection_->pinned_snapshot();
            if (!query || query->current_revision().value != state.project_revision)
                return yield_decompile_all_task(task, state, std::chrono::milliseconds{100});
            // Function-only ASM regeneration needs stable function-to-file membership so each queued companion
            // can keep the normal generated-source path. Preparing that indexed layout is metadata-only: the
            // function companion lane publishes the .asm file and never invokes the .h/.cpp source publisher.
            if (layout_preparer && (!state.masm_only || state.function_asm_only)) {
                constexpr auto layout_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
                for (std::size_t offset{}; offset < function_ids.size(); offset += layout_batch_size) {
                    if (stop.stop_requested())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::cancelled,
                            "Project-wide source layout scan stopped during its bounded page"));
                    const auto count = std::min(layout_batch_size, function_ids.size() - offset);
                    const auto ids = std::span<const std::string>{function_ids}.subspan(offset, count);
                    const auto functions = query->function_snapshots_by_identity(ids);
                    if (!functions)
                        return std::unexpected(functions.error());
                    if (functions->size() != ids.size())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::conflict,
                            "A function changed during the bounded source layout scan"));

                    const auto prepared = layout_preparer(*functions, query->current_revision());
                    if (!prepared) {
                        if (prepared.error().code == core::DiagnosticCode::conflict)
                            return yield_decompile_all_task(task, state, std::chrono::milliseconds{100});
                        return std::unexpected(prepared.error());
                    }
                    state.project_revision = prepared->value;
                    query = projection_->pinned_snapshot();
                    if (!query)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Project query is unavailable after source layout scan preparation"));
                    if (query->current_revision().value != prepared->value)
                        return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
                }
            }

            if (const auto staged = stage_function_source_files(task.task_id, state.worklist_run_id, function_ids,
                                                               state.masm_only);
                !staged)
                return std::unexpected(staged.error());
            state.source_layout_cursor = page->functions.back().function_identity;
            state.source_layout_scan_complete = !page->next_cursor.has_value();
            layout_span.result("layout_page_staged");
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
        }

        if (state.page_source_files.empty()) {
            telemetry::Span source_page_span{"task_queue.decompile_all.source_file_page",
                                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                             "task_queue"};
            source_page_span.attribute("recode.task_queue.requested_page_size",
                                       static_cast<std::int64_t>(
                                           project_session_detail::maximum_decompile_all_source_file_page_size));
            const auto page = dependency_index_->query_source_refresh_files(
                task.task_id, state.worklist_run_id, state.source_file_cursor,
                static_cast<std::uint32_t>(project_session_detail::maximum_decompile_all_source_file_page_size));
            if (!page)
                return std::unexpected(page.error());
            source_page_span.attribute("recode.task_queue.page_size",
                                       static_cast<std::int64_t>(page->source_files.size()));
            if (page->source_files.empty()) {
                if (!state.source_files_complete) {
                    state.source_files_complete = true;
                    if (!masm_companion_regeneration_enabled()) {
                        state.masm_companions_complete = true;
                        if (state.failed_source_files == 0U)
                            if (const auto cleared = dependency_index_->clear_source_refresh_files(
                                    task.task_id, state.worklist_run_id);
                                !cleared)
                                return std::unexpected(cleared.error());
                        return finish_decompile_all_masm_sections(task, state);
                    }
                    state.source_file_cursor = {};
                    source_page_span.result("cpp_publication_complete");
                    return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
                }
                state.masm_companions_complete = true;
                if (state.failed_source_files == 0U)
                    if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id,
                                                                                           state.worklist_run_id);
                        !cleared)
                        return std::unexpected(cleared.error());
                span.attribute("recode.source_refresh.all_functions.unique_source_files",
                               static_cast<std::int64_t>(state.completed_source_files));
                source_page_span.result("masm_companions_complete");
                return finish_decompile_all_masm_sections(task, state);
            }
            state.page_source_files = page->source_files;
            state.source_file_page_enqueued = false;
            source_page_span.result("page_loaded");
        }

        const bool masm_phase = state.source_files_complete;
        std::vector<core::SourceFileIdentity> selected_files;
        selected_files.reserve(state.page_source_files.size());
        for (const auto& identity : state.page_source_files)
            if (!masm_phase || project_session_detail::is_generated_cpp_source_file(identity))
                selected_files.push_back(identity);
        if (selected_files.empty()) {
            state.source_file_cursor = state.page_source_files.back();
            state.page_source_files.clear();
            state.source_file_page_enqueued = false;
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
        }

        std::vector<std::string> resource_keys;
        resource_keys.reserve(selected_files.size());
        for (const auto& identity : selected_files)
            resource_keys.push_back(project_session_detail::source_file_task_resource_key(identity));
        const auto child_task_kind = masm_phase ? "regenerate_masm_companion" : "regenerate_source_file";
        if (!state.source_file_page_enqueued) {
            telemetry::Span enqueue_span{"task_queue.decompile_all.source_file_page_enqueue",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "task_queue"};
            enqueue_span.attribute("recode.task_queue.page_size",
                                   static_cast<std::int64_t>(selected_files.size()));
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(selected_files.size());
            const bool defer_masm = masm_companion_regeneration_enabled();
            for (const auto& identity : selected_files) {
                const auto work_units = project_session_detail::estimate_source_file_work_units(
                    identity, config_.directory.parent_path().parent_path() / "recode");
                if (masm_phase) {
                    // This final pass joins companions scheduled by their C++ publishers, or admits missing tasks,
                    // only after every source page is current and all referenced linker identities are available.
                    requests.push_back(project_session_detail::make_regenerate_masm_companion_task_request(
                        {identity, work_units, true}, state.project_revision, 0, 0U, false,
                        (state.force_all || state.source_only) ? state.worklist_run_id : 0U));
                } else {
                    // The source publisher commits linker identities before it returns. Start the companion on its
                    // dedicated bounded queue immediately, where unresolved callees yield until later source pages
                    // publish their identities; the final MASM pass below still settles the complete worklist.
                    requests.push_back(project_session_detail::make_regenerate_source_file_task_request(
                        {identity, 0U, work_units, defer_masm},
                        state.project_revision, 0, std::nullopt, 0U, true,
                        (state.force_all || state.source_only) ? state.worklist_run_id : 0U,
                        state.worklist_run_id, defer_masm, true));
                }
            }
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            state.source_file_page_enqueued = true;
            if (masm_phase) {
                if (masm_companion_dispatcher_) {
                    masm_companion_dispatcher_->enable_dispatch();
                    masm_companion_dispatcher_->wake();
                }
            } else if (task_dispatcher_) {
                task_dispatcher_->wake();
            }
            enqueue_span.attribute("recode.task_queue.child_poll_delay_ms",
                                   static_cast<std::int64_t>(child_task_poll_interval.count()));
            enqueue_span.result("page_admitted");
            return yield_decompile_all_task(task, state, child_task_poll_interval);
        }
        telemetry::Span status_span{"task_queue.decompile_all.source_file_page_status",
                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                    "task_queue"};
        status_span.attribute("recode.task_queue.page_size", static_cast<std::int64_t>(selected_files.size()));
        const auto child_queue_name = masm_phase ? "masm_companion_generation" : "decompilation";
        const auto file_counts = task_queue_->task_page_counts(child_queue_name, child_task_kind, resource_keys);
        if (!file_counts)
            return std::unexpected(file_counts.error());
        if (file_counts->total() != selected_files.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                masm_phase ? "Project-wide refresh lost one or more MASM companion tasks"
                           : "Project-wide refresh lost one or more globally shared source-file tasks"));
        status_span.attribute("recode.task_queue.completed_count", static_cast<std::int64_t>(file_counts->completed));
        status_span.attribute("recode.task_queue.active_count", static_cast<std::int64_t>(file_counts->active()));
        status_span.attribute("recode.task_queue.failed_count", static_cast<std::int64_t>(file_counts->failed));
        status_span.attribute("recode.task_queue.child_poll_delay_ms",
                              static_cast<std::int64_t>(child_task_poll_interval.count()));
        if (file_counts->active() != 0U) {
            status_span.result("page_in_progress");
            return yield_decompile_all_task(task, state, child_task_poll_interval);
        }
        // Continue admitting later C++ pages while this page's companions are still running. The final MASM phase
        // below settles the whole companion worklist, so a page-local MASM barrier only serializes the two outputs.
        status_span.result("page_complete");
        const auto errors = file_counts->failed + file_counts->cancelled + file_counts->superseded;
        state.failed_source_files += errors;
        if (!masm_phase)
            state.completed_source_files += file_counts->completed + errors;
        state.source_file_cursor = state.page_source_files.back();
        state.page_source_files.clear();
        state.source_file_page_enqueued = false;
        return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
    }

    /// Persists the coordinator cursor and bounded progress while releasing its worker slot.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    yield_decompile_all_task(const task_queue::TaskRecord& task,
                             const project_session_detail::DecompileAllFunctionsTask& state,
                             std::chrono::milliseconds delay) {
        const auto yielded = task_queue_->yield_task(task.task_id, task.active_run_id, task.lease_owner,
                                                     project_session_detail::serialize_decompile_all_task(state),
                                                     state.completed_functions, state.total_functions, delay);
        if (!yielded)
            return std::unexpected(yielded.error());
        return task_queue::TaskHandlerResult{"decompile_all_functions_step", true, true};
    }

    /// Makes full regeneration terminal only after every PE section coordinator and its include-part children settle.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult> finish_decompile_all_masm_sections(
        const task_queue::TaskRecord& task, project_session_detail::DecompileAllFunctionsTask& state) {
        telemetry::Span span{"task_queue.decompile_all.masm_sections", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.task.run_id", task.active_run_id);
        span.attribute("recode.source.masm.full_regeneration_generation",
                       static_cast<std::int64_t>(state.worklist_run_id));
        if (!state.force_all && !state.source_only) {
            const auto queued = enqueue_masm_data_section_inventory_refresh();
            if (!queued && masm_data_section_regeneration_enabled()) {
                span.fail(queued.error(), "enqueue_masm_section_inventory_refresh");
                return std::unexpected(queued.error());
            }
            span.result(queued ? "incremental_section_refresh_queued" : "section_publisher_unavailable");
            return task_queue::TaskHandlerResult{
                state.failed_source_files == 0U ? "all_internal_functions_and_sources_complete"
                                                : "all_internal_functions_sources_partial",
                false};
        }
        if (state.source_only && !state.masm_only && !state.shared_headers_enqueued) {
            const auto queued = enqueue_project_headers_generation(state.worklist_run_id, task.task_id);
            if (!queued) {
                span.fail(queued.error(), "enqueue_full_project_headers");
                return std::unexpected(queued.error());
            }
            state.shared_headers_enqueued = true;
            span.attribute("recode.source_refresh.shared_headers_queued", true);
            span.result("project_headers_enqueued");
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
        }
        if (state.function_asm_only) {
            span.result("function_assembly_complete");
            return task_queue::TaskHandlerResult{
                state.failed_source_files == 0U ? "all_function_asm_artifacts_complete"
                                                : "all_function_asm_artifacts_partial",
                false};
        }
        if (!state.masm_sections_enqueued) {
            const auto queued = enqueue_masm_data_section_inventory_refresh(
                0U, state.worklist_run_id, task.task_id);
            if (!queued) {
                if (queued.error().code == core::DiagnosticCode::resource_unavailable &&
                    !masm_data_section_regeneration_enabled()) {
                    span.result("section_publisher_unavailable");
                    return task_queue::TaskHandlerResult{
                        state.failed_source_files == 0U ? "all_internal_functions_and_sources_complete"
                                                        : "all_internal_functions_sources_partial",
                        false};
                }
                span.fail(queued.error(), "enqueue_full_masm_section_inventory");
                return std::unexpected(queued.error());
            }
            state.masm_sections_enqueued = true;
            span.attribute("recode.source.masm.section.inventory_queued", true);
            span.result("section_inventory_enqueued");
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{0});
        }

        const auto children = task_queue_->child_counts(task.task_id);
        if (!children) {
            span.fail(children.error(), "full_masm_section_child_counts");
            return std::unexpected(children.error());
        }
        span.attribute("recode.source.masm.section.child_total", static_cast<std::int64_t>(children->total()));
        span.attribute("recode.source.masm.section.child_active", static_cast<std::int64_t>(children->active()));
        span.attribute("recode.source.masm.section.child_failed",
                       static_cast<std::int64_t>(children->failed + children->cancelled + children->superseded));
        if (children->active() != 0U) {
            span.result("section_tasks_in_progress");
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{1'000});
        }
        state.failed_source_files += children->failed + children->cancelled + children->superseded;
        span.result(state.failed_source_files == 0U ? "all_sections_complete" : "section_tasks_partial");
        const auto complete_result = state.masm_only ? "all_masm_artifacts_complete"
                                                     : "all_internal_functions_and_sources_complete";
        const auto partial_result = state.masm_only ? "all_masm_artifacts_partial"
                                                    : "all_internal_functions_sources_partial";
        return task_queue::TaskHandlerResult{state.failed_source_files == 0U ? complete_result : partial_result,
                                             false};
    }

    /// Bounds the parallel MASM fan-out to the current source-file page by waiting only for its active CPP companions.
    /// Completed and failed tasks are terminal here; the later MASM pass reuses completed results and retries failures.
    [[nodiscard]] core::Result<bool> source_page_has_active_masm_companions(
        std::span<const core::SourceFileIdentity> source_files) const {
        telemetry::Span span{"task_queue.source_file_page.masm_barrier", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.source.file.page_size", static_cast<std::int64_t>(source_files.size()));
        std::vector<std::string> cpp_resource_keys;
        cpp_resource_keys.reserve(source_files.size());
        for (const auto& identity : source_files)
            if (project_session_detail::is_generated_cpp_source_file(identity))
                cpp_resource_keys.push_back(project_session_detail::source_file_task_resource_key(identity));
        span.attribute("recode.source.masm.page_companion_count",
                       static_cast<std::int64_t>(cpp_resource_keys.size()));
        if (cpp_resource_keys.empty() || !masm_companion_regeneration_enabled()) {
            span.result("no_parallel_companions");
            return false;
        }
        const auto counts = task_queue_->task_page_counts("masm_companion_generation", "regenerate_masm_companion",
                                                          cpp_resource_keys);
        if (!counts) {
            span.fail(counts.error(), "masm_companion_page_counts");
            return std::unexpected(counts.error());
        }
        // Missing rows are possible only for work admitted by an older source-task payload or a failed C++ publish;
        // the bounded final MASM pass remains responsible for those identities.
        const bool active = counts->active() != 0U;
        span.attribute("recode.source.masm.page_task_count", static_cast<std::int64_t>(counts->total()));
        span.attribute("recode.source.masm.page_active_count", static_cast<std::int64_t>(counts->active()));
        span.result(active ? "companions_active" : "companions_settled_or_deferred");
        return active;
    }

    /// Stages current owner files for a bounded set of function identities using the indexed member-owner query.
    [[nodiscard]] core::Result<void> stage_function_source_files(
        std::uint64_t task_id, std::uint64_t worklist_run_id, std::span<const std::string> function_ids,
        bool implementation_files_only = false) {
        telemetry::Span span{"source.refresh.function_file_owners", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.refresh.function_count", static_cast<std::int64_t>(function_ids.size()));
        if (function_ids.empty()) {
            span.attribute("recode.source.refresh.owner_count", std::int64_t{0});
            span.attribute("recode.source.refresh.staged_file_count", std::int64_t{0});
            span.result("no_functions");
            return {};
        }
        constexpr auto member_limit = core::contracts::maximum_generated_source_member_owner_batch_size;
        constexpr auto function_limit = member_limit / 2U;
        const auto query = projection_->pinned_snapshot();
        if (!query) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Project query is unavailable while staging function output files");
            span.fail(error, "query_unavailable");
            return std::unexpected(error);
        }
        std::size_t owner_count{};
        std::size_t staged_file_count{};
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_limit) {
            const auto count = std::min(function_limit, function_ids.size() - offset);
            std::vector<core::GeneratedSourceFileMember> members;
            members.reserve(count * 2U);
            for (const auto& function_id : function_ids.subspan(offset, count)) {
                members.push_back({core::GeneratedSourceEntityKind::function, function_id,
                                   core::GeneratedSourceEntityRole::definition});
                members.push_back({core::GeneratedSourceEntityKind::function, function_id,
                                   core::GeneratedSourceEntityRole::declaration});
            }
            const auto owners = query->generated_source_member_owners(members);
            if (!owners) {
                span.fail(owners.error(), "member_owner_lookup");
                return std::unexpected(owners.error());
            }
            owner_count += owners->size();
            std::vector<core::SourceFileIdentity> identities;
            identities.reserve(owners->size());
            for (const auto& owner : *owners)
                if (!implementation_files_only || owner.relative_path.ends_with(".cpp"))
                    identities.push_back({owner.file_id});
            if (const auto staged = dependency_index_->stage_source_refresh_files(task_id, worklist_run_id,
                                                                                   identities);
                !staged) {
                span.fail(staged.error(), "stage_file_worklist");
                return std::unexpected(staged.error());
            }
            staged_file_count += identities.size();
        }
        span.attribute("recode.source.refresh.owner_count", static_cast<std::int64_t>(owner_count));
        span.attribute("recode.source.refresh.staged_file_count", static_cast<std::int64_t>(staged_file_count));
        span.result(owner_count == 0U ? "no_current_file_owners" : "file_owners_staged");
        return {};
    }

    /// Persists impact-coordinator progress and releases its worker slot between bounded pages.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    yield_source_refresh_impact_task(const task_queue::TaskRecord& task,
                                     const project_session_detail::SourceRefreshImpactTask& state,
                                     std::chrono::milliseconds delay) {
        const auto completed = state.completed_functions + state.completed_source_files;
        const auto total = state.discovered_functions + state.discovered_source_files;
        const auto yielded = task_queue_->yield_task(task.task_id, task.active_run_id, task.lease_owner,
                                                     project_session_detail::serialize_source_refresh_impact_task(state),
                                                     completed, total, delay);
        if (!yielded)
            return std::unexpected(yielded.error());
        return task_queue::TaskHandlerResult{"source_refresh_step", true, true};
    }

    /// Runs the shared post-decompilation file phase for an impact scope.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_source_refresh_impact_files(const task_queue::TaskRecord& task,
                                        project_session_detail::SourceRefreshImpactTask& state,
                                        std::stop_token stop, telemetry::Span& parent_span) {
        constexpr auto page_limit = project_session_detail::maximum_decompile_all_source_file_page_size;
        // Reverse-index and pending-file reads have independent 500-row API caps; the durable worklist can page
        // larger batches, but its discovery requests must stay within those bounded query contracts.
        constexpr std::uint32_t reverse_lookup_page_limit{500U};
        // Child source tasks often run for hundreds of milliseconds. Polling every 200 ms repeatedly reacquires
        // the durable coordinator and re-queries the same child page; one-second polling keeps completion
        // detection bounded while reducing coordinator/SQLite churn during large materialization pages.
        constexpr auto child_task_poll_interval{std::chrono::milliseconds{1'000}};
        const auto yield = [&](std::chrono::milliseconds delay) {
            return yield_source_refresh_impact_task(task, state, delay);
        };
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Source-refresh file phase stopped before its next page"));

        if (!state.source_file_seeds_staged) {
            if (const auto staged = dependency_index_->stage_source_refresh_files(
                    task.task_id, state.worklist_run_id, state.source_file_seeds);
                !staged)
                return std::unexpected(staged.error());
            state.source_file_seeds_staged = true;
        }

        if (!state.entity_file_discovery_complete) {
            if (state.keys.empty()) {
                state.entity_file_discovery_complete = true;
            } else {
                const auto page = dependency_index_->query_dependent_source_files(
                    state.keys, state.entity_file_cursor, reverse_lookup_page_limit);
                if (!page)
                    return std::unexpected(page.error());
                state.source_file_coverage_incomplete = state.source_file_coverage_incomplete ||
                                                        page->incomplete_source_files != 0U;
                state.pending_file_discovery_started = state.pending_file_discovery_started ||
                                                       page->pending_source_files != 0U;
                if (page->source_files.empty()) {
                    state.entity_file_discovery_complete = true;
                } else {
                    if (const auto staged = dependency_index_->stage_source_refresh_files(
                            task.task_id, state.worklist_run_id, page->source_files);
                        !staged)
                        return std::unexpected(staged.error());
                    state.entity_file_cursor = page->source_files.back();
                    state.entity_file_discovery_complete = !page->next_cursor.has_value();
                    return yield(std::chrono::milliseconds{0});
                }
            }
        }

        if (!state.include_file_discovery_complete) {
            if (state.include_file_seeds.empty()) {
                state.include_file_discovery_complete = true;
            } else {
                const auto page = dependency_index_->query_dependent_source_files(
                    state.include_file_seeds, state.include_file_cursor, reverse_lookup_page_limit);
                if (!page)
                    return std::unexpected(page.error());
                state.source_file_coverage_incomplete = state.source_file_coverage_incomplete ||
                                                        page->incomplete_source_files != 0U;
                state.pending_file_discovery_started = state.pending_file_discovery_started ||
                                                       page->pending_source_files != 0U;
                if (page->source_files.empty()) {
                    state.include_file_discovery_complete = true;
                } else {
                    if (const auto staged = dependency_index_->stage_source_refresh_files(
                            task.task_id, state.worklist_run_id, page->source_files);
                        !staged)
                        return std::unexpected(staged.error());
                    state.include_file_cursor = page->source_files.back();
                    state.include_file_discovery_complete = !page->next_cursor.has_value();
                    return yield(std::chrono::milliseconds{0});
                }
            }
        }

        if (state.entity_file_discovery_complete && state.include_file_discovery_complete &&
            !state.pending_file_discovery_started)
            state.pending_file_discovery_complete = true;
        if (state.entity_file_discovery_complete && state.include_file_discovery_complete &&
            state.pending_file_discovery_started && !state.pending_file_discovery_complete) {
            const auto pending = dependency_index_->query_pending_source_files(state.pending_file_cursor,
                                                                                reverse_lookup_page_limit);
            if (!pending)
                return std::unexpected(pending.error());
            if (pending->source_files.empty()) {
                state.pending_file_discovery_complete = true;
            } else {
                if (const auto staged = dependency_index_->stage_source_refresh_files(
                        task.task_id, state.worklist_run_id, pending->source_files);
                    !staged)
                    return std::unexpected(staged.error());
                state.pending_file_cursor = pending->source_files.back();
                state.pending_file_discovery_complete = !pending->next_cursor.has_value();
                return yield(std::chrono::milliseconds{0});
            }
        }

        if (!state.entity_file_discovery_complete || !state.include_file_discovery_complete ||
            !state.pending_file_discovery_complete)
            return yield(std::chrono::milliseconds{0});

        if (state.page_source_files.empty()) {
            const auto page = dependency_index_->query_source_refresh_files(
                task.task_id, state.worklist_run_id, state.file_work_cursor, page_limit);
            if (!page)
                return std::unexpected(page.error());
            if (page->source_files.empty()) {
                if (!state.source_files_complete) {
                    state.source_files_complete = true;
                    if (!masm_companion_regeneration_enabled() || !state.regenerate_masm_companions) {
                        state.masm_companions_complete = true;
                        const bool incomplete = state.source_file_coverage_incomplete ||
                                                state.source_file_error_count != 0U ||
                                                state.function_error_count != 0U ||
                                                state.function_coverage_incomplete;
                        if (!incomplete)
                            if (const auto cleared = dependency_index_->clear_source_refresh_files(
                                    task.task_id, state.worklist_run_id);
                                !cleared)
                                return std::unexpected(cleared.error());
                        if (state.regenerate_masm_companions)
                            queue_masm_data_section_inventory_refresh_after_source_publication();
                        return task_queue::TaskHandlerResult{
                            incomplete ? "source_refresh_partial" : "source_refresh_complete", false};
                    }
                    state.file_work_cursor = {};
                    return yield(std::chrono::milliseconds{0});
                }
                state.masm_companions_complete = true;
                const bool incomplete = state.source_file_coverage_incomplete || state.source_file_error_count != 0U ||
                                        state.function_error_count != 0U || state.function_coverage_incomplete;
                if (!incomplete)
                    if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id,
                                                                                           state.worklist_run_id);
                        !cleared)
                        return std::unexpected(cleared.error());
                if (state.regenerate_masm_companions)
                    queue_masm_data_section_inventory_refresh_after_source_publication();
                return task_queue::TaskHandlerResult{
                    incomplete ? "source_refresh_partial" : "source_refresh_complete", false};
            }
            state.page_source_files = page->source_files;
            state.source_file_page_enqueued = false;
            state.page_masm_section_resource_keys.clear();
        }

        const bool masm_phase = state.source_files_complete;
        std::vector<core::SourceFileIdentity> selected_files;
        selected_files.reserve(state.page_source_files.size());
        for (const auto& identity : state.page_source_files)
            if (masm_phase
                    ? (project_session_detail::is_generated_cpp_source_file(identity) ||
                       project_session_detail::is_masm_data_section_part_source_file(identity))
                    : !project_session_detail::is_masm_data_section_part_source_file(identity))
                selected_files.push_back(identity);
        if (selected_files.empty()) {
            state.file_work_cursor = state.page_source_files.back();
            state.page_source_files.clear();
            state.source_file_page_enqueued = false;
            state.page_masm_section_resource_keys.clear();
            return yield(std::chrono::milliseconds{0});
        }

        std::vector<core::SourceFileIdentity> companion_files;
        std::vector<core::SourceFileIdentity> section_part_files;
        companion_files.reserve(selected_files.size());
        section_part_files.reserve(selected_files.size());
        for (const auto& identity : selected_files) {
            if (project_session_detail::is_masm_data_section_part_source_file(identity))
                section_part_files.push_back(identity);
            else if (!masm_phase || project_session_detail::is_generated_cpp_source_file(identity))
                companion_files.push_back(identity);
        }

        struct SectionImpact final {
            std::string address_space;
            std::uint64_t owner_start_offset{};
            std::uint32_t part_count{};
            std::string artifact_name;
            std::set<std::uint32_t> part_indices;
        };
        std::map<std::string, SectionImpact, std::less<>> section_impacts;
        std::uint64_t invalid_section_file_count{};
        if (masm_phase && !state.source_file_page_enqueued && !section_part_files.empty()) {
            constexpr std::size_t maximum_record_batch_size{500U};
            std::map<std::string, decompilation_index::SourceFileIndexRecord, std::less<>> records_by_identity;
            for (std::size_t offset{}; offset < section_part_files.size(); offset += maximum_record_batch_size) {
                const auto count = std::min(maximum_record_batch_size, section_part_files.size() - offset);
                const auto records = dependency_index_->source_file_records_if_present(
                    std::span<const core::SourceFileIdentity>{section_part_files.data() + offset, count});
                if (!records)
                    return std::unexpected(records.error());
                for (const auto& record : *records)
                    records_by_identity.emplace(record.identity.id, record);
            }

            for (const auto& identity : section_part_files) {
                const auto record = records_by_identity.find(identity.id);
                const auto& metadata = record == records_by_identity.end()
                                           ? std::optional<core::SourceFileArtifactMetadata>{}
                                           : record->second.artifact_metadata;
                if (!metadata || metadata->kind != "masm_data_section_part" || metadata->owner_id.empty() ||
                    metadata->artifact_name.empty() || metadata->address_space.empty() || metadata->part_index == 0U ||
                    metadata->part_count == 0U || metadata->part_index > metadata->part_count ||
                    metadata->range_begin_offset >= metadata->range_end_offset ||
                    identity.id != project_session_detail::masm_data_section_part_source_identity(
                                       metadata->owner_id, metadata->part_index).id ||
                    (record != records_by_identity.end() &&
                     record->second.relative_path !=
                         project_session_detail::masm_data_section_part_relative_path(metadata->artifact_name,
                                                                                     metadata->part_index))) {
                    ++invalid_section_file_count;
                    continue;
                }
                auto [impact_it, inserted] = section_impacts.try_emplace(
                    metadata->owner_id,
                    SectionImpact{metadata->address_space, metadata->owner_start_offset, metadata->part_count,
                                  metadata->artifact_name, {}});
                auto& impact = impact_it->second;
                if ((!inserted && (impact.address_space != metadata->address_space ||
                                   impact.owner_start_offset != metadata->owner_start_offset ||
                                   impact.part_count != metadata->part_count ||
                                   impact.artifact_name != metadata->artifact_name)) ||
                    !impact.part_indices.emplace(metadata->part_index).second) {
                    ++invalid_section_file_count;
                    continue;
                }
            }
        }

        std::vector<task_queue::TaskRequest> section_requests;
        if (!section_impacts.empty()) {
            const auto query = projection_ ? projection_->pinned_snapshot() : nullptr;
            if (!query)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Source-refresh coordinator cannot resolve MASM section owners"));
            section_requests.reserve(section_impacts.size());
            for (const auto& [owner_id, impact] : section_impacts) {
                const auto region = query->memory_region_at(
                    {core::AddressSpaceId{impact.address_space}, impact.owner_start_offset});
                if (!region)
                    return std::unexpected(region.error());
                if (!*region || (**region).id.value() != owner_id ||
                    (**region).range.start.offset != impact.owner_start_offset ||
                    (**region).range.start.space.name() != impact.address_space ||
                    !project_session_detail::is_masm_data_like_region(**region)) {
                    ++invalid_section_file_count;
                    continue;
                }
                project_session_detail::RegenerateMasmDataSectionTask section_task{
                    **region, impact.artifact_name, state.options.source_overlay_revision};
                // This is an explicit targeted regeneration. Carry the coordinator run as an execution-only force
                // token so an already completed section coordinator still rebuilds the selected part.
                section_task.regeneration_generation = state.worklist_run_id;
                section_task.requested_part_indices.assign(impact.part_indices.begin(), impact.part_indices.end());
                auto section_request = project_session_detail::make_regenerate_masm_data_section_task_request(
                    section_task, state.project_revision, task.task_id);
                section_request.priority = state.priority;
                section_requests.push_back(std::move(section_request));
            }
        }

        std::vector<std::string> resource_keys;
        resource_keys.reserve(companion_files.size());
        for (const auto& identity : companion_files)
            resource_keys.push_back(project_session_detail::source_file_task_resource_key(identity));
        std::vector<std::string> section_resource_keys;
        if (masm_phase && state.source_file_page_enqueued) {
            section_resource_keys = state.page_masm_section_resource_keys;
        } else {
            section_resource_keys.reserve(section_requests.size());
            for (const auto& request : section_requests)
                section_resource_keys.push_back(request.function_identity);
            std::ranges::sort(section_resource_keys);
            section_resource_keys.erase(std::unique(section_resource_keys.begin(), section_resource_keys.end()),
                                        section_resource_keys.end());
        }
        const auto child_task_kind = masm_phase ? "regenerate_masm_companion" : "regenerate_source_file";
        if (!state.source_file_page_enqueued) {
            std::vector<core::SourceFileIdentity> request_files;
            request_files.reserve(companion_files.size());
            // Explicit source seeds were admitted early for responsiveness and are also present in the durable
            // worklist. Keep them in the wait set below, but do not restart their completed file tasks here.
            for (const auto& identity : companion_files) {
                const bool already_enqueued_seed = !masm_phase && state.source_file_seeds_enqueued &&
                                                   std::ranges::find(state.source_file_seeds, identity) !=
                                                       state.source_file_seeds.end();
                const bool companion_admitted_by_cpp_task =
                    masm_phase && !state.masm_only && state.parallel_masm_companions &&
                    state.regenerate_masm_companions &&
                    masm_companion_regeneration_enabled();
                if (!already_enqueued_seed && !companion_admitted_by_cpp_task)
                    request_files.push_back(identity);
            }
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(request_files.size() + section_requests.size());
            const bool defer_masm = masm_companion_regeneration_enabled();
            for (const auto& identity : request_files) {
                const auto work_units = project_session_detail::estimate_source_file_work_units(
                    identity, config_.directory.parent_path().parent_path() / "recode");
                if (masm_phase) {
                    requests.push_back(project_session_detail::make_regenerate_masm_companion_task_request(
                        {identity, work_units}, state.project_revision, state.priority,
                        state.options.source_overlay_revision, true,
                        // Explicit MASM-only refreshes must create a new child generation even when the owner and
                        // project revision are unchanged; otherwise a completed companion task is coalesced and
                        // the requested materializer run never happens.
                        (state.masm_only || state.restart_existing_tasks || state.options.force_native_decompilation)
                            ? state.worklist_run_id
                            : 0U));
                } else {
                    requests.push_back(project_session_detail::make_regenerate_source_file_task_request(
                        {identity, 0U, work_units, defer_masm}, state.project_revision, state.priority, std::nullopt,
                        state.options.source_overlay_revision, true,
                        (state.restart_existing_tasks || state.options.force_native_decompilation)
                            ? state.worklist_run_id
                            : 0U,
                        state.worklist_run_id,
                        defer_masm && state.regenerate_masm_companions && state.parallel_masm_companions));
                }
            }
            requests.insert(requests.end(), section_requests.begin(), section_requests.end());
            if (!requests.empty()) {
                const auto enqueued = task_queue_->enqueue_page(requests);
                if (!enqueued)
                    return std::unexpected(enqueued.error());
            }
            if (invalid_section_file_count != 0U) {
                state.source_file_error_count += invalid_section_file_count;
                state.source_file_coverage_incomplete = true;
                parent_span.attribute("recode.source_refresh.impact.invalid_masm_section_file_count",
                                      static_cast<std::int64_t>(invalid_section_file_count));
            }
            state.page_masm_section_resource_keys = section_resource_keys;
            state.source_file_page_enqueued = true;
            if (masm_phase && !requests.empty()) {
                if (masm_companion_dispatcher_) {
                    masm_companion_dispatcher_->enable_dispatch();
                    masm_companion_dispatcher_->wake();
                }
            } else if (!masm_phase && !requests.empty() && task_dispatcher_) {
                task_dispatcher_->wake();
            }
            if (masm_phase && !section_requests.empty() && masm_generation_dispatcher_) {
                masm_generation_dispatcher_->enable_dispatch();
                masm_generation_dispatcher_->wake();
            }
            parent_span.attribute("recode.source_refresh.impact.waiting_queue",
                                  masm_phase ? "masm_companion_generation" : "decompilation");
            parent_span.attribute("recode.source_refresh.impact.child_page_size",
                                  static_cast<std::int64_t>(selected_files.size()));
            parent_span.attribute("recode.source_refresh.impact.child_enqueued_count",
                                  static_cast<std::int64_t>(requests.size()));
            parent_span.attribute("recode.source_refresh.impact.child_reused_seed_count",
                                  static_cast<std::int64_t>(masm_phase ? 0U
                                                                      : companion_files.size() - request_files.size()));
            parent_span.attribute("recode.source_refresh.impact.child_poll_delay_ms",
                                  static_cast<std::int64_t>(child_task_poll_interval.count()));
            return yield(child_task_poll_interval);
        }

        task_queue::TaskChildCounts counts;
        if (!resource_keys.empty()) {
            const auto companion_counts = task_queue_->task_page_counts(
                masm_phase ? "masm_companion_generation" : "decompilation", child_task_kind, resource_keys);
            if (!companion_counts)
                return std::unexpected(companion_counts.error());
            if (companion_counts->total() != resource_keys.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    masm_phase ? "Source-refresh coordinator lost one or more MASM companion tasks"
                               : "Source-refresh coordinator lost one or more globally shared file regeneration tasks"));
            counts = *companion_counts;
        }
        if (masm_phase && !section_resource_keys.empty()) {
            const auto section_counts = task_queue_->task_page_counts(
                "masm_generation", "regenerate_masm_data_section", section_resource_keys);
            if (!section_counts)
                return std::unexpected(section_counts.error());
            if (section_counts->total() != section_resource_keys.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Source-refresh coordinator lost one or more targeted MASM section tasks"));
            counts.pending += section_counts->pending;
            counts.running += section_counts->running;
            counts.retry_wait += section_counts->retry_wait;
            counts.paused += section_counts->paused;
            counts.completed += section_counts->completed;
            counts.failed += section_counts->failed;
            counts.cancelled += section_counts->cancelled;
            counts.superseded += section_counts->superseded;
        }
        if (counts.total() != resource_keys.size() + section_resource_keys.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Source-refresh coordinator lost one or more targeted source tasks"));
        if (counts.active() != 0U) {
            parent_span.attribute("recode.source_refresh.impact.waiting_queue",
                                  masm_phase ? "masm_generation_and_companions" : "decompilation");
            parent_span.attribute("recode.source_refresh.impact.child_active_count",
                                  static_cast<std::int64_t>(counts.active()));
            parent_span.attribute("recode.source_refresh.impact.child_pending_count",
                                  static_cast<std::int64_t>(counts.pending));
            parent_span.attribute("recode.source_refresh.impact.child_running_count",
                                  static_cast<std::int64_t>(counts.running));
            parent_span.attribute("recode.source_refresh.impact.child_poll_delay_ms",
                                  static_cast<std::int64_t>(child_task_poll_interval.count()));
            return yield(child_task_poll_interval);
        }
        if (!masm_phase) {
            const auto masm_active = source_page_has_active_masm_companions(state.page_source_files);
            if (!masm_active)
                return std::unexpected(masm_active.error());
            if (*masm_active) {
                parent_span.attribute("recode.source_refresh.impact.waiting_queue", "masm_companion_generation");
                parent_span.attribute("recode.source_refresh.impact.child_poll_delay_ms",
                                      static_cast<std::int64_t>(child_task_poll_interval.count()));
                return yield(child_task_poll_interval);
            }
        }
        const auto errors = counts.failed + counts.cancelled + counts.superseded;
        if (!masm_phase) {
            state.discovered_source_files += selected_files.size();
            state.completed_source_files += counts.completed + errors;
        }
        state.source_file_error_count += errors;
        state.file_work_cursor = state.page_source_files.back();
        state.page_source_files.clear();
        state.page_masm_section_resource_keys.clear();
        state.source_file_page_enqueued = false;
        return yield(std::chrono::milliseconds{0});
    }

    /// Advances project-wide shared-header generation by enqueueing existing one-file source tasks in bounded pages.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_project_headers_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.project_headers", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.task.run_id", task.active_run_id);
        const auto parameters = project_session_detail::serialize_project_headers_parameters();
        std::string state_error;
        auto state = project_session_detail::parse_project_headers_task(task.payload_json, &state_error);
        if (task.task_kind != "source_refresh")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Project-header refresh received task kind " + task.task_kind));
        if (task.parameters_json != parameters)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "Project-header refresh received unexpected task parameters: " + task.parameters_json));
        if (task.deduplication_key != "project_headers")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "Project-header refresh received unexpected deduplication key: " + task.deduplication_key));
        if (!task.persistent)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Project-header refresh task is not persistent"));
        if (!state) {
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "Project-header refresh received malformed task state: " + state_error));
        }
        if (task.current_run_id != 0 && task.current_run_id != task.active_run_id) {
            span.result("superseded_before_step");
            return task_queue::TaskHandlerResult{"superseded", false};
        }
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Project-header refresh stopped before its next bounded page"));
        if (!task_queue_ || !dependency_index_ || !projection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project-header refresh providers are unavailable"));

        const auto yield = [&](std::chrono::milliseconds delay) -> core::Result<task_queue::TaskHandlerResult> {
            const auto progress_completed = state->completed_files + state->failed_files;
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner,
                project_session_detail::serialize_project_headers_task(*state), progress_completed,
                state->discovered_files, delay);
            if (!yielded)
                return std::unexpected(yielded.error());
            return task_queue::TaskHandlerResult{"project_headers_step", true, true};
        };

        if (state->phase == "prepare") {
            GeneratedProjectHeaderLayoutPreparer preparer;
            {
                std::scoped_lock lock{generated_source_task_publisher_mutex_};
                preparer = generated_project_header_layout_preparer_;
            }
            if (!preparer)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Project-header layout preparation is not registered for this backend session"));
            const auto prepared = preparer(stop);
            if (!prepared) {
                span.fail(prepared.error(), "prepare_project_header_layouts");
                return std::unexpected(prepared.error());
            }
            state->phase = "types";
            span.result("shared_layouts_prepared");
            return yield(std::chrono::milliseconds{0});
        }

        if (state->phase == "types" || state->phase == "globals") {
            if (state->page_source_files.empty()) {
                auto query = projection_->pinned_snapshot();
                if (!query)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Project-header refresh cannot pin the current generated-file catalog"));
                const bool type_phase = state->phase == "types";
                const auto page = query->generated_source_file_page(
                    {.path_prefix = type_phase ? "types/" : "globals/",
                     .after_path = state->path_cursor.empty()
                                       ? std::optional<std::string>{}
                                       : std::optional<std::string>{state->path_cursor},
                     .limit = project_session_detail::maximum_project_header_file_page_size,
                     .kind = core::GeneratedSourceFileKind::header});
                if (!page)
                    return std::unexpected(page.error());
                if (page->files.empty()) {
                    if (type_phase) {
                        state->phase = "globals";
                        state->path_cursor.clear();
                        state->page_has_more = false;
                        span.result("type_headers_enumerated");
                        return yield(std::chrono::milliseconds{0});
                    }
                    if (state->failed_files != 0U) {
                        const auto diagnostic = core::Error::make(
                            core::DiagnosticCode::generation_failed,
                            "Project header generation failed for " + std::to_string(state->failed_files) +
                                " generated files",
                            "Inspect failed regenerate_source_file rows in Task Queue, then restart Generate project headers.");
                        span.fail(diagnostic, "regenerate_source_file_children");
                        return std::unexpected(diagnostic);
                    }
                    const auto current = projection_->pinned_snapshot();
                    if (!current)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Project-header refresh cannot pin its completion revision"));
                    state->completed_project_revision = current->current_revision().value;
                    state->phase = "finalize";
                    state->page_has_more = false;
                    span.result("shared_header_files_regenerated");
                    return yield(std::chrono::milliseconds{0});
                }
                state->page_source_files.reserve(page->files.size());
                for (const auto& file : page->files)
                    if (type_phase || project_session_detail::is_project_global_header_refresh_path(file.relative_path))
                        state->page_source_files.emplace_back(file.id);
                if (state->page_source_files.empty()) {
                    // A broad globals/ page can contain manual/source headers that the shared header task must
                    // preserve. Advance its indexed cursor and let the next bounded page find generated shards.
                    // If this was the last page, the following empty query performs the normal phase transition.
                    state->path_cursor = page->next_after_path.value_or(std::string{});
                    state->page_next_path_cursor.clear();
                    span.result("unselected_global_headers_skipped");
                    return yield(std::chrono::milliseconds{0});
                }
                state->page_next_path_cursor = page->next_after_path.value_or(std::string{});
                state->page_has_more = page->has_more;
                state->discovered_files += state->page_source_files.size();
                return yield(std::chrono::milliseconds{0});
            }

            std::vector<std::string> resource_keys;
            resource_keys.reserve(state->page_source_files.size());
            for (const auto& identity : state->page_source_files)
                resource_keys.push_back(project_session_detail::source_file_task_resource_key(identity));
            if (!state->page_enqueued) {
                const auto query = projection_->pinned_snapshot();
                if (!query)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Project-header refresh cannot pin the revision for its file page"));
                const auto revision = query->current_revision().value;
                state->project_revision = revision;
                std::vector<task_queue::TaskRequest> requests;
                requests.reserve(state->page_source_files.size());
                const auto generated_root = config_.directory.parent_path().parent_path() / "recode";
                for (const auto& identity : state->page_source_files) {
                    const auto work_units = project_session_detail::estimate_source_file_work_units(identity,
                                                                                                     generated_root);
                    requests.push_back(project_session_detail::make_regenerate_source_file_task_request(
                        {identity, 0U, work_units}, revision, 100, std::nullopt, 0U, true,
                        state->regeneration_generation == 0U ? revision : state->regeneration_generation,
                        revision, false, false, task.task_id));
                }
                const auto enqueued = task_queue_->enqueue_page(requests);
                if (!enqueued)
                    return std::unexpected(enqueued.error());
                state->page_enqueued = true;
                if (task_dispatcher_)
                    task_dispatcher_->wake();
                span.attribute("recode.task_queue.project_headers.page_size",
                               static_cast<std::int64_t>(state->page_source_files.size()));
                span.result("source_file_children_enqueued");
                return yield(std::chrono::milliseconds{500});
            }

            const auto counts = task_queue_->task_page_counts("decompilation", "regenerate_source_file", resource_keys);
            if (!counts)
                return std::unexpected(counts.error());
            if (counts->total() != state->page_source_files.size())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "Project-header refresh lost one or more source-file regeneration tasks"));
            if (counts->active() != 0U)
                return yield(std::chrono::milliseconds{500});
            const auto errors = counts->failed + counts->cancelled + counts->superseded;
            state->completed_files += counts->completed;
            state->failed_files += errors;
            const bool completed_type_phase = state->phase == "types" && !state->page_has_more;
            const bool completed_global_phase = state->phase == "globals" && !state->page_has_more;
            state->path_cursor = state->page_has_more ? state->page_next_path_cursor : std::string{};
            state->page_next_path_cursor.clear();
            state->page_source_files.clear();
            state->page_has_more = false;
            state->page_enqueued = false;
            if (completed_type_phase) {
                state->phase = "globals";
            } else if (completed_global_phase) {
                const auto current = projection_->pinned_snapshot();
                if (!current)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Project-header refresh cannot pin its completion revision"));
                state->completed_project_revision = current->current_revision().value;
                state->phase = "finalize";
            }
            span.attribute("recode.task_queue.project_headers.completed_files",
                           static_cast<std::int64_t>(state->completed_files));
            span.attribute("recode.task_queue.project_headers.failed_files",
                           static_cast<std::int64_t>(state->failed_files));
            span.result("source_file_page_complete");
            return yield(std::chrono::milliseconds{0});
        }

        if (state->completed_project_revision == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Project-header refresh omitted its completion revision"));
        GeneratedProjectHeaderFinalizer finalizer;
        {
            std::scoped_lock lock{generated_source_task_publisher_mutex_};
            finalizer = generated_project_header_finalizer_;
        }
        if (!finalizer)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Project-header manifest finalization is not registered for this backend session"));
        const auto finalized = finalizer(state->completed_project_revision);
        if (!finalized) {
            span.fail(finalized.error(), "finalize_project_header_manifests");
            return std::unexpected(finalized.error());
        }
        generated_project_headers_failure_reported_.store(false, std::memory_order_release);
        generated_project_headers_published_.store(true, std::memory_order_release);
        span.attribute("recode.task_queue.project_headers.file_count",
                       static_cast<std::int64_t>(state->completed_files));
        span.result("completed");
        return task_queue::TaskHandlerResult{"project_headers_complete", false};
    }

    /// Runs one unified impact scope: discover and finish function artifacts, then regenerate its unique files.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_source_refresh_impact_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.source_refresh", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        constexpr std::uint32_t page_limit{500U};
        // Large child pages can take minutes. Avoid repeatedly reclaiming and querying the same page while it runs;
        // a one-second retry bounds completion-detection lag without adding meaningful wall time to the batch.
        constexpr auto child_task_poll_interval{std::chrono::milliseconds{1'000}};
        constexpr std::size_t layout_batch_size = core::contracts::maximum_function_snapshot_identity_batch_size;
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Source-refresh coordinator stopped before its next page"));
        auto parsed = project_session_detail::parse_source_refresh_impact_task(task.payload_json);
        if (!parsed || task.task_kind != "source_refresh" ||
            !project_session_detail::source_refresh_impact_parameters_match(task.parameters_json,
                                                                            task.input_fingerprint) ||
            task.function_identity.size() != 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Source-refresh impact task received an unsupported payload"));
        if (!task_queue_ || !dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Source-refresh providers are unavailable"));
        if (task.current_run_id != 0 && task.current_run_id != task.active_run_id)
            return task_queue::TaskHandlerResult{"superseded", false};

        auto state = std::move(*parsed);
        if (state.project_revision == 0U)
            state.project_revision = task.requested_revision;
        if (state.worklist_run_id == 0U)
            state.worklist_run_id = task.active_run_id;
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "No immutable project query is available for source refresh"));
        const auto current_revision = query->current_revision().value;
        if (current_revision < state.project_revision)
            return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{500});
        if (current_revision != state.project_revision) {
            const bool source_only_file_refresh = state.keys.empty() && state.direct_function_seeds.empty() &&
                                                  state.include_file_seeds.empty() &&
                                                  !state.source_file_seeds.empty();
            const bool direct_function_only_refresh = state.keys.empty() && !state.direct_function_seeds.empty() &&
                                                      state.include_file_seeds.empty() &&
                                                      state.source_file_seeds.empty();
            if (source_only_file_refresh || direct_function_only_refresh) {
                // Explicit seeds define this refresh. Publication can advance the project revision itself;
                // preserve the selected identities and let each child resolve its current inputs.
                state.project_revision = current_revision;
                span.attribute("recode.source_refresh.impact.explicit_work_preserved_on_revision_advance", true);
                span.attribute("recode.source_refresh.impact.explicit_work_kind",
                               source_only_file_refresh ? "source_files" : "direct_functions");
            } else {
                if (const auto cleared =
                        dependency_index_->clear_source_refresh_files(task.task_id, state.worklist_run_id);
                    !cleared)
                    return std::unexpected(cleared.error());
                state.project_revision = current_revision;
                state.worklist_run_id = task.active_run_id;
                state.function_discovery_cursor.clear();
                state.function_work_cursor.clear();
                state.page_functions.clear();
                state.function_seeds_staged = false;
                state.function_discovery_complete = state.keys.empty();
                state.functions_complete = false;
                state.function_page_enqueued = false;
                state.discovered_functions = 0U;
                state.completed_functions = 0U;
                state.function_error_count = 0U;
                state.function_coverage_incomplete = false;
                state.entity_file_cursor = {};
                state.include_file_cursor = {};
                state.pending_file_cursor = {};
                state.file_work_cursor = {};
                state.page_source_files.clear();
                state.page_masm_section_resource_keys.clear();
                state.source_file_seeds_staged = false;
                state.source_file_seeds_enqueued = false;
                state.entity_file_discovery_complete = state.keys.empty();
                state.include_file_discovery_complete = state.include_file_seeds.empty();
                state.pending_file_discovery_started = false;
                state.pending_file_discovery_complete = false;
                state.source_files_complete = state.masm_only;
                state.masm_companions_complete = false;
                state.source_file_page_enqueued = false;
                state.discovered_source_files = 0U;
                state.completed_source_files = 0U;
                state.source_file_error_count = 0U;
                state.source_file_coverage_incomplete = false;
                return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{0});
            }
        }

        // Publish explicit entity files as soon as their mutation is committed. These files do not
        // require the project-wide dependency backfill; waiting for it here delayed simple type/global
        // renames even when their selected headers were already known.
        if (!state.masm_only && source_regeneration_enabled() && !state.source_file_seeds.empty() &&
            state.direct_function_seeds.empty() && !state.source_file_seeds_enqueued) {
            const auto cache_generation =
                (state.restart_existing_tasks || state.options.force_native_decompilation)
                    ? state.worklist_run_id
                    : 0U;
            // Explicit source seeds still run promptly, but their MASM companions belong to the coordinator's
            // second, bounded MASM phase. Rendering companions inline here both races source dependencies and lets
            // a burst of source workers pin more listing-cache scopes than the dedicated companion lane permits.
            const bool defer_masm_companions = masm_companion_regeneration_enabled() &&
                                               state.regenerate_masm_companions;
            const bool enqueue_masm_after_source = defer_masm_companions && state.parallel_masm_companions;
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(state.source_file_seeds.size());
            for (const auto& identity : state.source_file_seeds)
                requests.push_back(project_session_detail::make_regenerate_source_file_task_request(
                    {identity, 0U, project_session_detail::estimate_source_file_work_units(
                                    identity, config_.directory.parent_path().parent_path() / "recode"),
                     defer_masm_companions},
                    state.project_revision, state.priority, std::nullopt, state.options.source_overlay_revision, true,
                    cache_generation, state.worklist_run_id, enqueue_masm_after_source));
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            state.source_file_seeds_enqueued = true;
            if (task_dispatcher_)
                task_dispatcher_->wake();
            span.attribute("recode.source_refresh.seed_source_file_count",
                           static_cast<std::int64_t>(enqueued->size()));
            return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{0});
        }

        if (!state.keys.empty() && !state.function_discovery_complete) {
            const auto backfill = dependency_index_->backfill_progress();
            if (!backfill)
                return std::unexpected(backfill.error());
            if (!backfill->has_value() ||
                backfill->value().extractor_version < project_session_detail::dependency_extractor_version ||
                !backfill->value().enumeration_complete || backfill->value().project_revision != current_revision)
                return yield_source_refresh_impact_task(task, state, std::chrono::seconds{5});
        }
        if (!state.function_seeds_staged) {
            if (const auto staged = dependency_index_->stage_source_refresh_functions(
                    task.task_id, state.worklist_run_id, state.direct_function_seeds);
                !staged)
                return std::unexpected(staged.error());
            state.function_seeds_staged = true;
            state.discovered_functions += state.direct_function_seeds.size();
            if (state.keys.empty())
                state.function_discovery_complete = true;
        }
        if (!state.function_discovery_complete) {
            const auto page = dependency_index_->query_dependents(state.keys, state.function_discovery_cursor,
                                                                   page_limit);
            if (!page)
                return std::unexpected(page.error());
            state.function_coverage_incomplete = state.function_coverage_incomplete ||
                                                 page->coverage != decompilation_index::DependencyCoverage::complete;
            if (page->indexed_revision > current_revision)
                return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                         "Function dependency index is newer than the project view"));
            if (page->function_identities.empty()) {
                state.function_discovery_complete = true;
            } else {
                if (const auto staged = dependency_index_->stage_source_refresh_functions(
                        task.task_id, state.worklist_run_id, page->function_identities);
                    !staged)
                    return std::unexpected(staged.error());
                state.function_discovery_cursor = page->function_identities.back();
                state.function_discovery_complete = !page->next_cursor.has_value();
                state.discovered_functions += page->function_identities.size();
                return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{0});
            }
        }

        if (!state.functions_complete) {
            if (state.page_functions.empty()) {
                const auto page = dependency_index_->query_source_refresh_functions(
                    task.task_id, state.worklist_run_id, state.function_work_cursor, page_limit);
                if (!page)
                    return std::unexpected(page.error());
                if (page->first.empty()) {
                    state.functions_complete = true;
                } else {
                    state.page_functions = std::move(page->first);
                    state.function_page_enqueued = false;
                }
            }
            if (!state.functions_complete && !state.function_page_enqueued) {
                if (source_regeneration_enabled()) {
                    GeneratedSourceFunctionInvalidator invalidator;
                    {
                        std::scoped_lock lock{generated_source_task_publisher_mutex_};
                        invalidator = generated_source_function_invalidator_;
                    }
                    if (invalidator)
                        invalidator(state.page_functions);
                }
                if (const auto marked = dependency_index_->mark_functions_pending(state.page_functions); !marked)
                    return std::unexpected(marked.error());
                GeneratedSourceFunctionLayoutPreparer layout_preparer;
                {
                    std::scoped_lock lock{generated_source_task_publisher_mutex_};
                    layout_preparer = generated_source_function_layout_preparer_;
                }
                if (layout_preparer) {
                    auto latest_query = projection_->pinned_snapshot();
                    if (!latest_query)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Project query is unavailable before impact function layout preparation"));
                    if (latest_query->current_revision().value != state.project_revision)
                        return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{0});
                    for (std::size_t offset{}; offset < state.page_functions.size(); offset += layout_batch_size) {
                        const auto count = std::min(layout_batch_size, state.page_functions.size() - offset);
                        const auto ids = std::span<const std::string>{state.page_functions}.subspan(offset, count);
                        const auto functions = latest_query->function_snapshots_by_identity(ids);
                        if (!functions)
                            return std::unexpected(functions.error());
                        if (functions->size() != ids.size())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::conflict,
                                "An impact function changed during bounded source layout preparation"));
                        const auto prepared = layout_preparer(*functions, latest_query->current_revision());
                        if (!prepared) {
                            if (prepared.error().code == core::DiagnosticCode::conflict)
                                return yield_source_refresh_impact_task(task, state,
                                                                       std::chrono::milliseconds{100});
                            return std::unexpected(prepared.error());
                        }
                        latest_query = projection_->pinned_snapshot();
                        if (!latest_query)
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_unavailable,
                                "Project query is unavailable after impact function layout preparation"));
                        if (prepared->value != state.project_revision ||
                            latest_query->current_revision().value != prepared->value) {
                            state.project_revision = latest_query->current_revision().value;
                            if (const auto cleared = dependency_index_->clear_source_refresh_files(
                                    task.task_id, state.worklist_run_id);
                                !cleared)
                                return std::unexpected(cleared.error());
                            state.function_discovery_cursor.clear();
                            state.function_work_cursor.clear();
                            state.page_functions.clear();
                            state.function_seeds_staged = false;
                            state.function_discovery_complete = state.keys.empty();
                            state.functions_complete = false;
                            state.function_page_enqueued = false;
                            state.discovered_functions = 0U;
                            state.completed_functions = 0U;
                            state.function_error_count = 0U;
                            state.function_coverage_incomplete = false;
                            state.entity_file_cursor = {};
                            state.include_file_cursor = {};
                            state.pending_file_cursor = {};
                            state.file_work_cursor = {};
                            state.page_source_files.clear();
                            state.page_masm_section_resource_keys.clear();
                            state.source_file_seeds_staged = false;
                            state.source_file_seeds_enqueued = false;
                            state.entity_file_discovery_complete = state.keys.empty();
                            state.include_file_discovery_complete = state.include_file_seeds.empty();
                            state.pending_file_discovery_started = false;
                            state.pending_file_discovery_complete = false;
                            state.source_files_complete = state.masm_only;
                            state.masm_companions_complete = false;
                            state.source_file_page_enqueued = false;
                            state.discovered_source_files = 0U;
                            state.completed_source_files = 0U;
                            state.source_file_error_count = 0U;
                            state.source_file_coverage_incomplete = false;
                            return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{0});
                        }
                    }
                }
                const auto function_query = projection_->pinned_snapshot();
                if (!function_query)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "Project query is unavailable while fingerprinting impact function work"));
                const auto task_names = project_session_detail::decompile_function_task_names(
                    *function_query, state.page_functions);
                const auto input_fingerprints = project_session_detail::decompile_function_input_fingerprints(
                    *function_query, state.page_functions);
                if (!input_fingerprints)
                    return std::unexpected(input_fingerprints.error());
                const auto source_line_counts = dependency_index_->decompilation_source_line_counts(state.page_functions);
                if (!source_line_counts)
                    return std::unexpected(source_line_counts.error());
                std::vector<task_queue::TaskRequest> requests;
                requests.reserve(state.page_functions.size());
                for (const auto& function_identity : state.page_functions) {
                    const auto name = task_names.find(function_identity);
                    requests.push_back(project_session_detail::make_decompile_function_task_request(
                        function_identity, state.project_revision, state.options, state.priority, std::nullopt,
                        state.restart_existing_tasks, {},
                        name == task_names.end() ? std::string{} : name->second,
                        project_session_detail::decompile_function_work_units(*source_line_counts,
                                                                              function_identity),
                        input_fingerprints->contains(function_identity)
                            ? input_fingerprints->at(function_identity)
                            : std::string{}));
                }
                const auto enqueued = task_queue_->enqueue_page(requests);
                if (!enqueued)
                    return std::unexpected(enqueued.error());
                state.function_page_enqueued = true;
                if (task_dispatcher_)
                    task_dispatcher_->wake();
                span.attribute("recode.source_refresh.impact.waiting_queue", "decompilation");
                span.attribute("recode.source_refresh.impact.child_page_size",
                               static_cast<std::int64_t>(state.page_functions.size()));
                span.attribute("recode.source_refresh.impact.child_poll_delay_ms",
                               static_cast<std::int64_t>(child_task_poll_interval.count()));
                return yield_source_refresh_impact_task(task, state, child_task_poll_interval);
            }
            if (!state.functions_complete && state.function_page_enqueued) {
                const auto counts = task_queue_->function_page_counts("decompilation", state.page_functions);
                if (!counts)
                    return std::unexpected(counts.error());
                if (counts->total() != state.page_functions.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Source-refresh coordinator lost one or more globally shared function tasks"));
                if (counts->active() != 0U) {
                    span.attribute("recode.source_refresh.impact.waiting_queue", "decompilation");
                    span.attribute("recode.source_refresh.impact.child_active_count",
                                   static_cast<std::int64_t>(counts->active()));
                    span.attribute("recode.source_refresh.impact.child_pending_count",
                                   static_cast<std::int64_t>(counts->pending));
                    span.attribute("recode.source_refresh.impact.child_running_count",
                                   static_cast<std::int64_t>(counts->running));
                    span.attribute("recode.source_refresh.impact.child_poll_delay_ms",
                                   static_cast<std::int64_t>(child_task_poll_interval.count()));
                    return yield_source_refresh_impact_task(task, state, child_task_poll_interval);
                }
                const auto errors = counts->failed + counts->cancelled + counts->superseded;
                state.completed_functions += counts->completed + errors;
                state.function_error_count += errors;
                if (const auto staged = stage_function_source_files(task.task_id, state.worklist_run_id,
                                                                    state.page_functions);
                    !staged)
                    return std::unexpected(staged.error());
                state.function_work_cursor = state.page_functions.back();
                state.page_functions.clear();
                state.function_page_enqueued = false;
                return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{0});
            }
        }
        span.attribute("recode.source_refresh.impact.discovered_functions",
                       static_cast<std::int64_t>(state.discovered_functions));
        span.attribute("recode.source_refresh.impact.completed_functions",
                       static_cast<std::int64_t>(state.completed_functions));
        span.attribute("recode.source_refresh.impact.function_errors",
                       static_cast<std::int64_t>(state.function_error_count));
        const auto result = execute_source_refresh_impact_files(task, state, stop, span);
        span.attribute("recode.source_refresh.impact.discovered_source_files",
                       static_cast<std::int64_t>(state.discovered_source_files));
        span.attribute("recode.source_refresh.impact.completed_source_files",
                       static_cast<std::int64_t>(state.completed_source_files));
        span.attribute("recode.source_refresh.impact.source_file_errors",
                       static_cast<std::int64_t>(state.source_file_error_count));
        span.attribute("recode.source_refresh.impact.regenerate_masm_companions", state.regenerate_masm_companions);
        span.attribute("recode.source_refresh.impact.parallel_masm_companions", state.parallel_masm_companions);
        span.attribute("recode.source_refresh.impact.source_files_complete", state.source_files_complete);
        span.attribute("recode.source_refresh.impact.masm_companions_complete", state.masm_companions_complete);
        if (!result) {
            span.fail(result.error(), "source_file_phase");
            return std::unexpected(result.error());
        }
        span.result(result->result_key);
        return *result;
    }

    /// Runs one bounded source-file regeneration through the source layer while retaining durable retry behavior.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_source_file_regeneration_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.regenerate_source_file", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        constexpr std::size_t maximum_identity_bytes{4096U};
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Source-file regeneration stopped before publication"));
        const auto parsed = project_session_detail::parse_regenerate_source_file_task(task.payload_json);
        if (!parsed || task.task_kind != "regenerate_source_file" ||
            task.function_identity != project_session_detail::source_file_task_resource_key(parsed->identity) ||
            parsed->identity.id.size() > maximum_identity_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Source-file regeneration received an unsupported task payload"));
        GeneratedSourceFileTaskPublisher publisher;
        {
            std::scoped_lock lock{generated_source_task_publisher_mutex_};
            publisher = generated_source_file_task_publisher_;
        }
        if (!publisher)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Generated-source file task publisher is not registered for this project",
                "Open the project through the backend source service before dispatching source-file work."));
        const auto legacy_source_cache_generation =
            project_session_detail::parse_source_file_cache_generation(task.parameters_json);
        if (!legacy_source_cache_generation)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "Source-file regeneration received an invalid source-cache generation"));
        const auto source_cache_generation = parsed->source_cache_generation_id != 0U
                                                 ? parsed->source_cache_generation_id
                                                 : *legacy_source_cache_generation;
        span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(parsed->identity.id.size()));
        span.attribute("recode.source.file.cache_generation_id",
                       static_cast<std::int64_t>(source_cache_generation));
        span.attribute("recode.source.masm.enqueue_after_source",
                       parsed->enqueue_masm_companion_after_source);
        span.attribute("recode.source.masm.defer_companion_dependency_refresh",
                       parsed->defer_companion_dependency_refresh);
        const auto output = publisher(parsed->identity, task.requested_revision, task.input_fingerprint,
                                      source_cache_generation, parsed->defer_masm_companion, stop);
        if (!output) {
            span.fail(output.error(), "source_file_publication");
            return std::unexpected(output.error());
        }
        if (parsed->enqueue_masm_companion_after_source) {
            // Linkage rows are committed with this exact C++ source generation. Dispatch its independent MASM task
            // now so it can run while other source-file tasks are still rendering, rather than after their cohort.
            if (!masm_companion_dispatcher_)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "MASM companion scheduling is enabled but its task dispatcher is unavailable"));
            const auto estimated_work_units = project_session_detail::estimate_source_file_work_units(
                parsed->identity, config_.directory.parent_path().parent_path() / "recode");
            const auto companion_request = project_session_detail::make_regenerate_masm_companion_task_request(
                {parsed->identity, estimated_work_units, parsed->defer_companion_dependency_refresh}, task.requested_revision,
                parsed->companion_priority,
                parsed->companion_source_overlay_revision, parsed->companion_restart_if_terminal,
                parsed->companion_forced_generation_id);
            const auto enqueued = task_queue_->enqueue_page(std::span{&companion_request, 1U});
            if (!enqueued) {
                span.fail(enqueued.error(), "masm_companion_scheduling");
                return std::unexpected(enqueued.error());
            }
            span.attribute("recode.source.masm.child_task_count", static_cast<std::int64_t>(enqueued->size()));
            masm_companion_dispatcher_->enable_dispatch();
            masm_companion_dispatcher_->wake();
        }
        span.result("published");
        return task_queue::TaskHandlerResult{"source_file_regenerated", false};
    }

    /// Runs one bounded post-publication MASM companion generation through the source-layer callback.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_masm_companion_regeneration_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.regenerate_masm_companion", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        constexpr std::size_t maximum_identity_bytes{4096U};
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "MASM companion task stopped before publication"));
        const auto parsed = project_session_detail::parse_regenerate_masm_companion_task(task.payload_json);
        if (!parsed || task.queue_name != "masm_companion_generation" ||
            task.task_kind != "regenerate_masm_companion" ||
            task.function_identity != project_session_detail::source_file_task_resource_key(parsed->identity) ||
            parsed->identity.id.size() > maximum_identity_bytes)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM companion task received an unsupported payload"));
        GeneratedMasmCompanionTaskPublisher publisher;
        {
            std::scoped_lock lock{generated_source_task_publisher_mutex_};
            publisher = generated_masm_companion_task_publisher_;
        }
        if (!publisher)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Generated MASM companion publisher is not registered for this project",
                "Open the project through the backend source service before dispatching MASM companion work."));
        span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(parsed->identity.id.size()));
        span.attribute("recode.source.masm.source_dependencies_refresh_requested",
                       parsed->source_dependencies_refresh_requested);
        const auto output = publisher(parsed->identity, task.requested_revision, task.input_fingerprint,
                                      parsed->source_dependencies_refresh_requested, stop);
        if (!output) {
            span.fail(output.error(), "masm_companion_publication");
            return std::unexpected(output.error());
        }
        if (!*output) {
            constexpr auto dependency_retry_delay = std::chrono::seconds{2};
            auto next_payload = *parsed;
            next_payload.source_dependencies_refresh_requested = true;
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner,
                project_session_detail::serialize_regenerate_masm_companion_task(next_payload),
                task.progress_completed, task.progress_total, dependency_retry_delay);
            if (!yielded) {
                span.fail(yielded.error(), "yield_for_referenced_source_materialization");
                return std::unexpected(yielded.error());
            }
            span.attribute("recode.source.masm.dependency_retry_delay_ms",
                           std::chrono::duration_cast<std::chrono::milliseconds>(dependency_retry_delay).count());
            span.result("yielded_for_referenced_source_materialization");
            return task_queue::TaskHandlerResult{"waiting_for_referenced_source_materialization", true, true};
        }
        span.result("published");
        return task_queue::TaskHandlerResult{"masm_companion_regenerated", false};
    }

    /// Publishes one selected data-like section through the registered streamed source-layer callback.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_masm_data_section_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.masm_data_section", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "MASM data-section generation stopped before capture"));
        const bool part_task = task.task_kind == "regenerate_masm_data_section_part";
        if (task.queue_name != "masm_generation" ||
            (!part_task && task.task_kind != "regenerate_masm_data_section"))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM generation queue received an unsupported data-section task"));
        const auto parsed = project_session_detail::parse_regenerate_masm_data_section_task(task.payload_json);
        const auto section_identity = parsed ? project_session_detail::masm_data_section_task_resource_key(
                                                   parsed->region.id.value())
                                             : std::string{};
        std::string expected_identity = section_identity;
        if (parsed && parsed->part_index != 0U)
            expected_identity = section_identity + "-plan-" + parsed->plan_id + "-part-" +
                                std::format("{:05}", parsed->part_index);
        if (!parsed || part_task != (parsed->part_index != 0U) || task.function_identity != expected_identity ||
            task.parameters_json != task.function_identity)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM section task has an invalid identity or payload"));
        GeneratedMasmDataSectionTaskPublisher publisher;
        {
            std::scoped_lock lock{generated_source_task_publisher_mutex_};
            publisher = generated_masm_data_section_task_publisher_;
        }
        if (!publisher)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM data-section publisher is not registered"));
        const auto live_query = projection_ ? projection_->pinned_snapshot() : nullptr;
        if (!live_query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM section task cannot pin the current project snapshot"));
        const auto current_region = live_query->memory_region_at(parsed->region.range.start);
        if (!current_region)
            return std::unexpected(current_region.error());
        if (!current_region->has_value() || current_region->value().id != parsed->region.id ||
            !project_session_detail::is_masm_data_like_region(current_region->value())) {
            span.result("section_removed_or_no_longer_data_like");
            return task_queue::TaskHandlerResult{"masm_data_section_superseded", false};
        }
        if (current_region->value().range != parsed->region.range ||
            current_region->value().content_object_id != parsed->region.content_object_id)
            return task_queue::TaskHandlerResult{"masm_data_section_superseded", false};
        // Revalidate the adjoining parent after a revision change without walking the region catalog in this task.
        if (!(**current_region).file_backed) {
            const auto start = (**current_region).range.start;
            if (start.offset == 0U)
                return task_queue::TaskHandlerResult{"masm_data_section_superseded", false};
            const auto parent = live_query->memory_region_at({start.space, start.offset - 1U});
            if (!parent)
                return std::unexpected(parent.error());
            if (!*parent || !project_session_detail::is_masm_data_region_tail(**current_region, **parent))
                return task_queue::TaskHandlerResult{"masm_data_section_superseded", false};
        }
        const auto live_revision = live_query->current_revision().value;
        if (parsed->planned_revision != 0U && parsed->planned_revision != live_revision) {
            auto fresh = project_session_detail::RegenerateMasmDataSectionTask{
                current_region->value(), parsed->artifact_name, parsed->source_overlay_revision};
            fresh.requested_part_indices = parsed->requested_part_indices;
            fresh.regeneration_generation = parsed->regeneration_generation;
            const auto request = project_session_detail::make_regenerate_masm_data_section_task_request(
                fresh, live_revision);
            const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
            if (!enqueued)
                return std::unexpected(enqueued.error());
            return task_queue::TaskHandlerResult{"masm_data_section_plan_superseded", false};
        }
        const auto current_task = project_session_detail::RegenerateMasmDataSectionTask{
            current_region->value(), parsed->artifact_name, parsed->source_overlay_revision, parsed->part_range,
            parsed->part_index, parsed->part_count, parsed->planned_revision, parsed->plan_id,
            parsed->requested_part_indices, parsed->planned_part_indices, parsed->finalize_chain,
            parsed->regeneration_generation};
        const auto current_request = project_session_detail::make_regenerate_masm_data_section_task_request(
            current_task, live_query->current_revision().value, part_task ? task.parent_task_id : std::nullopt);

        const auto make_plan_publication_gate = [this](
            std::int64_t coordinator_task_id, std::string expected_plan_id, std::uint32_t expected_part_count,
            std::uint64_t expected_revision, std::uint64_t expected_overlay_revision,
            std::optional<std::uint32_t> expected_part_index, std::int64_t expected_active_run_id) {
            return GeneratedMasmDataSectionPublicationGate{
                [this, coordinator_task_id, expected_plan_id = std::move(expected_plan_id), expected_part_count,
                 expected_revision, expected_overlay_revision, expected_part_index,
                 expected_active_run_id]() -> core::Result<bool> {
                    const auto coordinator = task_queue_->read_task(coordinator_task_id);
                    if (!coordinator)
                        return std::unexpected(coordinator.error());
                    if (coordinator->queue_name != "masm_generation" ||
                        coordinator->task_kind != "regenerate_masm_data_section" ||
                        coordinator->current_run_id == 0 ||
                        (expected_active_run_id != 0 &&
                         (coordinator->current_run_id != expected_active_run_id ||
                          coordinator->active_run_id != expected_active_run_id)))
                        return false;
                    const auto active_plan = project_session_detail::parse_regenerate_masm_data_section_task(
                        coordinator->payload_json);
                    if (!active_plan || active_plan->plan_id != expected_plan_id ||
                        active_plan->part_count != expected_part_count ||
                        active_plan->planned_revision != expected_revision ||
                        active_plan->source_overlay_revision != expected_overlay_revision)
                        return false;
                    return !expected_part_index ||
                           std::ranges::find(active_plan->planned_part_indices, *expected_part_index) !=
                               active_plan->planned_part_indices.end();
                }};
        };

        if (part_task) {
            if (!task.parent_task_id) {
                span.result("part_task_missing_coordinator");
                return task_queue::TaskHandlerResult{"masm_data_section_part_superseded", false};
            }
            const auto publication_gate = make_plan_publication_gate(
                *task.parent_task_id, parsed->plan_id, parsed->part_count, parsed->planned_revision,
                parsed->source_overlay_revision, parsed->part_index, 0);
            const auto current_plan = publication_gate();
            if (!current_plan) {
                span.fail(current_plan.error(), "validate_masm_section_part_plan");
                return std::unexpected(current_plan.error());
            }
            if (!*current_plan) {
                span.result("part_plan_superseded_before_capture");
                return task_queue::TaskHandlerResult{"masm_data_section_part_superseded", false};
            }
            const auto part_published = publisher(
                current_region->value(), parsed->artifact_name, live_query->current_revision().value,
                current_request.input_fingerprint, parsed->part_index, parsed->part_count, parsed->part_range,
                publication_gate, stop);
            if (!part_published) {
                span.fail(part_published.error(), "masm_data_section_part_publication");
                return std::unexpected(part_published.error());
            }
            span.attribute("recode.source.masm.section.part_index", static_cast<std::int64_t>(parsed->part_index));
            span.attribute("recode.source.masm.section.part_count", static_cast<std::int64_t>(parsed->part_count));
            span.result("part_published");
            return task_queue::TaskHandlerResult{"masm_data_section_part_regenerated", false};
        }

        if (parsed->part_count == 0U) {
            const auto plan = publisher(current_region->value(), parsed->artifact_name,
                                        live_query->current_revision().value, current_request.input_fingerprint,
                                        0U, 0U, std::nullopt, {}, stop);
            if (!plan) {
                span.fail(plan.error(), "plan_masm_data_section_chunks");
                return std::unexpected(plan.error());
            }
            const auto section_size = current_region->value().range.end.offset -
                                      current_region->value().range.start.offset + 1U;
            if (plan->empty() || plan->size() > 16'384U || plan->front().first != 0U ||
                plan->back().second != section_size)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "MASM chunk planner returned an incomplete section plan"));
            std::uint64_t cursor{};
            for (const auto& range : *plan) {
                if (range.first != cursor || range.first >= range.second || range.second > section_size)
                    return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                             "MASM chunk planner returned non-contiguous ranges"));
                cursor = range.second;
            }

            std::set<std::uint32_t> selected_part_indices;
            bool rebuild_all_parts{parsed->requested_part_indices.empty()};
            if (!parsed->requested_part_indices.empty()) {
                // A moved boundary can shift every later 4 KiB cut, not only the immediately adjacent part.
                // Read the bounded owner inventory through the source-state owner/part index and compare the
                // complete previous plan so every changed range is regenerated before the part set is current.
                const auto old_records = dependency_index_->source_file_records_for_artifact_owner_after_part(
                    current_region->value().id.value(), 0U);
                if (!old_records)
                    return std::unexpected(old_records.error());
                if (old_records->size() != plan->size())
                    rebuild_all_parts = true;
                std::map<std::uint32_t, core::SourceFileArtifactMetadata> previous_parts;
                std::uint64_t previous_range_end{};
                for (const auto& record : *old_records) {
                    const auto& metadata = record.artifact_metadata;
                    if (!metadata || metadata->kind != "masm_data_section_part" ||
                        metadata->owner_id != current_region->value().id.value() ||
                        metadata->artifact_name != parsed->artifact_name ||
                        metadata->address_space != current_region->value().range.start.space.name() ||
                        metadata->owner_start_offset != current_region->value().range.start.offset ||
                        metadata->part_index != previous_parts.size() + 1U || metadata->part_count != plan->size() ||
                        metadata->range_begin_offset != previous_range_end ||
                        metadata->range_end_offset <= metadata->range_begin_offset ||
                        metadata->range_end_offset > section_size) {
                        rebuild_all_parts = true;
                        continue;
                    }
                    const auto expected_identity = project_session_detail::masm_data_section_part_source_identity(
                        current_region->value().id.value(), metadata->part_index);
                    if (expected_identity.id != record.identity.id ||
                        record.relative_path != project_session_detail::masm_data_section_part_relative_path(
                                                    metadata->artifact_name, metadata->part_index) ||
                        !previous_parts.emplace(metadata->part_index, *metadata).second) {
                        rebuild_all_parts = true;
                        continue;
                    }
                    previous_range_end = metadata->range_end_offset;
                }
                if (previous_range_end != section_size)
                    rebuild_all_parts = true;
                for (const auto part_index : parsed->requested_part_indices) {
                    if (part_index > plan->size()) {
                        rebuild_all_parts = true;
                        continue;
                    }
                    selected_part_indices.emplace(part_index);
                }
                for (std::uint32_t part_index{1U}; part_index <= plan->size(); ++part_index) {
                    const auto previous = previous_parts.find(part_index);
                    if (previous == previous_parts.end()) {
                        rebuild_all_parts = true;
                        continue;
                    }
                    const auto& current_range = (*plan)[part_index - 1U];
                    if (current_range.first != previous->second.range_begin_offset ||
                        current_range.second != previous->second.range_end_offset)
                        selected_part_indices.emplace(part_index);
                }
            }
            if (rebuild_all_parts) {
                selected_part_indices.clear();
                for (std::uint32_t part_index{1U}; part_index <= plan->size(); ++part_index)
                    selected_part_indices.emplace(part_index);
            }
            if (selected_part_indices.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "MASM part refresh selected no current output parts"));

            auto plan_identity_material = "masm-data-section-plan-v1;" + current_request.input_fingerprint + ";" +
                                         std::to_string(live_revision) + ";";
            for (const auto& range : *plan)
                plan_identity_material += std::to_string(range.first) + "-" + std::to_string(range.second) + ";";
            const auto plan_id = core::sha256_digest_hex(plan_identity_material);

            auto waiting = current_task;
            waiting.part_count = static_cast<std::uint32_t>(plan->size());
            waiting.planned_revision = live_revision;
            waiting.plan_id = plan_id;
            waiting.planned_part_indices.assign(selected_part_indices.begin(), selected_part_indices.end());
            waiting.finalize_chain = rebuild_all_parts;
            const auto planned_payload = project_session_detail::serialize_regenerate_masm_data_section_task(waiting);
            const auto persisted_plan = task_queue_->update_running_task_payload(
                task.task_id, task.active_run_id, task.lease_owner, planned_payload);
            if (!persisted_plan) {
                if (persisted_plan.error().code == core::DiagnosticCode::conflict) {
                    span.result("plan_superseded_before_part_admission");
                    return task_queue::TaskHandlerResult{"masm_data_section_plan_superseded", false};
                }
                span.fail(persisted_plan.error(), "persist_masm_section_plan");
                return std::unexpected(persisted_plan.error());
            }

            constexpr std::size_t enqueue_page_size{128U};
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(enqueue_page_size);
            for (const auto part_index : selected_part_indices) {
                const auto& range = (*plan)[part_index - 1U];
                auto child = current_task;
                child.part_range = range;
                child.part_index = part_index;
                child.part_count = static_cast<std::uint32_t>(plan->size());
                child.planned_revision = live_revision;
                child.plan_id = plan_id;
                child.requested_part_indices.clear();
                child.planned_part_indices.clear();
                child.finalize_chain = false;
                requests.push_back(project_session_detail::make_regenerate_masm_data_section_task_request(
                    child, live_query->current_revision().value, task.task_id));
                if (requests.size() < enqueue_page_size)
                    continue;
                const auto enqueued = task_queue_->enqueue_page(requests);
                if (!enqueued) {
                    span.fail(enqueued.error(), "enqueue_masm_data_section_parts");
                    return std::unexpected(enqueued.error());
                }
                requests.clear();
            }
            if (!requests.empty()) {
                const auto enqueued = task_queue_->enqueue_page(requests);
                if (!enqueued) {
                    span.fail(enqueued.error(), "enqueue_masm_data_section_parts");
                    return std::unexpected(enqueued.error());
                }
            }
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner, planned_payload, 0U,
                static_cast<std::uint64_t>(selected_part_indices.size()), std::chrono::milliseconds{250});
            if (!yielded) {
                span.fail(yielded.error(), "yield_masm_data_section_coordinator");
                return std::unexpected(yielded.error());
            }
            span.attribute("recode.source.masm.section.part_count", static_cast<std::int64_t>(plan->size()));
            span.attribute("recode.source.masm.section.selected_part_count",
                           static_cast<std::int64_t>(selected_part_indices.size()));
            span.attribute("recode.source.masm.section.full_rebuild", rebuild_all_parts);
            span.result(rebuild_all_parts ? "all_parts_queued" : "affected_parts_queued");
            return task_queue::TaskHandlerResult{rebuild_all_parts ? "masm_data_section_parts_queued"
                                                                   : "masm_data_section_affected_parts_queued",
                                                 true, true};
        }

        std::vector<std::string> child_resource_keys;
        child_resource_keys.reserve(parsed->planned_part_indices.size());
        for (const auto part_index : parsed->planned_part_indices)
            child_resource_keys.push_back(section_identity + "-plan-" + parsed->plan_id + "-part-" +
                                          std::format("{:05}", part_index));
        const auto child_counts = task_queue_->task_page_counts(
            "masm_generation", "regenerate_masm_data_section_part", child_resource_keys);
        if (!child_counts)
            return std::unexpected(child_counts.error());
        if (child_counts->total() != parsed->planned_part_indices.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "MASM section coordinator lost one or more selected part tasks"));
        if (child_counts->active() != 0U) {
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner, task.payload_json,
                child_counts->completed, parsed->planned_part_indices.size(), std::chrono::milliseconds{250});
            if (!yielded)
                return std::unexpected(yielded.error());
            return task_queue::TaskHandlerResult{"waiting_for_masm_data_section_parts", true, true};
        }
        if (child_counts->cancelled != 0U || child_counts->superseded != 0U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "One or more MASM data-section part tasks were cancelled or superseded before chain cleanup"));
        if (child_counts->failed != 0U) {
            bool committed_complete_part_set = parsed->finalize_chain &&
                                               parsed->planned_part_indices.size() == parsed->part_count;
            std::string part_set_validation_failure;
            if (!parsed->finalize_chain)
                part_set_validation_failure = "chain cleanup was not requested";
            else if (parsed->planned_part_indices.size() != parsed->part_count)
                part_set_validation_failure = "planned part count does not match the section part count";
            std::vector<core::SourceFileIdentity> expected_part_identities;
            expected_part_identities.reserve(parsed->planned_part_indices.size());
            for (std::size_t offset{}; offset < parsed->planned_part_indices.size(); ++offset) {
                const auto part_index = parsed->planned_part_indices[offset];
                if (part_index != offset + 1U) {
                    committed_complete_part_set = false;
                    if (part_set_validation_failure.empty())
                        part_set_validation_failure = "planned part indices are not contiguous from one";
                }
                expected_part_identities.push_back(project_session_detail::masm_data_section_part_source_identity(
                    current_region->value().id.value(), part_index));
            }
            const auto section_size = current_region->value().range.end.offset -
                                      current_region->value().range.start.offset + 1U;
            std::uint64_t verified_range_end{};
            constexpr std::size_t source_record_batch_size{500U};
            for (std::size_t offset{}; committed_complete_part_set &&
                                       offset < expected_part_identities.size();
                 offset += source_record_batch_size) {
                const auto count = std::min(source_record_batch_size, expected_part_identities.size() - offset);
                const auto records = dependency_index_->source_file_records_if_present(
                    std::span<const core::SourceFileIdentity>{expected_part_identities.data() + offset, count});
                if (!records)
                    return std::unexpected(records.error());
                if (records->size() != count) {
                    committed_complete_part_set = false;
                    if (part_set_validation_failure.empty())
                        part_set_validation_failure = "one or more source-file snapshots are missing";
                    break;
                }
                std::map<std::string, const decompilation_index::SourceFileIndexRecord*, std::less<>> records_by_id;
                for (const auto& record : *records)
                    if (!records_by_id.emplace(record.identity.id, std::addressof(record)).second) {
                        committed_complete_part_set = false;
                        if (part_set_validation_failure.empty())
                            part_set_validation_failure = "source-file snapshot identities are duplicated";
                    }
                for (std::size_t record_offset{}; committed_complete_part_set && record_offset < count;
                     ++record_offset) {
                    const auto identity_offset = offset + record_offset;
                    const auto part_index = parsed->planned_part_indices[identity_offset];
                    const auto found = records_by_id.find(expected_part_identities[identity_offset].id);
                    if (found == records_by_id.end()) {
                        committed_complete_part_set = false;
                        if (part_set_validation_failure.empty())
                            part_set_validation_failure = "a planned section-part identity is absent";
                        break;
                    }
                    const auto& record = *found->second;
                    const auto& metadata = record.artifact_metadata;
                    if (record.pending || record.content_digest.empty() ||
                        record.relative_path != project_session_detail::masm_data_section_part_relative_path(
                                                    parsed->artifact_name, part_index) ||
                        !metadata ||
                        metadata->kind != "masm_data_section_part" ||
                        metadata->owner_id != current_region->value().id.value() ||
                        metadata->artifact_name != parsed->artifact_name ||
                        metadata->address_space != current_region->value().range.start.space.name() ||
                        metadata->owner_start_offset != current_region->value().range.start.offset ||
                        metadata->part_index != part_index || metadata->part_count != parsed->part_count ||
                        metadata->range_begin_offset != verified_range_end ||
                        metadata->range_end_offset <= verified_range_end ||
                        metadata->range_end_offset > section_size) {
                        committed_complete_part_set = false;
                        if (part_set_validation_failure.empty())
                            part_set_validation_failure = "a committed source snapshot has stale or non-contiguous metadata";
                        break;
                    }
                    verified_range_end = metadata->range_end_offset;
                }
            }
            if (verified_range_end != section_size) {
                committed_complete_part_set = false;
                if (part_set_validation_failure.empty())
                    part_set_validation_failure = "committed section parts do not cover the full region extent";
            }
            if (committed_complete_part_set) {
                const auto publication_gate = make_plan_publication_gate(
                    task.task_id, parsed->plan_id, parsed->part_count, parsed->planned_revision,
                    parsed->source_overlay_revision, std::nullopt, task.active_run_id);
                const auto current_plan = publication_gate();
                if (!current_plan) {
                    span.fail(current_plan.error(), "validate_masm_section_chain_plan");
                    return std::unexpected(current_plan.error());
                }
                if (!*current_plan) {
                    span.result("chain_plan_superseded_before_cleanup");
                    return task_queue::TaskHandlerResult{"masm_data_section_plan_superseded", false};
                }
                const auto finalized = publisher(
                    current_region->value(), parsed->artifact_name, live_query->current_revision().value,
                    current_request.input_fingerprint, 0U, parsed->part_count, std::nullopt, publication_gate, stop);
                if (!finalized)
                    return std::unexpected(finalized.error());
                span.attribute("recode.source.masm.section.chain_cleaned_with_part_diagnostics", true);
                span.result("chain_cleaned_with_part_diagnostics");
                return task_queue::TaskHandlerResult{"masm_data_section_chain_cleaned_with_part_diagnostics", false};
            }
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::generation_failed,
                "One or more MASM data-section part tasks failed before a complete indexed chain could be cleaned: " +
                    part_set_validation_failure + " (verified_end=" + std::to_string(verified_range_end) +
                    ", section_size=" + std::to_string(section_size) + ")"));
        }
        if (child_counts->completed != parsed->planned_part_indices.size()) {
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner, task.payload_json,
                child_counts->completed, parsed->planned_part_indices.size(), std::chrono::milliseconds{250});
            if (!yielded)
                return std::unexpected(yielded.error());
            return task_queue::TaskHandlerResult{"waiting_for_masm_data_section_parts", true, true};
        }

        if (parsed->finalize_chain) {
            const auto publication_gate = make_plan_publication_gate(
                task.task_id, parsed->plan_id, parsed->part_count, parsed->planned_revision,
                parsed->source_overlay_revision, std::nullopt, task.active_run_id);
            const auto current_plan = publication_gate();
            if (!current_plan) {
                span.fail(current_plan.error(), "validate_masm_section_chain_plan");
                return std::unexpected(current_plan.error());
            }
            if (!*current_plan) {
                span.result("chain_plan_superseded_before_cleanup");
                return task_queue::TaskHandlerResult{"masm_data_section_plan_superseded", false};
            }
            const auto finalized = publisher(current_region->value(), parsed->artifact_name,
                                             live_query->current_revision().value, current_request.input_fingerprint,
                                             0U, parsed->part_count, std::nullopt, publication_gate, stop);
            if (!finalized) {
                span.fail(finalized.error(), "clean_masm_data_section_chain");
                return std::unexpected(finalized.error());
            }
        }
        span.attribute("recode.task_queue.requested_revision", static_cast<std::int64_t>(task.requested_revision));
        span.attribute("recode.task_queue.materialized_revision",
                       static_cast<std::int64_t>(live_query->current_revision().value));
        span.attribute("recode.task_queue.section_name", parsed->artifact_name);
        span.attribute("recode.source.masm.section.part_count", static_cast<std::int64_t>(parsed->part_count));
        span.result(parsed->finalize_chain ? "chain_cleaned" : "affected_parts_published");
        return task_queue::TaskHandlerResult{parsed->finalize_chain ? "masm_data_section_regenerated"
                                                                    : "masm_data_section_affected_parts_regenerated",
                                             false};
    }

    /// Resolves the indexed incoming-reference sections for one renamed symbol off the mutation request path.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_masm_data_section_symbol_refresh_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.masm_data_section_symbol_refresh", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "MASM symbol dependency refresh stopped before lookup"));
        if (task.queue_name != "masm_generation" ||
            task.task_kind != "refresh_masm_data_sections_for_symbol")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM generation queue received an unsupported section dependency task"));
        const auto parsed = project_session_detail::parse_refresh_masm_data_sections_for_symbol_task(
            task.payload_json);
        if (!parsed || task.function_identity !=
                           project_session_detail::masm_data_section_symbol_task_resource_key(parsed->address) ||
            task.parameters_json != task.function_identity)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM symbol dependency task has an invalid identity or payload"));
        const auto query = projection_ ? projection_->pinned_snapshot() : nullptr;
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM symbol dependency task cannot pin the project snapshot"));
        const auto queued = enqueue_masm_data_sections_for_symbol_address(parsed->address,
                                                                           query->current_revision().value);
        if (!queued) {
            span.fail(queued.error(), "enqueue_affected_masm_sections");
            return std::unexpected(queued.error());
        }
        span.attribute("recode.source.masm.section.refresh_count", static_cast<std::int64_t>(*queued));
        span.result("affected_sections_queued");
        return task_queue::TaskHandlerResult{"masm_symbol_sections_queued", false};
    }

    /// Expands a coalesced inventory request into bounded per-section tasks off user-facing RPC paths.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_masm_data_section_inventory_refresh_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.masm_data_section_inventory_refresh", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        constexpr std::string_view identity{"masm-data-section-inventory"};
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "MASM section inventory refresh stopped before enumeration"));
        if (task.queue_name != "masm_generation" ||
            task.task_kind != "refresh_masm_data_section_inventory" || task.function_identity != identity ||
            task.parameters_json != identity)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM section inventory task has an invalid identity or payload"));
        constexpr std::string_view payload_prefix{"refresh-masm-data-section-inventory-v2;"};
        if (!task.payload_json.starts_with(payload_prefix))
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM section inventory task has an invalid payload version"));
        const auto payload = nlohmann::json::parse(std::string_view{task.payload_json}.substr(payload_prefix.size()),
                                                   nullptr, false);
        if (payload.is_discarded() || !payload.is_object() || !payload.contains("schemaVersion") ||
            !payload["schemaVersion"].is_number_integer() || payload["schemaVersion"].get<int>() != 2 ||
            !payload.contains("sourceOverlayRevision") || !payload["sourceOverlayRevision"].is_number_unsigned())
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "MASM section inventory task has an invalid overlay revision"));
        const auto query = projection_ ? projection_->pinned_snapshot() : nullptr;
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM section inventory task cannot pin the project snapshot"));
        const auto queued = enqueue_masm_data_section_generation(
            query->current_revision().value, payload["sourceOverlayRevision"].get<std::uint64_t>(),
            payload.value("regenerationGeneration", std::uint64_t{}), task.parent_task_id);
        if (!queued) {
            span.fail(queued.error(), "enqueue_masm_data_section_inventory");
            return std::unexpected(queued.error());
        }
        span.attribute("recode.source.masm.section.refresh_count", static_cast<std::int64_t>(*queued));
        span.result("section_tasks_queued");
        return task_queue::TaskHandlerResult{"masm_section_inventory_queued", false};
    }

    /// Runs one durable selected analyzer profile and reports terminal state only after its mutations are committed.
    /// @param task Queue record containing the analyzer selection/settings captured by analysis/start.
    /// @param stop Queue shutdown token bridged to the analyzer operation for cooperative cancellation.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_analysis_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        if (task.queue_name != "analysis")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Analysis lane received a task from another queue"));
        if (task.task_kind == "analysis_delta")
            return execute_automatic_analysis_task(task, stop);

        telemetry::Span span{"task_queue.analysis_run", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.task.run_id", task.active_run_id);
        if (task.task_kind != "analysis_run")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Analysis lane received an unsupported task kind"));
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Analyzer task stopped before execution"));

        AnalysisTaskOptionsDecoder options_decoder;
        AnalysisTaskProgressPublisher progress_publisher;
        AnalysisTaskCompletionHandler completion_handler;
        {
            std::scoped_lock callbacks_lock{analysis_task_callbacks_mutex_};
            options_decoder = analysis_task_options_decoder_;
            progress_publisher = analysis_task_progress_publisher_;
            completion_handler = analysis_task_completion_handler_;
        }
        if (!options_decoder || !progress_publisher)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Analyzer task callbacks are unavailable; keep the task queued until the backend is ready"));
        const auto options = options_decoder(task.payload_json);
        if (!options)
            return std::unexpected(options.error());

        const auto started = std::chrono::steady_clock::now();
        std::int64_t sequence{};
        std::optional<legacy::AnalysisProgressSnapshot> latest_progress;
        const auto publish = [&](legacy::AnalysisProgressSnapshot progress) {
            latest_progress = progress;
            ++sequence;
            const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                                     std::chrono::steady_clock::now() - started)
                                     .count();
            try {
                progress_publisher(task, *latest_progress, sequence, elapsed);
            } catch (const std::exception& error) {
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Analyzer progress delivery failed; continuing the durable task",
                               std::array{telemetry::Field{"recode.task.id", task.task_id},
                                          telemetry::Field{"recode.error.message", std::string{error.what()}.substr(0U, 256U)}});
            } catch (...) {
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Analyzer progress delivery failed; continuing the durable task",
                               std::array{telemetry::Field{"recode.task.id", task.task_id}});
            }
        };
        publish(legacy::AnalysisProgressSnapshot{.phase = legacy::AnalysisProgressPhase::preparing,
                                                 .stage = "analysis_task_started",
                                                 .message = "Analyzer task started"});

        constexpr auto active_analysis_wait = std::chrono::seconds{30};
        const auto active_analysis_deadline = std::chrono::steady_clock::now() + active_analysis_wait;
        std::size_t attempts{};
        std::size_t stale_revision_retries{};
        core::Result<AnalysisSummary> analyzed = std::unexpected(
            core::Error::make(core::DiagnosticCode::unknown, "Analyzer task did not start"));
        for (;;) {
            if (stop.stop_requested()) {
                analyzed = std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                             "Analyzer task was cancelled"));
                break;
            }
            ++attempts;
            analyzed = analyze_impl(*options, std::nullopt, true,
                                    [&](const legacy::AnalysisProgressSnapshot& progress) { publish(progress); }, stop);
            if (analyzed)
                break;
            const auto& message = analyzed.error().message;
            if (message.find("Another project analysis run is still active") != std::string::npos) {
                if (std::chrono::steady_clock::now() >= active_analysis_deadline)
                    break;
                publish(legacy::AnalysisProgressSnapshot{
                    .phase = legacy::AnalysisProgressPhase::preparing,
                    .stage = "waiting_for_active_analysis",
                    .message = "Waiting for the active project analysis to finish",
                });
                std::this_thread::sleep_for(std::chrono::milliseconds{25});
                continue;
            }
            if (stale_revision_retries < 2U && message.find("revision changed") != std::string::npos) {
                ++stale_revision_retries;
                continue;
            }
            break;
        }
        span.attribute("recode.task.attempt_count", static_cast<std::int64_t>(attempts));
        span.attribute("recode.analysis.stale_revision_retry_count", static_cast<std::int64_t>(stale_revision_retries));
        if (!analyzed) {
            auto failed = latest_progress.value_or(legacy::AnalysisProgressSnapshot{});
            failed.phase = legacy::AnalysisProgressPhase::failed;
            failed.stage = "analysis_task_failed";
            failed.message = analyzed.error().message.substr(0U, 512U);
            publish(std::move(failed));
            span.fail("Durable analyzer task failed");
            return std::unexpected(analyzed.error());
        }

        if (completion_handler) {
            try {
                completion_handler(task);
            } catch (const std::exception& error) {
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Post-analysis source refresh failed after analyzer facts were committed",
                               std::array{telemetry::Field{"recode.task.id", task.task_id},
                                          telemetry::Field{"recode.error.message", std::string{error.what()}.substr(0U, 256U)}});
            } catch (...) {
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Post-analysis source refresh failed after analyzer facts were committed",
                               std::array{telemetry::Field{"recode.task.id", task.task_id}});
            }
        }
        auto completed = latest_progress.value_or(legacy::AnalysisProgressSnapshot{});
        completed.phase = legacy::AnalysisProgressPhase::completed;
        completed.stage = "analysis_task_completed";
        completed.message = "Analysis results are committed";
        publish(std::move(completed));
        span.attribute("recode.project.revision", static_cast<std::int64_t>(analyzed->committed_revision.value));
        span.result("completed");
        return task_queue::TaskHandlerResult{"analysis-revision:" +
                                                 std::to_string(analyzed->committed_revision.value),
                                             false};
    }

    /// Runs one revision-pinned decompilation and keeps configured tasks leased through function-file publication.
    /// @param task Durable row whose function identity and generation were claimed by the queue.
    /// @param stop Cooperative dispatcher shutdown signal checked before and after the synchronous native call.
    /// @return Compact task result, including whether artifact/file publication already recorded terminal queue state.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_durable_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        if (task.task_kind == "source_refresh") {
            if (task.parameters_json == project_session_detail::serialize_decompile_all_parameters() ||
                task.parameters_json == project_session_detail::serialize_full_source_regeneration_parameters(false) ||
                task.parameters_json == project_session_detail::serialize_full_source_regeneration_parameters(true) ||
                task.parameters_json == project_session_detail::serialize_function_asm_regeneration_parameters())
                return execute_decompile_all_task(task, stop);
            if (task.parameters_json == project_session_detail::serialize_project_headers_parameters())
                return execute_project_headers_task(task, stop);
            if (project_session_detail::source_refresh_impact_parameters_match(task.parameters_json,
                                                                                task.input_fingerprint))
                return execute_source_refresh_impact_task(task, stop);
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Source-refresh coordinator has an unknown scope"));
        }
        if (task.task_kind == "regenerate_source_file")
            return execute_source_file_regeneration_task(task, stop);
        if (task.task_kind == "regenerate_masm_data_section")
            return execute_masm_data_section_task(task, stop);
        if (task.task_kind == "regenerate_masm_data_section_part")
            return execute_masm_data_section_task(task, stop);
        if (task.task_kind == "refresh_masm_data_sections_for_symbol")
            return execute_masm_data_section_symbol_refresh_task(task, stop);
        telemetry::Span span{"task_queue.decompile_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "decompiler"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.function.id", task.function_identity);
        const auto handler_started_at = std::chrono::steady_clock::now();
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Decompilation stopped before native work began"));
        const auto task_options = project_session_detail::parse_task_options(task.payload_json);
        if (task.task_kind != "decompile_function" || task.function_identity.empty() || !task_options)
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "The decompilation queue received an unsupported task payload"));
        if (!decompiler_ || !decoder_ || !dependency_index_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Decompiler runtime providers are unavailable",
                "Reopen the project after restoring its language and binary providers."));

        const auto query_snapshot = projection_->pinned_snapshot();
        if (!query_snapshot)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "No immutable project query is available for durable decompilation"));
        const auto selected = query_snapshot->function_by_identity(task.function_identity);
        if (!selected)
            return std::unexpected(selected.error());
        if (!selected->has_value() || selected->value().external) {
            if (const auto removed = dependency_index_->mark_function_removed(task.function_identity); !removed)
                return std::unexpected(removed.error());
            span.result("obsolete_function");
            return task_queue::TaskHandlerResult{"obsolete:function_unavailable", false};
        }

        core::contracts::DecompileRequest request;
        request.function = selected->value();
        request.read_revision = query_snapshot->current_revision();
        const auto request_memory = memory_read_handle_.load(std::memory_order_acquire);
        request.providers = core::contracts::ProviderContext{
            std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
            std::move(request_memory), query_snapshot, architecture_};
        request.providers.recover_existing_function_signature = config_.recover_existing_function_signature;
        request.providers.artifact_source_run_id_exclusive_ceiling =
            static_cast<std::uint64_t>(task_options->artifact_source_run_id_exclusive_ceiling);

        // Imported x86 seed functions can save only their first byte. Probe one instruction in executable memory
        // and extend only this request when the complete terminating instruction has unclaimed trailing bytes,
        // or when the existing adjacent-body recovery proves the combined range.
        bool first_instruction_exceeds_body{};
        if (architecture_ && (architecture_->pointer_size == 4U || architecture_->pointer_size == 8U) &&
            architecture_->language_id.starts_with("x86:") && request.providers.memory && request.providers.pcode &&
            selected->value().blocks.empty() && selected->value().instruction_starts.empty() &&
            selected->value().body.ranges().size() == 1U) {
            const auto& function_range = selected->value().body.ranges().front();
            const auto entry = selected->value().key.entry;
            if (function_range.start == entry && function_range.end == entry) {
                const auto memory_region = request.providers.memory->region_at(entry);
                const auto next_entry = entry.add(1U);
                if (memory_region && memory_region->permissions.executable && next_entry &&
                    memory_region->range.end.offset >= entry.offset &&
                    memory_region->range.end.offset - entry.offset < std::numeric_limits<std::uint64_t>::max()) {
                    const auto available = memory_region->range.end.offset - entry.offset + 1U;
                    const auto probe_size = static_cast<std::size_t>(std::min<std::uint64_t>(15U, available));
                    const auto probe = request.providers.memory->read(entry, probe_size);
                    if (probe && !probe->empty()) {
                        const bool is_64_bit = architecture_->pointer_size >= 8U;
                        const core::ProcessorContext processor_context{{
                            {"addrsize", is_64_bit ? 2U : 1U}, {"opsize", 1U}, {"rexprefix", 0U},
                            {"longMode", is_64_bit ? 1U : 0U}}};
                        const auto first_instruction = request.providers.pcode->decode(
                            core::contracts::DecodeRequest{entry, *probe, processor_context});
                        if (first_instruction && first_instruction->address == entry.offset &&
                            first_instruction->length > 1U && first_instruction->length <= probe->size()) {
                            first_instruction_exceeds_body = true;
                            if (first_instruction->flow.terminal && !first_instruction->flow.has_fallthrough) {
                                // At most 14 extra bytes can belong to this single x86 instruction. Check the
                                // indexed owners in one bounded query and refuse to overlap saved listing rows.
                                std::vector<core::Address> trailing_bytes;
                                for (std::size_t offset = 1U; offset < first_instruction->length; ++offset)
                                    trailing_bytes.push_back(core::Address{entry.space, entry.offset + offset});
                                const auto owners = query_snapshot->function_candidates_containing_batch(trailing_bytes);
                                core::AddressRangeSet trailing_range;
                                trailing_range.add(core::AddressRange{trailing_bytes.front(), trailing_bytes.back()});
                                if (owners && owners->empty() && query_snapshot->instructions_in(trailing_range).empty()) {
                                    request.function.body.add(core::AddressRange{entry, trailing_bytes.back()});
                                    request.function.instruction_starts = {entry.offset};
                                    first_instruction_exceeds_body = false;
                                    span.attribute("recode.decompiler.terminal_entry_instruction_recovered", true);
                                    span.attribute("recode.decompiler.terminal_entry_instruction_bytes",
                                                   static_cast<std::int64_t>(first_instruction->length));
                                }
                            }
                            const auto adjacent = query_snapshot->function_at(*next_entry);
                            const auto adjacent_region = request.providers.memory->region_at(*next_entry);
                            if (first_instruction_exceeds_body && adjacent &&
                                adjacent->key.entry == *next_entry && !adjacent->external &&
                                adjacent->blocks.empty() && adjacent->instruction_starts.empty() &&
                                adjacent->body.ranges().size() == 1U && adjacent_region &&
                                adjacent_region->permissions.executable && adjacent_region->id == memory_region->id) {
                                const auto& adjacent_range = adjacent->body.ranges().front();
                                const auto adjacent_range_size =
                                    adjacent_range.end.offset >= adjacent_range.start.offset &&
                                            adjacent_range.end.offset - adjacent_range.start.offset < 4096U
                                        ? adjacent_range.end.offset - adjacent_range.start.offset + 1U
                                        : 0U;
                                const auto combined_size =
                                    adjacent_range.end.offset >= entry.offset &&
                                            adjacent_range.end.offset - entry.offset < 4097U
                                        ? adjacent_range.end.offset - entry.offset + 1U
                                        : 0U;
                                if (adjacent_range.start == *next_entry && adjacent_range_size > 0U &&
                                    adjacent_range_size <= 4096U && combined_size >= first_instruction->length &&
                                    combined_size <= 4097U &&
                                    adjacent_region->range.end.offset >= adjacent_range.end.offset) {
                                    request.function.body.add(core::AddressRange{entry, adjacent_range.end});
                                    first_instruction_exceeds_body = false;
                                    span.attribute("recode.decompiler.adjacent_function_range_recovered", true);
                                    span.attribute("recode.decompiler.adjacent_function_range_bytes",
                                                   static_cast<std::int64_t>(combined_size));
                                }
                            }
                        }
                    }
                }
            }
        }
        if (first_instruction_exceeds_body) {
            // The available evidence does not establish a safe complete instruction range. Let the explicit
            // compile-only fallback publish a function artifact with a diagnostic.
            request.function.body = core::AddressRangeSet{};
            span.attribute("recode.decompiler.compile_only_empty_body_fallback", true);
            span.attribute("recode.decompiler.compile_only_reason", "instruction_exceeds_imported_function_body");
        }
        span.attribute("recode.task.input_prepare_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - handler_started_at)
                           .count());
        const auto native_started_at = std::chrono::steady_clock::now();
        const auto native_result = decompiler_->decompile_now(request);
        span.attribute("recode.task.native_decompilation_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - native_started_at)
                           .count());
        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Durable decompilation was stopped before publication"));
        if (!native_result)
            return std::unexpected(native_result.error());
        if (native_result->status != core::DecompilationStatus::complete) {
            const auto status_name = native_result->status == core::DecompilationStatus::timeout
                                         ? std::string_view{"timeout"}
                                         : native_result->status == core::DecompilationStatus::cancelled
                                               ? std::string_view{"cancelled"}
                                               : std::string_view{"failed"};
            auto message = "Native decompilation returned " + std::string{status_name} +
                           " without a complete durable artifact";
            std::size_t diagnostic_count{};
            for (const auto& diagnostic : native_result->diagnostics) {
                if (diagnostic.message.empty())
                    continue;
                // Keep the durable task's retry history useful without copying unbounded provider output into SQLite.
                if (diagnostic_count == 0U)
                    message += ": ";
                else
                    message += "; ";
                constexpr std::size_t diagnostic_message_limit{192U};
                message.append(diagnostic.message.substr(0U, diagnostic_message_limit));
                if (diagnostic.message.size() > diagnostic_message_limit)
                    message += "...";
                if (++diagnostic_count == 2U)
                    break;
            }
            span.attribute("recode.decompiler.native_status", status_name);
            span.attribute("recode.decompiler.diagnostic_count",
                           static_cast<std::int64_t>(native_result->diagnostics.size()));
            // A stable native failure (for example, an imported body range that contradicts its instructions)
            // cannot improve by running the identical input five more times. Keep retry semantics for bounded
            // timeouts and cancellation, but make this generation terminal so workers remain available for other
            // functions. A later edit or explicit new generation can still enqueue the function again.
            const auto code = native_result->status == core::DecompilationStatus::timeout
                                  ? core::DiagnosticCode::timeout
                                  : native_result->status == core::DecompilationStatus::cancelled
                                        ? core::DiagnosticCode::cancelled
                                        : core::DiagnosticCode::unsupported;
            const auto remediation = native_result->status == core::DecompilationStatus::failed
                                         ? "This input produced a stable native decompilation failure. Correct the function metadata or request a new generation after its inputs change."
                                         : "The durable queue will retry the function using bounded backoff.";
            const auto error = core::Error::make(code, std::move(message), remediation);
            span.fail(error, "incomplete_native_result");
            return std::unexpected(error);
        }

        const auto snapshot_started_at = std::chrono::steady_clock::now();
        const auto snapshot = decompilation_index::DecompilationSnapshotBuilder::build(
            selected->value(), *native_result, *query_snapshot, static_cast<std::uint64_t>(task.task_id),
            static_cast<std::uint64_t>(task.active_run_id),
            std::addressof(enum_value_name_index_cache_));
        span.attribute("recode.task.artifact_build_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - snapshot_started_at)
                           .count());
        if (!snapshot)
            return std::unexpected(snapshot.error());
        const auto artifact_publish_started_at = std::chrono::steady_clock::now();
        const auto publication = dependency_index_->publish_and_complete(
            snapshot->artifact, snapshot->dependencies, task.lease_owner);
        span.attribute("recode.task.artifact_publish_elapsed_us",
                       std::chrono::duration_cast<std::chrono::microseconds>(
                           std::chrono::steady_clock::now() - artifact_publish_started_at)
                           .count());
        if (!publication)
            return std::unexpected(publication.error());
        const auto outcome = *publication == decompilation_index::ArtifactPublicationStatus::published
                                 ? "published"
                                 : "superseded";
        span.attribute("recode.dependency.count", static_cast<std::int64_t>(snapshot->dependencies.dependencies.size()));
        span.attribute("recode.artifact.input_revision", static_cast<std::int64_t>(snapshot->artifact.project_revision));
        span.result(outcome);
        return task_queue::TaskHandlerResult{outcome, true};
    }

    /// Replaces snapshot variables whose storage start is superseded by a source-selected local type.
    /// @param function Immutable function snapshot copied for one decompilation request.
    /// @param overrides Process-local local-variable descriptions derived from the selected source symbol. The function
    /// changes only in this request snapshot; canonical project state remains untouched.
    static void apply_local_variable_overrides(core::FunctionSnapshot& function,
                                               std::vector<core::VariableDescription> overrides) {
        for (auto& override : overrides) {
            if (override.storage.pieces.size() != 1U)
                continue;
            const auto& selected_storage = override.storage.pieces.front();
            std::erase_if(function.variables, [&](const core::VariableDescription& existing) {
                return existing.id == override.id ||
                       (existing.storage.pieces.size() == 1U &&
                        existing.storage.pieces.front().space == selected_storage.space &&
                        existing.storage.pieces.front().offset == selected_storage.offset);
            });
            function.variables.push_back(std::move(override));
        }
    }

    /// Returns the immutable project decoder for read-only operations that may run beside a pinned SQLite query.
    /// @return Shared decoder while the session accepts reads, or empty after close begins.
    /// The atomic handle is published after primary loading and revoked when close begins, so these reads never take
    /// the session mutex that analysis needs while committing SQLite-backed projections.
    [[nodiscard]] std::shared_ptr<sleigh_service::SleighService> decoder_for_read() const noexcept {
        return decoder_read_handle_.load(std::memory_order_acquire);
    }

public:
    /// Reads bounded immutable PE bytes without acquiring the project mutex held across analysis commits.
    /// @param address Starting preferred-image address supplied by a bounded listing page.
    /// @param size Number of bytes requested; listing pages keep this at or below 512.
    /// @return Exact bytes from the retained primary image, or a checked lifecycle/range diagnostic.
    [[nodiscard]] core::Result<core::Bytes> read_project_memory(core::Address address, std::size_t size) const {
        const auto memory = memory_read_handle_.load(std::memory_order_acquire);
        if (!memory)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project memory bytes are unavailable"));
        return memory->read(std::move(address), size);
    }

    /// Decodes one instruction using the project-scoped decoder.
    /// @param request Address and bytes supplied to the project decoder.
    /// @return Decoded instruction or a diagnostic when the decoder is unavailable or rejects the input.
    [[nodiscard]] core::Result<core::DecodedInstruction>
    decode_instruction(const core::contracts::DecodeRequest& request) const {
        const auto decoder = decoder_for_read();
        if (!decoder)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable, "Sleigh decoder is not initialized"));
        return decoder->decode(request);
    }

    /// Returns the processor register name for a project decoder storage range.
    /// @param space_name Address-space name to register or resolve.
    /// @param offset Register storage offset within the named address space.
    /// @param size Register storage width in bytes.
    [[nodiscard]] std::string register_name(std::string_view space_name, std::uint64_t offset,
                                            std::uint32_t size) const {
        const auto decoder = decoder_for_read();
        if (!decoder)
            return {};
        return decoder->register_name(space_name, offset, size);
    }

    /// Returns the active language's SLEIGH user-op names for generated built-in declarations.
    /// @return User-op names indexed by CALLOTHER selector, or an empty list when decoding is unavailable.
    [[nodiscard]] std::vector<std::string> user_operation_names() const {
        const auto decoder = decoder_for_read();
        return decoder ? decoder->user_operation_names() : std::vector<std::string>{};
    }

    /// Resolves one named processor register to its exact address-space storage.
    /// @param name Processor register name declared by the active Sleigh specification.
    /// @return Exact register bank and byte range, or no value when the register is unknown.
    [[nodiscard]] std::optional<core::StorageLocation> register_storage(std::string_view name) const {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || !decoder_)
            return std::nullopt;
        return decoder_->register_storage(name);
    }

    /// Allocates an opaque namespace identity unique in the current project projection.
    [[nodiscard]] core::Result<core::NamespaceId> allocate_namespace_id() {
        constexpr std::size_t maximum_attempts{64U};
        if (state_.revision.value == std::numeric_limits<std::uint64_t>::max())
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project revision cannot allocate another namespace ID"));
        for (std::size_t attempt{}; attempt < maximum_attempts; ++attempt) {
            const auto ordinal = next_operation_++;
            auto candidate = core::NamespaceId{core::make_identifier(
                "namespace", state_.revision.value + 1U) + "-" + std::to_string(ordinal)};
            const auto existing = projection_->namespace_path_by_id_checked(candidate);
            if (!existing)
                return std::unexpected(existing.error());
            if (!existing->has_value())
                return candidate;
        }
        return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Could not allocate a unique namespace identity"));
    }

    /// Creates one namespace with an explicit project-owned identity at an unused current path.
    [[nodiscard]] core::Result<core::NamespaceId> resolve_or_create_namespace(
        std::string_view path, std::vector<core::events::EventDraft>& namespace_events,
        core::NamespaceId preferred_id = {},
        std::unordered_map<std::string, core::NamespaceId>* pending_namespace_ids = nullptr) {
        if (path.empty() || path.size() > 4096U || core::namespace_path_prefixes(path).empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace path is malformed or exceeds 4096 bytes"));
        const auto sanitized_path = core::source_namespace_path(path);
        path = sanitized_path;
        const auto prefixes = core::namespace_path_prefixes(path);
        core::NamespaceId target_id;
        for (std::size_t index{}; index < prefixes.size(); ++index) {
            const auto& prefix = prefixes[index];
            const bool target = index + 1U == prefixes.size();
            if (pending_namespace_ids) {
                const auto pending = pending_namespace_ids->find(prefix);
                if (pending != pending_namespace_ids->end()) {
                    if (target && !preferred_id.empty() && preferred_id != pending->second)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::conflict,
                            "The requested namespace ID conflicts with a namespace created in this commit"));
                    if (target)
                        target_id = pending->second;
                    continue;
                }
            }
            const auto current = projection_->namespace_id_by_current_path_checked(prefix);
            if (!current)
                return std::unexpected(current.error());
            if (current->has_value()) {
                if (target && !preferred_id.empty() && preferred_id != **current)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "A different namespace identity already owns this current path"));
                if (pending_namespace_ids)
                    pending_namespace_ids->insert_or_assign(prefix, **current);
                if (target)
                    target_id = **current;
                continue;
            }
            core::NamespaceId candidate_id = target ? preferred_id : core::NamespaceId{};
            if (candidate_id.empty()) {
                auto allocated = allocate_namespace_id();
                if (!allocated)
                    return std::unexpected(allocated.error());
                candidate_id = std::move(*allocated);
            }
            const auto existing_identity = projection_->namespace_path_by_id_checked(candidate_id);
            if (!existing_identity)
                return std::unexpected(existing_identity.error());
            if (existing_identity->has_value() && **existing_identity != prefix) {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "The requested namespace ID is already assigned to a different namespace path"));
            }
            const auto correlation =
                core::CorrelationId{core::make_identifier("namespace-create", next_operation_++)};
            namespace_events.push_back(core::events::namespace_created(config_.id, candidate_id, prefix, correlation));
            if (pending_namespace_ids)
                pending_namespace_ids->insert_or_assign(prefix, candidate_id);
            if (target)
                target_id = candidate_id;
        }
        if (target_id.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Namespace resolution did not produce a stable identity"));
        return target_id;
    }

    /// Resolves names carried by entity snapshots against the current namespace catalog and persists missing nodes.
    ///
    /// Namespace IDs are opaque and persisted independently of their current display paths.
    [[nodiscard]] core::Result<std::optional<std::vector<core::events::EventDraft>>>
    normalize_event_namespace_ids(std::span<const core::events::EventDraft> drafts) {
        struct NamespaceField final {
            std::size_t draft_index{};
            std::string path;
            std::string id;
            std::map<std::string, std::string> fields;
        };
        std::vector<NamespaceField> fields;
        std::vector<std::string> paths;
        std::vector<core::NamespaceId> identities;
        std::unordered_set<std::string> unique_paths;
        std::unordered_set<std::string> unique_ids;
        fields.reserve(drafts.size());
        for (std::size_t index{}; index < drafts.size(); ++index) {
            const auto& draft = drafts[index];
            if (draft.event_type != "FunctionStateChanged" && draft.event_type != "TypeStateChanged" &&
                draft.event_type != "SymbolStateChanged")
                continue;
            auto decoded = core::events::decode_fields(draft.payload);
            const auto path = decoded.find("namespace");
            if (path == decoded.end() || path->second.empty()) {
                if (decoded.contains("namespace_id"))
                    decoded.insert_or_assign("namespace_id", std::string{});
                fields.push_back({index, {}, {}, std::move(decoded)});
                continue;
            }
            const auto id = decoded.find("namespace_id");
            const std::string id_value = id == decoded.end() ? std::string{} : id->second;
            if (path->second.size() > 4096U || id_value.size() > 256U)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "An entity snapshot contains an out-of-bounds namespace path or identity"));
            const auto sanitized_path = core::source_namespace_path(path->second);
            if (unique_paths.insert(sanitized_path).second)
                paths.push_back(sanitized_path);
            if (!id_value.empty() && unique_ids.insert(id_value).second)
                identities.emplace_back(id_value);
            fields.push_back({index, sanitized_path, id_value, std::move(decoded)});
        }
        if (fields.empty())
            return std::optional<std::vector<core::events::EventDraft>>{};

        std::unordered_map<std::string, core::NamespacePathMapping> mapping_by_id;
        std::unordered_map<std::string, core::NamespaceId> owner_by_path;
        constexpr std::size_t namespace_lookup_batch_size{400U};
        for (std::size_t offset{}; offset < identities.size(); offset += namespace_lookup_batch_size) {
            const auto count = std::min(namespace_lookup_batch_size, identities.size() - offset);
            const auto mappings = projection_->namespace_paths_by_identity_checked(
                std::span<const core::NamespaceId>{identities}.subspan(offset, count));
            if (!mappings)
                return std::unexpected(mappings.error());
            for (const auto& mapping : *mappings)
                mapping_by_id.insert_or_assign(mapping.namespace_id.value(), mapping);
        }
        for (std::size_t offset{}; offset < paths.size(); offset += namespace_lookup_batch_size) {
            const auto count = std::min(namespace_lookup_batch_size, paths.size() - offset);
            const auto mappings = projection_->namespace_ids_by_current_paths_checked(
                std::span<const std::string>{paths}.subspan(offset, count));
            if (!mappings)
                return std::unexpected(mappings.error());
            for (const auto& mapping : *mappings)
                owner_by_path.insert_or_assign(mapping.current_path, mapping.namespace_id);
        }

        std::vector<core::events::EventDraft> namespace_events;
        std::unordered_map<std::string, core::NamespaceId> pending_namespace_ids;
        std::unordered_map<std::string, core::NamespaceId> selected_by_path;
        std::optional<std::vector<core::events::EventDraft>> result;
        const auto mutable_drafts = [&]() -> std::vector<core::events::EventDraft>& {
            if (!result)
                result.emplace(drafts.begin(), drafts.end());
            return *result;
        };
        for (auto& item : fields) {
            if (item.path.empty()) {
                if (item.fields.contains("namespace_id") && item.fields.at("namespace_id").empty())
                    continue;
                item.fields.insert_or_assign("namespace_id", std::string{});
                mutable_drafts()[item.draft_index].payload = core::events::encode_fields(item.fields);
                continue;
            }

            const auto identity = mapping_by_id.find(item.id);
            const auto owner = owner_by_path.find(item.path);
            core::NamespaceId selected_id;
            std::string selected_path = item.path;
            if (identity != mapping_by_id.end()) {
                selected_id = identity->second.namespace_id;
                selected_path = identity->second.current_path;
            } else if (owner != owner_by_path.end()) {
                if (!item.id.empty() && item.id != owner->second.value())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The requested namespace ID conflicts with the owner of this current path"));
                selected_id = owner->second;
            } else if (const auto pending = pending_namespace_ids.find(item.path);
                       pending != pending_namespace_ids.end()) {
                if (!item.id.empty() && item.id != pending->second.value())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The requested namespace ID conflicts with a namespace created in this commit"));
                selected_id = pending->second;
            } else {
                core::NamespaceId preferred_id;
                if (!item.id.empty())
                    preferred_id = core::NamespaceId{item.id};
                auto created = resolve_or_create_namespace(item.path, namespace_events, preferred_id,
                                                           &pending_namespace_ids);
                if (!created)
                    return std::unexpected(created.error());
                selected_id = *created;
                for (const auto& [path, id] : pending_namespace_ids)
                    owner_by_path.insert_or_assign(path, id);
            }

            if (const auto prior = selected_by_path.find(selected_path);
                prior != selected_by_path.end() && prior->second != selected_id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "One commit assigns different namespace IDs to the same current path"));
            selected_by_path.insert_or_assign(selected_path, selected_id);
            const auto stored_namespace_id = item.fields.find("namespace_id");
            const auto stored_namespace_path = item.fields.find("namespace");
            if (stored_namespace_id == item.fields.end() || stored_namespace_path == item.fields.end() ||
                stored_namespace_id->second != selected_id.value() || stored_namespace_path->second != selected_path) {
                item.fields.insert_or_assign("namespace_id", selected_id.value());
                item.fields.insert_or_assign("namespace", selected_path);
                mutable_drafts()[item.draft_index].payload = core::events::encode_fields(item.fields);
            }
        }
        if (!namespace_events.empty()) {
            auto& selected = mutable_drafts();
            selected.insert(selected.begin(), std::make_move_iterator(namespace_events.begin()),
                            std::make_move_iterator(namespace_events.end()));
        }
        return result;
    }

    /// Creates one namespace with an explicit project-owned identity at an unused current path.
    [[nodiscard]] core::Result<core::NamespaceSnapshot> create_namespace(std::string path) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        if (path.empty() || path.size() > 4096U || core::namespace_path_prefixes(path).empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace path is malformed or exceeds 4096 bytes"));
        path = core::source_namespace_path(path);
        const auto current_owner = projection_->namespace_id_by_current_path_checked(path);
        if (!current_owner)
            return std::unexpected(current_owner.error());
        if (current_owner->has_value())
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "A namespace already owns this current path"));
        std::vector<core::events::EventDraft> events;
        events.reserve(core::namespace_path_prefixes(path).size());
        const auto namespace_id = resolve_or_create_namespace(path, events);
        if (!namespace_id)
            return std::unexpected(namespace_id.error());
        const auto separator = path.rfind("::");
        const auto name = separator == std::string::npos ? path : path.substr(separator + 2U);
        const auto committed = commit(events, state_.revision);
        if (!committed)
            return std::unexpected(committed.error());
        core::NamespaceId parent_id;
        const auto prefixes = core::namespace_path_prefixes(path);
        if (prefixes.size() > 1U) {
            const auto parent_path = prefixes[prefixes.size() - 2U];
            const auto resolved_parent = projection_->namespace_id_by_current_path_checked(parent_path);
            if (resolved_parent && resolved_parent->has_value())
                parent_id = **resolved_parent;
        }
        return core::NamespaceSnapshot{*namespace_id, parent_id, name, committed->committed_revision.value};
    }

    /// Renames a namespace by stable ID while enforcing exact current-path uniqueness.
    [[nodiscard]] core::Result<core::Revision> rename_namespace(
        const core::SourceMaterializationNamespaceRenameRefreshPlan& plan,
        std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto& namespace_id = plan.namespace_id;
        const auto& current_path = plan.rename.current_path;
        auto new_path = plan.rename.updated_path;
        if (namespace_id.empty() || namespace_id.value().size() > 256U || current_path.empty() || new_path.empty() ||
            current_path.size() > 4096U || new_path.size() > 4096U || current_path == new_path ||
            core::namespace_path_prefixes(current_path).empty() || core::namespace_path_prefixes(new_path).empty() ||
            core::namespace_path_is_within(new_path, current_path))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace identity or paths are malformed"));
        new_path = core::source_namespace_path(new_path);
        if (new_path.empty() || new_path == current_path || core::namespace_path_is_within(new_path, current_path))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace identity or paths are malformed"));
        const auto indexed_path = projection_->namespace_path_by_id_checked(namespace_id);
        if (!indexed_path)
            return std::unexpected(indexed_path.error());
        if (!indexed_path->has_value() || **indexed_path != current_path)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Namespace path changed before this rename"));
        const auto target_owner = projection_->namespace_id_by_current_path_checked(new_path);
        if (!target_owner)
            return std::unexpected(target_owner.error());
        if (target_owner->has_value() && **target_owner != namespace_id)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "A different namespace already owns this current path"));

        constexpr std::size_t maximum_namespace_refresh_seeds{4096U};
        const auto expected_revision = expected.value_or(state_.revision);
        if (plan.project_revision != expected_revision.value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::conflict,
                                                     "Namespace refresh plan was computed against a different project revision"));
        if (plan.refresh.dependency_seeds.empty() ||
            plan.refresh.dependency_seeds.size() > maximum_namespace_refresh_seeds ||
            plan.refresh.physical_file_seeds.size() > 1U || !plan.refresh.function_seeds.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace refresh plan contains invalid seed counts"));
        std::vector<decompilation_index::DependencyKey> namespace_dependencies;
        namespace_dependencies.reserve(plan.refresh.dependency_seeds.size());
        bool contains_renamed_namespace{};
        std::unordered_set<std::string> unique_namespace_ids;
        unique_namespace_ids.reserve(plan.refresh.dependency_seeds.size());
        for (const auto& dependency : plan.refresh.dependency_seeds) {
            if (dependency.entity_kind != core::SourceDependencyEntityKind::namespace_id ||
                dependency.entity_id.empty() || dependency.entity_id.size() > 256U || !dependency.facet.empty() ||
                !unique_namespace_ids.emplace(dependency.entity_id).second)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Namespace refresh plan contains an invalid dependency seed"));
            contains_renamed_namespace = contains_renamed_namespace || dependency.entity_id == namespace_id.value();
            namespace_dependencies.push_back(
                {decompilation_index::DependencyEntityKind::namespace_id, dependency.entity_id, {}});
        }
        if (!contains_renamed_namespace)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Namespace refresh plan omits the renamed namespace identity"));

        const auto correlation = core::CorrelationId{core::make_identifier("namespace-rename", next_operation_++)};
        const auto event = core::events::namespace_renamed(config_.id, namespace_id, current_path, new_path,
                                                           correlation);
        std::vector<core::SourceFileIdentity> source_file_seeds;
        source_file_seeds = plan.refresh.physical_file_seeds;
        // A namespace rename changes C++ presentation only. Reuse the current native analysis artifact and keep
        // the refresh scoped to generated source files; there is no need to rerun native decompilation or MASM.
        constexpr bool regenerate_masm_companions = false;
        const auto committed = commit(std::span{&event, 1U}, expected_revision,
                                      std::move(namespace_dependencies), {}, {}, std::move(source_file_seeds),
                                      project_session_detail::DurableTaskOptions{},
                                      regenerate_masm_companions);
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits a complete canonical data-type snapshot through the event log.
    /// @param type Data type descriptor to validate, persist, or render.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> upsert_data_type(core::DataTypeDescriptor type,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        // Field names are part of the durable model contract; resolve collisions before the event and projection
        // snapshots are constructed so every creation and edit path observes the same canonical spelling.
        core::resolve_data_type_field_names(type);
        // Type revisions are optimistic-concurrency revisions of the canonical
        // DTO, not the global event-log sequence. Native seeded types may have
        // a DTO revision ahead of the project command sequence.
        const auto requested_name = type.name;
        const auto current_type = projection_->data_type(type.id);
        if (type.source_name.empty())
            type.source_name = current_type && requested_name == current_type->name
                                   ? current_type->source_name
                                   : requested_name;
        else if (current_type && requested_name != current_type->name &&
                 requested_name != core::events::source_data_type_identifier(type.source_name, type.kind))
            type.source_name = requested_name;
        if (type.source_name.empty())
            type.source_name = requested_name;
        type.name = core::events::source_data_type_identifier(type.source_name, type.kind);
        type.revision = current_type ? current_type->revision + 1 : state_.revision.value + 1;
        auto refresh_keys = project_session_detail::type_refresh_keys(current_type ? &*current_type : nullptr, &type);
        std::vector<core::SourceFileIdentity> source_file_regeneration_seeds;
        const std::array<core::GeneratedSourceFileMember, 1U> declaration_member{{
            {core::GeneratedSourceEntityKind::data_type, type.id,
             core::GeneratedSourceEntityRole::declaration}}};
        const auto owners = projection_->generated_source_member_owners(declaration_member);
        if (!owners)
            return std::unexpected(owners.error());
        source_file_regeneration_seeds.reserve(owners->size());
        for (const auto& owner : *owners)
            source_file_regeneration_seeds.emplace_back(owner.file_id);
        const auto correlation = core::CorrelationId{core::make_identifier("type", next_operation_++)};
        const auto event = core::events::type_state_changed(config_.id, type, correlation);
        const auto committed = commit(std::span{&event, 1}, expected, std::move(refresh_keys), {}, {},
                                      std::move(source_file_regeneration_seeds));
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Commits related generated-source file layout and membership snapshots as one synchronous event batch.
    /// @param files Complete target file snapshots ordered so removed ownership is cleared before reassignment.
    /// @param removals Existing file identities whose membership has already been moved elsewhere.
    /// @param expected Expected current project revision for optimistic concurrency.
    /// @param refresh_includers Whether a changed include identity/path should queue direct includers.
    [[nodiscard]] core::Result<core::Revision>
    mutate_generated_source_files(std::vector<core::GeneratedSourceFile> files, std::vector<std::string> removals,
                                  std::optional<core::Revision> expected = std::nullopt,
                                  bool refresh_includers = true, bool append_members = false) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        if (append_members && (files.size() != 1U || !removals.empty() || expected.has_value()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Appending generated-source members requires one file, no removals, and no expected revision"));
        constexpr std::size_t maximum_affected_files = 256U;
        if (files.size() + removals.size() == 0U || files.size() + removals.size() > maximum_affected_files)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Generated-source mutation must affect between one and 256 files"));
        std::set<std::string> file_ids;
        std::set<std::string> paths;
        std::map<core::GeneratedSourceFileMember, std::pair<std::string, std::uint64_t>> target_members;
        for (const auto& file : files) {
            if (const auto invalid = core::validate_generated_source_file(file))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, *invalid));
            if (!file_ids.emplace(file.id).second || !paths.emplace(file.relative_path).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Generated-source mutation contains duplicate file identities or paths"));
            for (std::size_t ordinal = 0; ordinal < file.members.size(); ++ordinal)
                if (!target_members.emplace(file.members[ordinal],
                                            std::pair{file.id, static_cast<std::uint64_t>(ordinal)}).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Generated-source mutation assigns one entity role to multiple files"));
        }
        for (const auto& id : removals)
            if (id.empty() || id.size() > 4096U || file_ids.contains(id) || !file_ids.emplace(id).second)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Generated-source mutation contains an invalid or duplicate removed file identity"));

        std::set<std::string, std::less<>> removed_file_ids(removals.begin(), removals.end());
        std::vector<std::string> affected_file_ids(file_ids.begin(), file_ids.end());
        std::map<std::string, core::GeneratedSourceFile, std::less<>> current_files_by_id;
        constexpr auto file_lookup_batch_size = core::contracts::maximum_generated_source_file_identity_batch_size;
        for (std::size_t offset{}; offset < affected_file_ids.size(); offset += file_lookup_batch_size) {
            const auto count = std::min(file_lookup_batch_size, affected_file_ids.size() - offset);
            auto current_files = projection_->generated_source_files_by_identity(
                std::span<const std::string>{affected_file_ids}.subspan(offset, count));
            if (!current_files)
                return std::unexpected(current_files.error());
            for (auto& current : *current_files) {
                auto id = current.id;
                if (!file_ids.contains(id) || !current_files_by_id.emplace(std::move(id), std::move(current)).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Generated-source identity batch returned an unknown or duplicate file"));
            }
        }

        std::map<std::string, core::contracts::GeneratedSourceFileSummary, std::less<>> current_paths_by_path;
        std::vector<std::string> affected_paths(paths.begin(), paths.end());
        constexpr auto path_lookup_batch_size = core::contracts::maximum_generated_source_file_path_lookup_count;
        for (std::size_t offset{}; offset < affected_paths.size(); offset += path_lookup_batch_size) {
            const auto count = std::min(path_lookup_batch_size, affected_paths.size() - offset);
            const auto summaries = projection_->generated_source_file_summaries_by_path(
                std::span<const std::string>{affected_paths}.subspan(offset, count));
            if (!summaries)
                return std::unexpected(summaries.error());
            for (const auto& summary : *summaries)
                if (!paths.contains(summary.relative_path) ||
                    !current_paths_by_path.emplace(summary.relative_path, summary).second)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Generated-source path batch returned an unknown or duplicate file"));
        }

        if (append_members) {
            auto& target_file = files.front();
            auto additions = std::move(target_file.members);
            const auto current = current_files_by_id.find(target_file.id);
            if (current != current_files_by_id.end()) {
                if (current->second.relative_path != target_file.relative_path ||
                    current->second.kind != target_file.kind)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Generated-source identity is already registered with a different path or kind"));
                target_file = current->second;
            }

            std::map<core::GeneratedSourceFileMember, std::string> owners_by_member;
            if (!additions.empty()) {
                constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
                for (std::size_t offset{}; offset < additions.size(); offset += owner_batch_size) {
                    const auto count = std::min(owner_batch_size, additions.size() - offset);
                    const auto owners = projection_->generated_source_member_owners(
                        std::span<const core::GeneratedSourceFileMember>{additions}.subspan(offset, count));
                    if (!owners)
                        return std::unexpected(owners.error());
                    for (const auto& owner : *owners)
                        owners_by_member.emplace(owner.member, owner.file_id);
                }
            }
            for (const auto& member : additions) {
                const auto owner = owners_by_member.find(member);
                if (owner != owners_by_member.end() && owner->second != target_file.id)
                    continue;
                if (std::ranges::find(target_file.members, member) == target_file.members.end())
                    target_file.members.push_back(member);
            }
            if (current == current_files_by_id.end() && target_file.members.empty())
                return state_.revision;

            target_members.clear();
            for (const auto& file : files)
                for (std::size_t ordinal = 0; ordinal < file.members.size(); ++ordinal)
                    if (!target_members.emplace(file.members[ordinal],
                                                std::pair{file.id, static_cast<std::uint64_t>(ordinal)}).second)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::invalid_argument,
                            "Appending generated-source members would assign one entity role to multiple files"));
        }

        const auto correlation = core::CorrelationId{core::make_identifier("generated-source", next_operation_++)};
        std::vector<core::events::EventDraft> events;
        events.reserve(files.size() + removals.size() + target_members.size());
        std::uint64_t next_revision = state_.revision.value + 1U;
        std::map<std::string, std::optional<core::GeneratedSourceFile>> previous_files;
        for (auto& file : files) {
            const auto current = current_files_by_id.find(file.id);
            if (current == current_files_by_id.end())
                previous_files.emplace(file.id, std::nullopt);
            else
                previous_files.emplace(file.id, std::move(current->second));
            const auto existing_path = current_paths_by_path.find(file.relative_path);
            if (existing_path != current_paths_by_path.end() && existing_path->second.id != file.id &&
                !removed_file_ids.contains(existing_path->second.id))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Generated-source path is already owned by another file"));
            file.revision = current == current_files_by_id.end() ? next_revision : current->second.revision + 1U;
            ++next_revision;
        }
        for (const auto& id : removals) {
            const auto current = current_files_by_id.find(id);
            if (current == current_files_by_id.end())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Cannot remove an unknown generated-source file"));
            previous_files.emplace(id, std::move(current->second));
        }

        // Release retired paths first so a mutation can safely reuse a path without violating the unique path index.
        // The tombstone removes every member row owned by that file as part of the same projection batch.
        for (const auto& id : removals)
            events.push_back(core::events::generated_source_file_removed(config_.id, id, correlation));

        // Release only changed memberships from surviving files before assigning them elsewhere. Rows for a file
        // being removed are cleared by its tombstone and must not receive a later member event.
        for (const auto& [file_id, current] : previous_files) {
            if (!current || removed_file_ids.contains(file_id))
                continue;
            for (const auto& member : current->members) {
                const auto target = target_members.find(member);
                if (target != target_members.end() && target->second.first == file_id)
                    continue;
                events.push_back(core::events::generated_source_member_removed(config_.id, file_id, member,
                                                                               correlation));
            }
        }
        for (const auto& file : files) {
            const auto& current = previous_files.at(file.id);
            bool membership_changed = !current;
            if (current) {
                auto previous_members = current->members;
                auto target_members_for_file = file.members;
                std::ranges::sort(previous_members);
                std::ranges::sort(target_members_for_file);
                membership_changed = previous_members != target_members_for_file ||
                                     (file.order_mode == core::GeneratedSourceOrderMode::manual &&
                                      current->members != file.members);
            }
            const bool settings_changed = membership_changed || !current ||
                                          current->relative_path != file.relative_path ||
                                          current->kind != file.kind || current->order_mode != file.order_mode ||
                                          current->sort_key != file.sort_key ||
                                          current->group_by_namespace != file.group_by_namespace ||
                                          core::generated_source_file_generates_masm(*current) !=
                                              core::generated_source_file_generates_masm(file) ||
                                          current->namespace_order != file.namespace_order;
            if (settings_changed)
                events.push_back(core::events::generated_source_file_state_changed(config_.id, file, correlation,
                                                                                    !current));
        }

        // Existing files update only the changed membership and ordinal rows. A new file carries one bounded initial
        // membership snapshot because there is no prior file record against which to apply member deltas.
        for (const auto& file : files) {
            const auto& current = previous_files.at(file.id);
            if (!current)
                continue;
            std::map<core::GeneratedSourceFileMember, std::uint64_t> prior_ordinals;
            for (std::size_t ordinal = 0; ordinal < current->members.size(); ++ordinal)
                prior_ordinals.emplace(current->members[ordinal], static_cast<std::uint64_t>(ordinal));
            for (std::size_t ordinal = 0; ordinal < file.members.size(); ++ordinal) {
                const auto& member = file.members[ordinal];
                const auto prior = prior_ordinals.find(member);
                if (prior != prior_ordinals.end() &&
                    (file.order_mode == core::GeneratedSourceOrderMode::automatic ||
                     prior->second == static_cast<std::uint64_t>(ordinal)))
                    continue;
                events.push_back(core::events::generated_source_member_state_changed(
                    config_.id, file.id, member, static_cast<std::uint64_t>(ordinal), correlation));
            }
        }
        if (events.empty())
            return state_.revision;
        if (events.size() > 20000U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Generated-source mutation exceeds the 20000-record synchronous change limit"));
        std::vector<core::GeneratedSourceFileMember> target_member_keys;
        target_member_keys.reserve(target_members.size());
        for (const auto& [member, target] : target_members) {
            static_cast<void>(target);
            target_member_keys.push_back(member);
        }
        std::map<core::GeneratedSourceFileMember, std::string> current_owners;
        constexpr auto owner_batch_size = core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset = 0U; offset < target_member_keys.size(); offset += owner_batch_size) {
            const auto count = std::min(owner_batch_size, target_member_keys.size() - offset);
            const auto owners = projection_->generated_source_member_owners(
                std::span<const core::GeneratedSourceFileMember>{target_member_keys}.subspan(offset, count));
            if (!owners)
                return std::unexpected(owners.error());
            for (const auto& owner : *owners)
                current_owners.emplace(owner.member, owner.file_id);
        }
        for (const auto& [member, target] : target_members) {
            const auto owner = current_owners.find(member);
            if (owner != current_owners.end() && owner->second != target.first && !file_ids.contains(owner->second))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Moving generated-source member '" + member.entity_id + "' from file '" + owner->second +
                        "' requires including its current owner file"));
        }
        std::vector<core::SourceFileIdentity> include_file_seeds;
        if (refresh_includers) {
            include_file_seeds.reserve(files.size() + removals.size());
            for (const auto& file : files) {
                const auto previous = previous_files.find(file.id);
                if (previous == previous_files.end() || !previous->second ||
                    previous->second->relative_path != file.relative_path)
                    include_file_seeds.push_back({file.id});
            }
            for (const auto& id : removals)
                include_file_seeds.push_back({id});
        }
        std::ranges::sort(include_file_seeds);
        include_file_seeds.erase(std::unique(include_file_seeds.begin(), include_file_seeds.end()),
                                 include_file_seeds.end());
        const auto committed = commit(events, expected, {}, {}, std::move(include_file_seeds));
        if (!committed)
            return std::unexpected(committed.error());
        for (const auto& id : removals) {
            const auto removed = dependency_index_->remove_source_file(
                {id});
            if (!removed)
                return std::unexpected(removed.error());
        }
        return committed->committed_revision;
    }

    /// Synchronously publishes one complete generated-source file snapshot.
    [[nodiscard]] core::Result<core::Revision>
    upsert_generated_source_file(core::GeneratedSourceFile file,
                                 std::optional<core::Revision> expected = std::nullopt) {
        std::vector<core::GeneratedSourceFile> files;
        files.push_back(std::move(file));
        return mutate_generated_source_files(std::move(files), {}, expected);
    }

    /// Appends unowned generated-source members using the current layout while holding the session commit lock.
    [[nodiscard]] core::Result<core::Revision>
    append_generated_source_file_members(std::string relative_path, core::GeneratedSourceFileKind kind,
                                         std::vector<core::GeneratedSourceFileMember> members) {
        core::GeneratedSourceFile file;
        file.id = core::generated_source_file_identity(relative_path).id;
        file.relative_path = std::move(relative_path);
        file.kind = kind;
        file.members = std::move(members);
        return mutate_generated_source_files({std::move(file)}, {}, std::nullopt, true, true);
    }

    /// Removes one empty generated-source file layout after its source file has been deleted.
    [[nodiscard]] core::Result<core::Revision>
    remove_generated_source_file(std::string file_id, std::optional<core::Revision> expected = std::nullopt) {
        std::vector<std::string> removals;
        removals.push_back(std::move(file_id));
        return mutate_generated_source_files({}, std::move(removals), expected);
    }

    /// Commits a canonical data-type removal through the event log.
    /// @param type_id Stable type identity to resolve.
    /// @param expected Expected current project revision for optimistic concurrency.
    [[nodiscard]] core::Result<core::Revision> remove_data_type(std::string type_id,
                                                                std::optional<core::Revision> expected = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        const auto current_type = projection_->data_type(type_id);
        auto refresh_keys = project_session_detail::type_refresh_keys(current_type ? &*current_type : nullptr, nullptr);
        const auto correlation = core::CorrelationId{core::make_identifier("type-remove", next_operation_++)};
        const auto event = core::events::type_removed(config_.id, std::move(type_id), correlation);
        const auto committed = commit(std::span{&event, 1}, expected, std::move(refresh_keys));
        if (!committed)
            return std::unexpected(committed.error());
        return committed->committed_revision;
    }

    /// Initializes migration decoding without opening or analyzing its archived executable.
    ///
    /// Initializes the analysis runtime from the project's resolved language metadata.
    [[nodiscard]] core::Result<void> initialize_project_language_runtime() {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed || state_.status == ProjectStatus::closing)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed,
                                                     "Project is closed or closing"));
        if (decoder_ && decompiler_)
            return {};

        const auto& language_id = config_.primary_artifact.architecture_hint;
        if (!language_id.starts_with("x86:LE:64:")) {
            // Keep archives for other languages open and editable. Native lifting is enabled only when this runtime
            // has the matching compiled Sleigh resource; imported project data remains available regardless.
            telemetry::log(telemetry::Severity::warning, "migration",
                           "Native migration decompilation is unavailable for the imported language",
                           std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                      telemetry::Field{"recode.migration.language_id", language_id.substr(0U, 128U)}});
            state_.status = ProjectStatus::ready;
            return {};
        }
        if (config_.sleigh_specification.empty())
            config_.sleigh_specification =
                std::filesystem::path(SLEIGH_RUNTIME_SPECIFICATION_DIR) / "x86-64.sla";
        auto decoder = sleigh_service::SleighService::open(config_.sleigh_specification);
        if (!decoder)
            return std::unexpected(decoder.error());

        auto architecture = std::make_shared<core::ArchitectureDescription>();
        architecture->language_id = language_id;
        architecture->compiler_spec_id = config_.compiler_spec_hint;
        architecture->architecture_id = language_id;
        architecture->pointer_size = 8U;
        architecture->code_space = core::AddressSpaceId{"ram"};
        architecture->data_space = core::AddressSpaceId{"ram"};

        decoder_ = std::move(*decoder);
        architecture_ = std::move(architecture);
        decompiler_ = std::make_shared<decompiler_service::DecompilerService>(
            config_.sleigh_specification, std::static_pointer_cast<const core::contracts::IProjectQuery>(projection_),
            memory_read_handle_.load(std::memory_order_acquire), true);
        decoder_read_handle_.store(decoder_, std::memory_order_release);
        state_.status = ProjectStatus::ready;
        return {};
    }

    /// Loads the primary PE, materializes regions, decodes the entry body, and commits all state changes.
    [[nodiscard]] core::Result<LoadSummary> load_primary_binary() {
        if (config_.primary_artifact.format != "PE")
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::unsupported,
                "Migrated project inputs are authoritative and cannot be loaded through the PE loader"));
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.load", operation_id, telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        std::scoped_lock lock(mutex_);
        // Event drafts must pass through this session's coordinator so revision updates stay serialized.
        const auto commit_callback = [this](std::span<const core::events::EventDraft> drafts,
                                            std::optional<core::Revision> expected) {
            return commit_chunked(drafts, expected, {}, {}, true);
        };
        // Entry/export bodies use the decoder callback after the loader installs the project's Sleigh instance.
        const auto decode_entry_callback = [this](core::Address entry, const core::CorrelationId& correlation,
                                                  std::optional<core::Address> upper_bound) {
            return decode_entry(entry, correlation, upper_bound);
        };
        auto loaded = project_loading::PrimaryBinaryLoader::load(
            config_, state_, next_operation_, loader_, image_, decoder_, decompiler_, architecture_, projection_, span,
            object_store_, commit_callback, decode_entry_callback);
        // Publish a separate reader handle only after loading has fully installed the decoder used by RPC lookups.
        if (loaded)
            decoder_read_handle_.store(decoder_, std::memory_order_release);
        return loaded;
    }

    /// Starts analysis with the established complete native profile.
    [[nodiscard]] core::Result<AnalysisSummary> analyze() {
        return analyze_impl(std::nullopt);
    }

    /// Starts analysis with one caller-selected analyzer option profile.
    /// @param options Options that configure how this operation runs.
    [[nodiscard]] core::Result<AnalysisSummary> analyze(legacy::AnalysisOptions options) {
        return analyze_impl(std::move(options));
    }

    /// Runs the selected analyzer profile while forwarding best-effort progress to its RPC owner.
    /// @param options Effective native analyzer settings selected by the caller.
    /// @param progress_handler Callback for bounded analyzer and project-publication snapshots.
    [[nodiscard]] core::Result<AnalysisSummary>
    analyze(legacy::AnalysisOptions options, legacy::AnalysisProgressHandler progress_handler) {
        return analyze_impl(std::move(options), std::nullopt, true, std::move(progress_handler));
    }

    /// Runs the project analysis lifecycle and commits the selected analyzer results.
    /// @param selected_options Optional compatibility-profile settings selected by the caller.
    /// @param trigger_batch Optional new-event batch for native-only incremental scheduling.
    /// @param include_legacy_profile Whether this run also executes compatibility analyzers.
    /// @param progress_handler Best-effort observer for manual RPC analysis progress.
    [[nodiscard]] core::Result<AnalysisSummary>
    analyze_impl(std::optional<legacy::AnalysisOptions> selected_options,
                 std::optional<core::events::EventBatch> trigger_batch = std::nullopt,
                 bool include_legacy_profile = true,
                 legacy::AnalysisProgressHandler progress_handler = {}, std::stop_token task_stop = {}) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.analysis", operation_id, telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::unique_lock lock(mutex_);
        // The coordinator releases this mutex during native and legacy analysis, so one lifecycle status prevents a
        // second run from racing publication against the first run's pinned inputs.
        if (state_.status == ProjectStatus::analyzing) {
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict, "Another project analysis run is still active",
                "Wait for the current analysis run to finish before starting another run.");
            span.fail(error, "analysis_already_active");
            return std::unexpected(error);
        }
        if (state_.status == ProjectStatus::closing || state_.status == ProjectStatus::closed) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closing or closed",
                                                 "Open the project again before starting analysis.");
            span.fail(error, "project_closing");
            return std::unexpected(error);
        }
        {
            const std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            span.attribute("recode.analysis.automatic_scheduler.enabled", automatic_analysis_enabled_);
        }
        // The coordinator borrows this callback so every analysis mutation uses the session commit lane.
        const auto commit_callback = [this, &lock](std::span<const core::events::EventDraft> drafts,
                                                   std::optional<core::Revision> expected) {
            // The terminal-state guard can run during exception unwinding after analyzer work released this lane.
            if (!lock.owns_lock())
                lock.lock();
            return commit_chunked(drafts, expected);
        };
        const auto unlock_commit_lane = [&lock] {
            if (lock.owns_lock())
                lock.unlock();
        };
        const auto relock_commit_lane = [&lock] {
            if (!lock.owns_lock())
                lock.lock();
        };
        auto operation = std::make_shared<workers::OperationControl>();
        std::stop_callback task_cancellation_bridge{task_stop, [operation] { operation->request_cancel(); }};
        const auto memory_provider_factory = [this](std::shared_ptr<const core::contracts::IProjectQuery> query)
            -> std::shared_ptr<const core::contracts::IMemoryProvider> {
            return std::make_shared<ProjectMemoryProvider>(std::move(query), object_store_);
        };
        active_analysis_operation_ = operation;
        analysis_running_ = true;
        core::Result<AnalysisSummary> result = std::unexpected(
            core::Error::make(core::DiagnosticCode::unknown, "Analysis coordinator did not return a result"));
        try {
            result = project_analysis::AnalysisCoordinator::run(
                config_, state_, next_operation_, *log_, scheduler_, architecture_, projection_, decoder_,
                std::move(selected_options), operation_id, span, unlock_commit_lane, relock_commit_lane,
                commit_callback, memory_provider_factory, std::move(trigger_batch), include_legacy_profile, 0U, operation,
                std::move(progress_handler), object_store_, &legacy_pe_image_cache_,
                [this](core::Revision after, core::Revision through) {
                    return generated_source_events_only(after, through);
                });
        } catch (const std::exception& error) {
            if (!lock.owns_lock())
                lock.lock();
            span.exception("std.exception", error.what());
            result = std::unexpected(core::Error::make(
                core::DiagnosticCode::unknown, "Analysis coordinator raised an exception",
                std::string{error.what()}.substr(0U, 512U)));
        } catch (...) {
            if (!lock.owns_lock())
                lock.lock();
            span.exception("unknown", "Analysis coordinator raised a non-standard exception");
            result = std::unexpected(
                core::Error::make(core::DiagnosticCode::unknown, "Analysis coordinator raised a non-standard exception"));
        }
        analysis_running_ = false;
        active_analysis_operation_.reset();
        analysis_finished_.notify_all();
        // A failed attempt is retryable once the coordinator has returned and this caller again owns the session lane.
        if (!result && state_.status == ProjectStatus::analyzing)
            state_.status = ProjectStatus::ready;
        bool automatic_analysis_activated{};
        bool automatic_analysis_enabled_after_run{};
        if (include_legacy_profile && result) {
            // Do not schedule load deltas while the user's first full profile is still publishing its own changes.
            std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            if (!automatic_analysis_stopping_ && !automatic_analysis_enabled_) {
                automatic_analysis_enabled_ = true;
                automatic_analysis_activated = true;
            }
            automatic_analysis_enabled_after_run = automatic_analysis_enabled_;
        } else {
            const std::scoped_lock trigger_lock(automatic_analysis_mutex_);
            automatic_analysis_enabled_after_run = automatic_analysis_enabled_;
        }
        span.attribute("recode.analysis.automatic_scheduler.enabled_after_run", automatic_analysis_enabled_after_run);
        if (automatic_analysis_activated)
            telemetry::log(telemetry::Severity::info, "analysis",
                           "Automatic native delta analysis enabled after explicit analysis completed",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()}});
        // A manual pass may have overlapped a queued delta and caused that worker to defer its retained trigger batch.
        if (include_legacy_profile)
            schedule_pending_automatic_analysis();
        return result;
    }
    /// Prepares native decompilation for one function key and uses an imported snapshot when no native row exists.
    /// The request captures one immutable query revision and may outlive this method after worker admission.
    /// @param function Stable function identity whose entry point must resolve in the query or imported fallback.
    /// @param priority Scheduling priority assigned to the work.
    /// @param wait_for_capacity Whether submission waits for queue capacity before returning.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this native request.
    /// @param signature_override Optional ABI snapshot to keep local type edits from changing an inferred function
    /// prototype.
    /// @return A queued decompilation task, or a failed task when the current function is unavailable.
    [[nodiscard]] workers::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionKey function,
              workers::WorkPriority priority = workers::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt,
              std::optional<core::FunctionSnapshot> imported_function = std::nullopt) {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decompile.prepare", operation_id, telemetry::SpanKind::internal, "project"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.address", core::format_address(function.entry));
        span.attribute("recode.function.address_space", function.entry.space.name());
        span.attribute("recode.function.address_offset_hex", std::format("0x{:x}", function.entry.offset));
        span.attribute("recode.decompile.priority",
                       priority == workers::WorkPriority::interactive ? "interactive"
                       : priority == workers::WorkPriority::analysis  ? "analysis"
                                                                              : "background");
        span.attribute("recode.decompile.wait_for_capacity", wait_for_capacity);
        span.attribute("recode.decompile.signature_override", signature_override.has_value());
        // Capture the function and every later provider lookup from one revision so queued work cannot mix rows from
        // a later publication with the root snapshot selected here.
        const auto query_snapshot = projection_->pinned_snapshot();
        if (!query_snapshot) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "No immutable project query is available for decompilation");
            span.fail(error, "prepare_snapshot");
            return submit_error<core::Result<core::Decompilation>>(error);
        }
        const auto read_revision = query_snapshot->current_revision();
        auto current = query_snapshot->function_at(function.entry);
        // Migration snapshots live in the provider-neutral entity projection instead of one event per function.
        // RPC source materialization passes its selected immutable snapshot through this fallback.
        if (!current && imported_function && config_.primary_artifact.format != "PE")
            current = std::move(imported_function);
        if (!current || !decompiler_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "No decoded function/decompiler is available");
            span.fail(error, "prepare_snapshot");
            return submit_error<core::Result<core::Decompilation>>(error);
        }
        if (signature_override)
            current->signature = std::move(signature_override);
        core::contracts::DecompileRequest request;
        request.function = *current;
        apply_local_variable_overrides(request.function, std::move(local_variable_overrides));
        request.read_revision = read_revision;
        const auto request_memory = memory_read_handle_.load(std::memory_order_acquire);
        request.providers = core::contracts::ProviderContext{
            std::static_pointer_cast<const core::contracts::IPCodeDecoder>(decoder_),
            std::move(request_memory), query_snapshot, architecture_};
        request.providers.recover_existing_function_signature = config_.recover_existing_function_signature;
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.id", current->key.entity.value());
        span.attribute("recode.function.address", core::format_address(current->key.entry));
        span.attribute("recode.decompile.route", "runtime_worker_pool");
        try {
            auto submitted = workers_->submit(
                config_.id, priority,
                [service = decompiler_, request = std::move(request)](
                    workers::CancellationToken cancellation) mutable -> core::Result<core::Decompilation> {
                    // Runtime owns admission and cancellation; the domain service only runs captured immutable input.
                    if (cancellation.stop_requested())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::cancelled, "Decompilation was cancelled before native analysis"));
                    return service->decompile_now(request);
                },
                telemetry::capture_context(operation_id), wait_for_capacity);
            if (!submitted) {
                span.fail(submitted.error(), "worker_admission");
                throw std::runtime_error(submitted.error().message);
            }
            // Task admission is owned by the runtime pool, so this method returns before native work starts.
            span.result("queued");
            return std::move(*submitted);
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Decompilation submission threw a non-standard exception");
            throw;
        }
    }

    /// Queues decompilation for one complete function snapshot while preferring any newer canonical project row.
    /// @param function Immutable function snapshot selected by the project or imported migration projection.
    /// @param priority Scheduling class assigned to the native decompilation.
    /// @param wait_for_capacity Whether submission waits for bounded worker-queue capacity.
    /// @param local_variable_overrides Function-scoped local type selections applied only to this native request.
    /// @param signature_override Optional ABI snapshot that preserves an inferred prototype during local type edits.
    /// @return A queued decompilation task, or a failed task when the snapshot or native services are unavailable.
    [[nodiscard]] workers::Task<core::Result<core::Decompilation>>
    decompile(core::FunctionSnapshot function,
              workers::WorkPriority priority = workers::WorkPriority::interactive,
              bool wait_for_capacity = false,
              std::vector<core::VariableDescription> local_variable_overrides = {},
              std::optional<core::FunctionSignature> signature_override = std::nullopt) {
        auto key = function.key;
        return decompile(std::move(key), priority, wait_for_capacity, std::move(local_variable_overrides),
                         std::move(signature_override), std::move(function));
    }

    /// Decompiles function snapshots in bounded worker-pool waves and preserves their input order.
    /// Each consumer span is valid only during its callback, so no project-sized result vector is retained.
    /// @param functions Immutable function snapshots to decompile as one batch.
    /// @param consume_wave Callback receiving the first input index and one bounded result span.
    /// @return Success after all waves are consumed, or a submission, worker, or consumer diagnostic.
    [[nodiscard]] core::Result<void> decompile_batch(std::span<const core::FunctionSnapshot> functions,
                                                     const core::contracts::DecompilationBatchConsumer& consume_wave) {
        telemetry::Span span{"project.decompile.batch", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size()));
        if (functions.empty()) {
            span.result("empty");
            return {};
        }
        if (!consume_wave) {
            span.fail("Batch result consumer is unavailable");
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Batch decompilation requires a result consumer"));
        }
        const auto wave_size = std::max<std::size_t>(1, std::min(workers_->worker_count(), workers_->queue_capacity()));
        span.attribute("recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size));
        std::size_t non_complete_count{};
        std::array<std::size_t, 4> status_counts{};
        std::size_t returned_error_count{};
        std::size_t task_exception_count{};
        std::size_t submission_exception_count{};
        std::size_t consumer_failure_count{};
        double consume_wave_duration_ms{};
        std::uint64_t aggregate_c_output_bytes{};
        std::uint64_t aggregate_high_pcode_bytes{};
        std::uint64_t aggregate_control_flow_bytes{};
        std::uint64_t aggregate_instruction_count{};
        std::uint64_t aggregate_markup_node_count{};
        std::uint64_t aggregate_warning_record_count{};
        std::uint64_t aggregate_warning_comment_count{};
        std::uint64_t aggregate_error_count{};
        std::size_t functions_with_warnings{};
        std::size_t functions_with_errors{};
        std::uint64_t maximum_function_c_output_bytes{};
        bool aggregate_size_saturated{};
        const auto add_saturated = [&aggregate_size_saturated](std::uint64_t& total, std::uint64_t increment) {
            if (increment > std::numeric_limits<std::uint64_t>::max() - total) {
                total = std::numeric_limits<std::uint64_t>::max();
                aggregate_size_saturated = true;
            } else {
                total += increment;
            }
        };
        std::string failure_stage{"none"};
        const auto status_index = [](core::DecompilationStatus status) {
            switch (status) {
                case core::DecompilationStatus::complete:
                    return 0U;
                case core::DecompilationStatus::timeout:
                    return 1U;
                case core::DecompilationStatus::cancelled:
                    return 2U;
                case core::DecompilationStatus::failed:
                    return 3U;
            }
            return 3U;
        };
        for (std::size_t offset = 0; offset < functions.size(); offset += wave_size) {
            const auto count = std::min(wave_size, functions.size() - offset);
            std::vector<workers::Task<core::Result<core::Decompilation>>> tasks;
            tasks.reserve(count);
            std::optional<core::Error> submission_error;
            for (std::size_t index = 0; index < count; ++index) {
                try {
                    tasks.push_back(
                        decompile(functions[offset + index], workers::WorkPriority::background, true));
                } catch (const std::exception& error) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    ++submission_exception_count;
                    failure_stage = "submission_exception";
                    break;
                } catch (...) {
                    submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Batch decompilation could not queue a worker task");
                    ++submission_exception_count;
                    failure_stage = "submission_exception";
                    break;
                }
            }
            std::vector<core::Result<core::Decompilation>> wave_results;
            wave_results.reserve(tasks.size());
            for (const auto& task : tasks) {
                try {
                    auto result = task.get();
                    if (!result) {
                        ++returned_error_count;
                        if (failure_stage == "none")
                            failure_stage = "task_returned_error";
                    }
                    if (!result && !submission_error)
                        submission_error = result.error();
                    wave_results.push_back(std::move(result));
                } catch (const std::exception& error) {
                    ++task_exception_count;
                    if (failure_stage == "none")
                        failure_stage = "task_exception";
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable, error.what());
                    wave_results.push_back(std::unexpected(*submission_error));
                } catch (...) {
                    ++task_exception_count;
                    if (failure_stage == "none")
                        failure_stage = "task_exception";
                    if (!submission_error)
                        submission_error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "Batch decompilation worker raised an unknown exception");
                    wave_results.push_back(std::unexpected(*submission_error));
                }
            }
            // Shared futures retain their results until destruction, so release them before conversion/output work.
            tasks.clear();
            if (submission_error) {
                span.attribute("recode.decompiler.batch.failure_stage", failure_stage);
                span.attribute("recode.decompiler.batch.returned_error_count",
                               static_cast<std::int64_t>(returned_error_count));
                span.attribute("recode.decompiler.batch.task_exception_count",
                               static_cast<std::int64_t>(task_exception_count));
                span.attribute("recode.decompiler.batch.submission_exception_count",
                               static_cast<std::int64_t>(submission_exception_count));
                span.fail(*submission_error, failure_stage);
                return std::unexpected(std::move(*submission_error));
            }
            std::vector<core::Decompilation> completed_wave;
            completed_wave.reserve(wave_results.size());
            for (auto& result : wave_results) {
                completed_wave.push_back(std::move(*result));
                const auto& decompilation = completed_wave.back();
                ++status_counts[status_index(decompilation.status)];
                add_saturated(aggregate_c_output_bytes, decompilation.c_source.size());
                add_saturated(aggregate_high_pcode_bytes, decompilation.high_pcode.size());
                add_saturated(aggregate_control_flow_bytes, decompilation.control_flow_text.size());
                add_saturated(aggregate_instruction_count, decompilation.raw_instructions.size());
                add_saturated(aggregate_markup_node_count, decompilation.markup_nodes.size());
                add_saturated(aggregate_warning_record_count, decompilation.output_warning_record_count);
                add_saturated(aggregate_warning_comment_count, decompilation.output_warning_comment_count);
                add_saturated(aggregate_error_count, decompilation.output_error_count);
                maximum_function_c_output_bytes =
                    std::max<std::uint64_t>(maximum_function_c_output_bytes, decompilation.c_source.size());
                functions_with_warnings += static_cast<std::size_t>(decompilation.output_warning_comment_count != 0U);
                functions_with_errors += static_cast<std::size_t>(decompilation.output_error_count != 0U);
                if (decompilation.status != core::DecompilationStatus::complete)
                    ++non_complete_count;
            }
            const auto consume_started_at = std::chrono::steady_clock::now();
            auto consumed = consume_wave(offset, completed_wave);
            consume_wave_duration_ms +=
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - consume_started_at)
                    .count();
            if (!consumed) {
                ++consumer_failure_count;
                failure_stage = "consume_wave";
                span.attribute("recode.decompiler.batch.failure_stage", failure_stage);
                span.fail(consumed.error(), failure_stage);
                return std::unexpected(consumed.error());
            }
        }
        span.attribute("recode.decompiler.batch_completed_count", static_cast<std::int64_t>(functions.size()));
        span.attribute("recode.decompiler.batch_non_complete_count", static_cast<std::int64_t>(non_complete_count));
        span.attribute("recode.decompiler.batch_status.complete_count", static_cast<std::int64_t>(status_counts[0]));
        span.attribute("recode.decompiler.batch_status.timeout_count", static_cast<std::int64_t>(status_counts[1]));
        span.attribute("recode.decompiler.batch_status.cancelled_count", static_cast<std::int64_t>(status_counts[2]));
        span.attribute("recode.decompiler.batch_status.failed_count", static_cast<std::int64_t>(status_counts[3]));
        span.attribute("recode.decompiler.batch.returned_error_count",
                       static_cast<std::int64_t>(returned_error_count));
        span.attribute("recode.decompiler.batch.task_exception_count",
                       static_cast<std::int64_t>(task_exception_count));
        span.attribute("recode.decompiler.batch.submission_exception_count",
                       static_cast<std::int64_t>(submission_exception_count));
        span.attribute("recode.decompiler.batch.consumer_failure_count",
                       static_cast<std::int64_t>(consumer_failure_count));
        span.attribute("recode.decompiler.batch.consume_wave_duration_ms", consume_wave_duration_ms);
        span.attribute("recode.decompiler.batch.aggregate_c_output_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_c_output_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_high_pcode_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_high_pcode_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_control_flow_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_control_flow_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_instruction_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_instruction_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_markup_node_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_markup_node_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_warning_record_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_record_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_warning_comment_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_comment_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_error_count",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_error_count,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.functions_with_warnings",
                       static_cast<std::int64_t>(functions_with_warnings));
        span.attribute("recode.decompiler.batch.functions_with_errors",
                       static_cast<std::int64_t>(functions_with_errors));
        span.attribute("recode.decompiler.batch.maximum_function_c_output_bytes",
                       static_cast<std::int64_t>(std::min<std::uint64_t>(maximum_function_c_output_bytes,
                                                                         std::numeric_limits<std::int64_t>::max())));
        span.attribute("recode.decompiler.batch.aggregate_size_saturated", aggregate_size_saturated);
        span.result(non_complete_count == 0 ? "completed" : "completed_with_non_complete_results");
        telemetry::log(
            telemetry::Severity::info, "decompiler", "Function decompilation batch returned all function results",
            std::array{
                telemetry::Field{"recode.decompiler.batch_function_count", static_cast<std::int64_t>(functions.size())},
                telemetry::Field{"recode.decompiler.batch_wave_size", static_cast<std::int64_t>(wave_size)},
                telemetry::Field{"recode.decompiler.batch_non_complete_count",
                                 static_cast<std::int64_t>(non_complete_count)},
                telemetry::Field{"recode.decompiler.batch_status.complete_count",
                                 static_cast<std::int64_t>(status_counts[0])},
                telemetry::Field{"recode.decompiler.batch_status.timeout_count",
                                 static_cast<std::int64_t>(status_counts[1])},
                telemetry::Field{"recode.decompiler.batch_status.cancelled_count",
                                 static_cast<std::int64_t>(status_counts[2])},
                telemetry::Field{"recode.decompiler.batch_status.failed_count",
                                 static_cast<std::int64_t>(status_counts[3])},
                telemetry::Field{"recode.decompiler.batch.consume_wave_duration_ms", consume_wave_duration_ms},
                telemetry::Field{"recode.decompiler.batch.aggregate_c_output_bytes",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_c_output_bytes,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.aggregate_warning_comment_count",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_warning_comment_count,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.aggregate_error_count",
                                 static_cast<std::int64_t>(std::min<std::uint64_t>(aggregate_error_count,
                                                                                   std::numeric_limits<std::int64_t>::max()))},
                telemetry::Field{"recode.decompiler.batch.functions_with_warnings",
                                 static_cast<std::int64_t>(functions_with_warnings)},
                telemetry::Field{"recode.decompiler.batch.functions_with_errors",
                                 static_cast<std::int64_t>(functions_with_errors)}});
        return {};
    }

    /// Executes the command contract through the same project commit lane used by facade calls.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle(const core::contracts::CommandRequest& request) override {
        telemetry::Span span{"command.handle", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "project"};
        const auto command_kind = core::contracts::command_kind_name(request.payload);
        span.attribute("recode.project.id", request.project.value());
        span.attribute("recode.command.id", request.id.value());
        span.attribute("recode.command.correlation_id", request.correlation.value());
        span.attribute("recode.command.kind", command_kind);
        if (request.causation)
            span.attribute("recode.command.causation_id", request.causation->value());
        if (request.expected_revision)
            span.attribute("recode.command.expected_revision",
                           static_cast<std::int64_t>(request.expected_revision->value));
        try {
            auto response = std::visit([&](const auto& command) { return handle_command(command, request); },
                                       request.payload);
            if (!response) {
                span.fail(response.error(), "command_execution");
                telemetry::log_diagnostic(telemetry::Severity::warning, "project", "command_execution",
                                          response.error());
                return std::unexpected(response.error());
            }
            const auto status = core::contracts::command_status_name(response->status);
            span.attribute("recode.command.status", status);
            span.attribute("recode.command.appended_event_count",
                           static_cast<std::int64_t>(response->appended_events.size()));
            span.attribute("recode.command.diagnostic_count", static_cast<std::int64_t>(response->diagnostics.size()));
            if (response->committed_revision)
                span.attribute("recode.command.committed_revision",
                               static_cast<std::int64_t>(response->committed_revision->value));
            span.result(status);
            const auto severity = response->status == core::contracts::CommandStatus::failed ||
                                          response->status == core::contracts::CommandStatus::rejected
                                      ? telemetry::Severity::warning
                                  : response->appended_events.empty() ? telemetry::Severity::debug
                                                                      : telemetry::Severity::info;
            std::vector<telemetry::Field> completion_fields{
                telemetry::Field{"recode.project.id", request.project.value()},
                telemetry::Field{"recode.command.id", request.id.value()},
                telemetry::Field{"recode.command.kind", std::string{command_kind}},
                telemetry::Field{"recode.command.status", std::string{status}},
                telemetry::Field{"recode.command.appended_event_count",
                                 static_cast<std::int64_t>(response->appended_events.size())},
                telemetry::Field{"recode.command.diagnostic_count",
                                 static_cast<std::int64_t>(response->diagnostics.size())}};
            if (response->committed_revision)
                completion_fields.emplace_back(telemetry::Field{
                    "recode.command.committed_revision", static_cast<std::int64_t>(response->committed_revision->value)});
            telemetry::log(severity, "project", "Typed project command completed", completion_fields);
            return response;
        } catch (const std::exception& error) {
            span.exception("std.exception", error.what());
            throw;
        } catch (...) {
            span.exception("unknown", "Typed command handler threw a non-standard exception");
            throw;
        }
    }

private:
    /// Constructs a session from already-open infrastructure components.
    /// @param config Durable project configuration used to open the session.
    /// @param workers Shared worker pool used to schedule asynchronous work.
    /// @param bus Event bus shared by the project sessions.
    /// @param log Append-only event log that persists project changes.
    /// @param object_store Immutable project objects referenced by durable listing chunk events.
    /// @param projection_store SQLite projection store used by the project commit coordinator.
    /// @param projection Projection that receives committed event state.
    /// @param task_queue Durable runtime task store recovered only after the event/projection state is open.
    /// @param dependency_index Durable artifact and dependency index stored beside task state.
    ProjectSession(ProjectConfig config, std::shared_ptr<workers::WorkerPool> workers,
                   std::shared_ptr<event_bus::EventBus> bus, std::shared_ptr<event_store::AppendOnlyLog> log,
                   std::shared_ptr<storage_objects::ObjectStore> object_store,
                   std::shared_ptr<storage::SqliteProjectionStore> projection_store,
                   std::shared_ptr<projections::SoftwareModelProjection> projection,
                   std::shared_ptr<task_queue::SqliteTaskQueue> task_queue,
                   std::shared_ptr<decompilation_index::SqliteDependencyIndex> dependency_index)
        : config_(std::move(config)), workers_(std::move(workers)), bus_(std::move(bus)), log_(std::move(log)),
          object_store_(std::move(object_store)), projection_store_(std::move(projection_store)),
          projection_(std::move(projection)), task_queue_(std::move(task_queue)),
          dependency_index_(std::move(dependency_index)),
          runtime_session_id_(project_session_detail::make_runtime_session_id()),
          coordinator_(log_, projection_, projection_store_, bus_),
          analyzer_registry_(std::make_shared<recode::runtime::analysis::AnalyzerRegistry>()),
          scheduler_(analyzer_registry_, workers_) {
        memory_read_handle_.store(
            std::make_shared<ProjectMemoryProvider>(
                std::static_pointer_cast<const core::contracts::IProjectQuery>(projection_), object_store_),
            std::memory_order_release);
        automatic_analysis_enabled_ = config_.automatic_analysis_enabled;
    }

    /// Builds the stable event trigger index and subscribes only after recovery and migration have completed.
    /// @return Success after the project-scoped subscription is installed, or the registry validation error.
    [[nodiscard]] core::Result<void> subscribe_to_automatic_analysis() {
        telemetry::Span span{"project.analysis.trigger_subscription", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        const auto ordered = analyzer_registry_->ordered();
        // A broken prerequisite graph must keep the session from opening with silent or partial automatic coverage.
        if (!ordered) {
            span.fail("Automatic analysis trigger registry is invalid");
            return std::unexpected(ordered.error());
        }
        for (const auto& analyzer : *ordered)
            automatic_analysis_trigger_index_.add(analyzer.descriptor);

        // The event bus retains only a weak capture so a subscriber cannot keep a closed project alive.
        const std::weak_ptr<ProjectSession> weak_session = weak_from_this();
        automatic_analysis_subscription_ = bus_->subscribe(
            config_.id, [weak_session](const core::events::EventEnvelope& event) {
                if (const auto session = weak_session.lock())
                    session->accept_automatic_analysis_event(event);
            });
        span.attribute("recode.analysis.automatic_scheduler.enabled", automatic_analysis_enabled_);
        span.result(automatic_analysis_enabled_ ? "enabled" : "deferred_until_explicit_analysis");
        return {};
    }

    /// Coalesces a newly committed envelope into the bounded automatic-analysis mailbox.
    /// @param event One committed event envelope delivered after durable append and projection application.
    void accept_automatic_analysis_event(const core::events::EventEnvelope& event) {
        bool trigger_overflow{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // Unsubscribe cannot retract callbacks already copied for delivery, so close wins at the mailbox boundary.
            if (automatic_analysis_stopping_ || !automatic_analysis_enabled_)
                return;

            // Project commits are serialized, so the global sequence is a compact at-least-once delivery cursor.
            if (event.global_sequence > automatic_analysis_last_seen_sequence_) {
                automatic_analysis_last_seen_sequence_ = event.global_sequence;
                if (!automatic_analysis_trigger_index_.triggered(std::span{&event, 1U}).empty()) {
                    automatic_analysis_last_trigger_sequence_ = event.global_sequence;
                    const auto event_payload_size = event.payload.size();
                    if (automatic_analysis_pending_events_.size() < maximum_automatic_analysis_pending_events &&
                        event_payload_size <= maximum_automatic_analysis_pending_payload_bytes -
                                                  automatic_analysis_pending_payload_bytes_) {
                        automatic_analysis_pending_events_.push_back(event);
                        automatic_analysis_pending_payload_bytes_ += event_payload_size;
                    } else {
                        // A full-history native refresh is safer than silently dropping a causative trigger.
                        automatic_analysis_pending_events_.clear();
                        automatic_analysis_pending_payload_bytes_ = 0U;
                        automatic_analysis_full_refresh_required_ = true;
                        trigger_overflow = true;
                    }
                }
            }
        }
        if (trigger_overflow)
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis trigger mailbox overflowed; a full native refresh was retained",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.analysis.pending_event_limit",
                                                       static_cast<std::int64_t>(
                                                           maximum_automatic_analysis_pending_events)}});
        schedule_pending_automatic_analysis();
    }

    /// Turns the bounded event mailbox into one durable task on the project's serial analysis lane.
    void schedule_pending_automatic_analysis() {
        core::events::EventBatch batch;
        bool full_refresh{};
        std::uint64_t through_sequence{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // Only one durable task owns the lane; arrivals during it remain coalesced in the mailbox.
            if (automatic_analysis_stopping_ || automatic_analysis_worker_scheduled_ ||
                (automatic_analysis_pending_events_.empty() && !automatic_analysis_full_refresh_required_))
                return;
            automatic_analysis_worker_scheduled_ = true;
            full_refresh = std::exchange(automatic_analysis_full_refresh_required_, false);
            if (full_refresh) {
                // A current-state refresh subsumes this mailbox prefix without storing a project-sized event list.
                automatic_analysis_pending_events_.clear();
                automatic_analysis_pending_payload_bytes_ = 0U;
            } else {
                batch.events.swap(automatic_analysis_pending_events_);
                automatic_analysis_pending_payload_bytes_ = 0U;
            }
            through_sequence = automatic_analysis_last_trigger_sequence_;
        }

        auto enqueued = enqueue_automatic_analysis_task(full_refresh, batch.events, through_sequence);
        if (!enqueued) {
            bool retry_after_newer_triggers{};
            {
                std::scoped_lock lock(automatic_analysis_mutex_);
                automatic_analysis_worker_scheduled_ = false;
                if (full_refresh) {
                    automatic_analysis_full_refresh_required_ = true;
                } else {
                    std::size_t restored_payload_bytes{};
                    for (const auto& event : batch.events)
                        restored_payload_bytes += event.payload.size();
                    if (automatic_analysis_pending_events_.size() + batch.events.size() <=
                            maximum_automatic_analysis_pending_events &&
                        restored_payload_bytes <= maximum_automatic_analysis_pending_payload_bytes -
                                                      automatic_analysis_pending_payload_bytes_) {
                        automatic_analysis_pending_events_.insert(automatic_analysis_pending_events_.begin(),
                                                                  std::make_move_iterator(batch.events.begin()),
                                                                  std::make_move_iterator(batch.events.end()));
                        automatic_analysis_pending_payload_bytes_ += restored_payload_bytes;
                    } else {
                        automatic_analysis_pending_events_.clear();
                        automatic_analysis_pending_payload_bytes_ = 0U;
                        automatic_analysis_full_refresh_required_ = true;
                    }
                }
                retry_after_newer_triggers = !automatic_analysis_stopping_ &&
                                             automatic_analysis_last_trigger_sequence_ > through_sequence;
            }
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis task admission failed; its bounded trigger scope was retained",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.error.code", static_cast<std::int64_t>(
                                                                               enqueued.error().code)}});
            if (retry_after_newer_triggers)
                schedule_pending_automatic_analysis();
            return;
        }
        if (enqueued->status == "completed") {
            // A stable event-ID task already completed; its trigger facts are satisfied idempotently.
            finish_automatic_analysis_task(enqueued->task_id);
            return;
        }
        analysis_dispatcher_->wake();
    }

    /// Restores one terminally failed automatic task's trigger scope for a later event or manual retry.
    /// @param task_id Durable task identity whose in-memory admission marker is cleared.
    /// @param full_refresh Whether the failed task represented current-state rather than event-scoped work.
    /// @param batch Trigger envelopes that the task could not commit.
    /// @param through_sequence Latest trigger sequence covered by that task.
    /// @param payload_valid False when durable task input was corrupt; recover conservatively with a full refresh.
    void restore_failed_automatic_analysis_task(std::int64_t task_id, bool full_refresh,
                                                core::events::EventBatch batch, std::uint64_t through_sequence,
                                                bool payload_valid) {
        bool retry_after_newer_triggers{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            if (automatic_analysis_active_task_id_ == task_id)
                automatic_analysis_active_task_id_.reset();
            automatic_analysis_worker_scheduled_ = false;
            if (full_refresh || !payload_valid) {
                automatic_analysis_full_refresh_required_ = true;
                automatic_analysis_pending_events_.clear();
                automatic_analysis_pending_payload_bytes_ = 0U;
            } else {
                std::size_t restored_payload_bytes{};
                for (const auto& event : batch.events)
                    restored_payload_bytes += event.payload.size();
                if (automatic_analysis_pending_events_.size() + batch.events.size() <=
                        maximum_automatic_analysis_pending_events &&
                    restored_payload_bytes <= maximum_automatic_analysis_pending_payload_bytes -
                                                  automatic_analysis_pending_payload_bytes_) {
                    automatic_analysis_pending_events_.insert(automatic_analysis_pending_events_.begin(),
                                                              std::make_move_iterator(batch.events.begin()),
                                                              std::make_move_iterator(batch.events.end()));
                    automatic_analysis_pending_payload_bytes_ += restored_payload_bytes;
                } else {
                    automatic_analysis_pending_events_.clear();
                    automatic_analysis_pending_payload_bytes_ = 0U;
                    automatic_analysis_full_refresh_required_ = true;
                }
            }
            automatic_analysis_last_seen_sequence_ = std::max(automatic_analysis_last_seen_sequence_, through_sequence);
            automatic_analysis_last_trigger_sequence_ =
                std::max(automatic_analysis_last_trigger_sequence_, through_sequence);
            retry_after_newer_triggers = !automatic_analysis_stopping_ &&
                                         automatic_analysis_last_trigger_sequence_ > through_sequence;
        }
        if (retry_after_newer_triggers)
            schedule_pending_automatic_analysis();
    }

    /// Marks one successful durable automatic analysis task complete and admits any newer mailbox events.
    /// @param task_id Durable task identity whose analysis scope has committed.
    void finish_automatic_analysis_task(std::int64_t task_id) {
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            if (automatic_analysis_active_task_id_ == task_id)
                automatic_analysis_active_task_id_.reset();
            automatic_analysis_worker_scheduled_ = false;
        }
        schedule_pending_automatic_analysis();
    }

    /// Runs one durable automatic delta task through the same coordinator and mutation lane as full profiles.
    /// @param task Queue row containing only event IDs or an all-current-state marker.
    /// @param stop Durable queue cancellation signal.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_automatic_analysis_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.analysis_delta", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.task.attempt", static_cast<std::int64_t>(task.attempt_count));
        if (task.queue_name != "analysis" || task.task_kind != "analysis_delta")
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Analysis lane received an unsupported delta task"));

        bool full_refresh{};
        std::uint64_t through_sequence{};
        core::events::EventBatch batch;
        std::vector<core::EventId> event_ids;
        bool payload_valid{};
        try {
            const auto payload = nlohmann::json::parse(task.payload_json);
            if (!payload.is_object() || payload.value("version", 0U) != 1U ||
                !payload.contains("fullRefresh") || !payload.at("fullRefresh").is_boolean() ||
                !payload.contains("throughSequence") || !payload.at("throughSequence").is_number_unsigned() ||
                !payload.contains("eventIds") || !payload.at("eventIds").is_array())
                throw std::invalid_argument("Automatic analysis task payload is malformed");
            full_refresh = payload.at("fullRefresh").get<bool>();
            through_sequence = payload.at("throughSequence").get<std::uint64_t>();
            const auto& ids_json = payload.at("eventIds");
            if ((full_refresh && !ids_json.empty()) ||
                (!full_refresh && (ids_json.empty() ||
                                   ids_json.size() > core::contracts::maximum_event_read_batch_event_count)))
                throw std::invalid_argument("Automatic analysis task event-ID count is invalid");
            event_ids.reserve(ids_json.size());
            for (const auto& id : ids_json) {
                if (!id.is_string() || id.get_ref<const std::string&>().empty())
                    throw std::invalid_argument("Automatic analysis task contains an invalid event ID");
                event_ids.emplace_back(id.get<std::string>());
            }
            if (!full_refresh) {
                const auto resolved = log_->read_events(config_.id, event_ids);
                if (!resolved)
                    throw std::runtime_error(resolved.error().message);
                if (resolved->size() != event_ids.size())
                    throw std::invalid_argument("Automatic analysis task references missing event records");
                batch.events = *resolved;
                std::uint64_t previous_sequence{};
                for (const auto& event : batch.events) {
                    if (event.project != config_.id || event.global_sequence <= previous_sequence ||
                        event.global_sequence > through_sequence ||
                        automatic_analysis_trigger_index_.triggered(std::span{&event, 1U}).empty())
                        throw std::invalid_argument("Automatic analysis task contains an invalid trigger scope");
                    previous_sequence = event.global_sequence;
                }
                if (batch.events.back().global_sequence != through_sequence)
                    throw std::invalid_argument("Automatic analysis task sequence boundary does not match its events");
            }
            payload_valid = true;
        } catch (const std::exception& error) {
            const auto failure = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                   "Automatic analysis task payload is invalid", error.what());
            restore_failed_automatic_analysis_task(task.task_id, full_refresh, std::move(batch), through_sequence,
                                                   payload_valid);
            span.fail(failure, "decode_task_payload");
            return std::unexpected(failure);
        }

        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            automatic_analysis_worker_scheduled_ = true;
            automatic_analysis_active_task_id_ = task.task_id;
        }

        if (stop.stop_requested())
            return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                     "Automatic analysis task was cancelled"));
        span.attribute("recode.analysis.full_refresh", full_refresh);
        span.attribute("recode.analysis.trigger_event_count", static_cast<std::int64_t>(batch.events.size()));
        span.attribute("recode.analysis.through_sequence", static_cast<std::int64_t>(through_sequence));
        auto trigger_batch = full_refresh ? std::optional<core::events::EventBatch>{}
                                          : std::optional<core::events::EventBatch>{std::move(batch)};
        const auto analyzed = analyze_impl(std::nullopt, std::move(trigger_batch), false, {}, stop);
        if (!analyzed) {
            const auto& error = analyzed.error();
            const bool retryable = error.code != core::DiagnosticCode::invalid_argument &&
                                   error.code != core::DiagnosticCode::unsupported &&
                                   error.code != core::DiagnosticCode::generation_failed;
            const bool terminal_failure = !retryable || task.attempt_count >= 5U;
            if (terminal_failure) {
                // The task queue handles transient retries; terminal failures return their bounded scope to the
                // mailbox for the next causative event or explicit full profile to retry.
                core::events::EventBatch restore_batch;
                bool restore_payload_valid = full_refresh || payload_valid;
                if (!full_refresh && payload_valid) {
                    const auto resolved = log_->read_events(config_.id, event_ids);
                    if (resolved)
                        restore_batch.events = std::move(*resolved);
                    else
                        restore_payload_valid = false;
                }
                restore_failed_automatic_analysis_task(task.task_id, full_refresh, std::move(restore_batch),
                                                       through_sequence, restore_payload_valid);
            }
            span.fail(error, terminal_failure ? "terminal_delta_failure" : "delta_retry_scheduled");
            return std::unexpected(error);
        }

        span.attribute("recode.project.revision", static_cast<std::int64_t>(analyzed->committed_revision.value));
        span.result("completed");
        finish_automatic_analysis_task(task.task_id);
        return task_queue::TaskHandlerResult{"analysis-revision:" +
                                                 std::to_string(analyzed->committed_revision.value),
                                             false};
    }

    /// Durably queues bounded function refresh pages behind a gate before the matching event-log append.
    /// @param current_revision Event-log revision checked by the coordinator before invoking this hook.
    /// @param drafts Mutation events whose dependency keys are being invalidated.
    /// @param refresh_keys Exact entity keys whose indexed function users need refresh work.
    /// @param direct_refresh_functions Functions changed directly, even when no reverse dependency edge exists.
    /// @param gate_batch_id Shared gate identity later released at append failure or projection visibility.
    /// @return Success after every affected page is durable, or an error that aborts the event append.
    [[nodiscard]] core::Result<void>
    prepare_mutation_refresh(core::Revision current_revision, std::span<const core::events::EventDraft> drafts,
                             const std::vector<decompilation_index::DependencyKey>& refresh_keys,
                             const std::vector<std::string>& direct_refresh_functions,
                             const std::shared_ptr<std::optional<std::int64_t>>& gate_batch_id,
                             project_session_detail::DurableTaskOptions task_options, std::int32_t priority,
                             bool defer_until_initial_backfill,
                             const std::function<void(std::span<const std::string>)>& on_functions_queued = {},
                             bool restart_existing_tasks = false, std::uint64_t source_overlay_revision = 0U,
                             const std::vector<core::SourceFileIdentity>& include_file_seeds = {},
                             const std::vector<core::SourceFileIdentity>& source_file_regeneration_seeds = {},
                             bool regenerate_masm_companions = true, bool parallel_masm_companions = true,
                             bool retry_completed_missing_function_artifacts = false) {
        telemetry::Span span{"project.mutation_refresh.enqueue", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.mutation.refresh.dependency_key_count", static_cast<std::int64_t>(refresh_keys.size()));
        span.attribute("recode.mutation.refresh.include_file_seed_count",
                       static_cast<std::int64_t>(include_file_seeds.size()));
        span.attribute("recode.mutation.refresh.source_file_regeneration_seed_count",
                       static_cast<std::int64_t>(source_file_regeneration_seeds.size()));
        span.attribute("recode.mutation.refresh.regenerate_masm_companions", regenerate_masm_companions);
        span.attribute("recode.mutation.refresh.parallel_masm_companions", parallel_masm_companions);
        span.attribute("recode.task_queue.activation_requested",
                       decompilation_activation_requested_.load(std::memory_order_acquire));
        span.attribute("recode.task_queue.initial_backfill_ready",
                       initial_decompilation_backfill_ready_.load(std::memory_order_acquire));
        span.attribute("recode.task_queue.decompilation_dispatch_enabled",
                       decompilation_dispatch_enabled_.load(std::memory_order_acquire));
        span.attribute("recode.source.generated_project_headers_published",
                       generated_project_headers_published_.load(std::memory_order_acquire));
        if (!task_queue_ || !dependency_index_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Project runtime task storage is unavailable",
                "Reopen the project after restoring write access to its runtime.sqlite sidecar."));
        task_options.source_overlay_revision = source_overlay_revision;
        if (defer_until_initial_backfill && config_.defer_task_dispatch_until_callbacks_registered &&
            !initial_decompilation_backfill_ready_.load(std::memory_order_acquire) &&
            direct_refresh_functions.empty() && include_file_seeds.empty() &&
            source_file_regeneration_seeds.empty()) {
            // Startup analyzer commits are already represented by the final-state backfill; queuing each transient
            // revision would create stale generations before the deferred dispatcher is allowed to claim work. Keep
            // explicit source-file and include seeds moving: unlike function coverage, the file index has no project
            // backfill that would recover a dropped owner or include-path mutation after startup.
            span.attribute("recode.mutation.refresh.deferred_until_initial_backfill", true);
            span.result("deferred_to_initial_backfill");
            return {};
        }
        constexpr auto sqlite_maximum = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        if (drafts.size() > sqlite_maximum - current_revision.value)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Mutation target revision exceeds the durable queue range"));
        const auto target_revision = current_revision.value + drafts.size();
        const bool needs_dependency_lookup = !refresh_keys.empty();
        bool indexed_lookup_available{};
        if (needs_dependency_lookup) {
            const auto coverage = dependency_index_->coverage();
            if (!coverage) {
                span.fail(coverage.error(), "read_dependency_coverage");
                return std::unexpected(coverage.error());
            }
            const auto backfill = dependency_index_->backfill_progress();
            if (!backfill) {
                span.fail(backfill.error(), "read_dependency_backfill_progress");
                return std::unexpected(backfill.error());
            }
            const bool registry_initialized = backfill->has_value() &&
                                              backfill->value().registry_initialized &&
                                              backfill->value().extractor_version ==
                                                  project_session_detail::dependency_extractor_version;
            // Per-function reverse edges are useful as soon as any artifact has been indexed; waiting for a complete
            // project registry would miss edits made during startup. The active backfill already queues unprocessed
            // or incomplete functions, while this fan-out covers the indexed functions immediately.
            indexed_lookup_available = coverage->indexed_revision <= current_revision.value;
            span.attribute("recode.dependency.coverage.complete", coverage->complete);
            span.attribute("recode.dependency.coverage.registry_initialized", registry_initialized);
            span.attribute("recode.dependency.coverage.indexed_revision",
                           static_cast<std::int64_t>(coverage->indexed_revision));
        }

        const auto ensure_gate = [&]() -> core::Result<void> {
            if (*gate_batch_id)
                return {};
            const auto gate = task_queue_->create_gated_batch(runtime_session_id_, target_revision);
            if (!gate)
                return std::unexpected(gate.error());
            *gate_batch_id = *gate;
            return {};
        };
        const auto abort_preappend = [&](const core::Error& error) -> core::Result<void> {
            if (*gate_batch_id) {
                // Any pages inserted before a later page failed are redundant because their event never appended.
                if (const auto released = task_queue_->release_batch(**gate_batch_id); !released)
                    telemetry::log_diagnostic(telemetry::Severity::warning, "task_queue",
                                              "Unable to release partial refresh work after enqueue failure",
                                              released.error());
                gate_batch_id->reset();
                if (task_dispatcher_)
                    task_dispatcher_->wake();
            }
            span.fail(error, "enqueue_refresh_page");
            return std::unexpected(error);
        };
        constexpr std::size_t maximum_seed_count{500U};
        constexpr std::size_t maximum_source_file_seed_count{
            project_session_detail::maximum_decompile_all_source_file_page_size};
        constexpr std::size_t maximum_direct_function_seed_count{500U};
        if (refresh_keys.size() > maximum_seed_count || include_file_seeds.size() > maximum_seed_count ||
            source_file_regeneration_seeds.size() > maximum_source_file_seed_count ||
            direct_refresh_functions.size() > maximum_direct_function_seed_count)
            return abort_preappend(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "One source-refresh mutation exceeds its bounded seed limits"));
        project_session_detail::SourceRefreshImpactTask impact;
        impact.options = task_options;
        impact.priority = priority;
        impact.restart_existing_tasks = restart_existing_tasks;
        impact.regenerate_masm_companions = regenerate_masm_companions;
        impact.parallel_masm_companions = parallel_masm_companions;
        impact.project_revision = target_revision;
        impact.keys = refresh_keys;
        std::ranges::sort(impact.keys, [](const auto& left, const auto& right) {
            return std::tie(left.entity_kind, left.entity_id, left.facet) <
                   std::tie(right.entity_kind, right.entity_id, right.facet);
        });
        impact.keys.erase(std::unique(impact.keys.begin(), impact.keys.end(), [](const auto& left, const auto& right) {
                              return left.entity_kind == right.entity_kind && left.entity_id == right.entity_id &&
                                     left.facet == right.facet;
                          }),
                          impact.keys.end());
        if (std::ranges::any_of(impact.keys, [](const auto& key) { return key.entity_id.empty(); }))
            return abort_preappend(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Mutation dependency key has no stable entity identity"));
        impact.direct_function_seeds = direct_refresh_functions;
        std::ranges::sort(impact.direct_function_seeds);
        impact.direct_function_seeds.erase(
            std::unique(impact.direct_function_seeds.begin(), impact.direct_function_seeds.end()),
            impact.direct_function_seeds.end());
        if (std::ranges::any_of(impact.direct_function_seeds, [](const auto& identity) { return identity.empty(); }))
            return abort_preappend(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Direct function refresh seed has no stable identity"));
        auto normalize_files = [&](const std::vector<core::SourceFileIdentity>& input,
                                   std::vector<core::SourceFileIdentity>& output,
                                   std::string_view description,
                                   std::size_t maximum_count) -> core::Result<void> {
            output = input;
            std::ranges::sort(output);
            output.erase(std::unique(output.begin(), output.end()), output.end());
            if (output.size() > maximum_count ||
                std::ranges::any_of(output, [](const auto& identity) {
                return identity.id.empty() || identity.id.size() > 4096U;
                }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         std::string{description} + " has an invalid or oversized seed set"));
            return {};
        };
        if (const auto normalized = normalize_files(include_file_seeds, impact.include_file_seeds,
                                                    "Include-impact seeds", maximum_seed_count); !normalized)
            return abort_preappend(normalized.error());
        if (const auto normalized = normalize_files(source_file_regeneration_seeds, impact.source_file_seeds,
                                                    "Source-file regeneration seeds",
                                                    maximum_source_file_seed_count); !normalized)
            return abort_preappend(normalized.error());

        const bool has_impact = !impact.keys.empty() || !impact.direct_function_seeds.empty() ||
                                !impact.include_file_seeds.empty() || !impact.source_file_seeds.empty();
        const bool direct_decompilation_only = drafts.empty() && impact.keys.empty() &&
                                               impact.include_file_seeds.empty() &&
                                               impact.source_file_seeds.empty() &&
                                               !impact.restart_existing_tasks;
        if (direct_decompilation_only) {
            if (impact.direct_function_seeds.empty()) {
                span.result("no_refresh_work");
                return {};
            }
            if (const auto gated = ensure_gate(); !gated)
                return abort_preappend(gated.error());

            const auto query_snapshot = projection_->pinned_snapshot();
            if (!query_snapshot)
                return abort_preappend(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "Project query is unavailable while preparing direct function decompilation"));
            const auto names = project_session_detail::decompile_function_task_names(
                *query_snapshot, impact.direct_function_seeds);
            const auto input_fingerprints = project_session_detail::decompile_function_input_fingerprints(
                *query_snapshot, impact.direct_function_seeds);
            if (!input_fingerprints)
                return abort_preappend(input_fingerprints.error());
            const auto source_line_counts = dependency_index_->decompilation_source_line_counts(
                impact.direct_function_seeds);
            if (!source_line_counts)
                return abort_preappend(source_line_counts.error());
            const auto restart = task_options.force_native_decompilation ||
                                 retry_completed_missing_function_artifacts;
            const auto restart_payload = project_session_detail::serialize_task_options(task_options);
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(impact.direct_function_seeds.size());
            for (const auto& function_identity : impact.direct_function_seeds) {
                const auto name = names.find(function_identity);
                requests.push_back(project_session_detail::make_decompile_function_task_request(
                    function_identity, target_revision, task_options, priority, **gate_batch_id, restart,
                    restart ? restart_payload : std::string{},
                    name == names.end() ? std::string{} : name->second,
                    project_session_detail::decompile_function_work_units(*source_line_counts,
                                                                          function_identity),
                    input_fingerprints->contains(function_identity)
                        ? input_fingerprints->at(function_identity)
                        : std::string{},
                    retry_completed_missing_function_artifacts));
            }
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return abort_preappend(enqueued.error());
            if (on_functions_queued)
                on_functions_queued(impact.direct_function_seeds);
            span.attribute("recode.mutation.refresh.direct_decompilation_tasks",
                           static_cast<std::int64_t>(enqueued->size()));
            span.result("function_decompilation_queued");
            return {};
        }
        std::uint64_t coordinator_count{};
        if (has_impact) {
            if (const auto gated = ensure_gate(); !gated)
                return abort_preappend(gated.error());
            const auto fingerprint = project_session_detail::source_refresh_impact_generation_fingerprint(impact);
            const task_queue::TaskRequest request{
                .queue_name = "decompilation",
                .task_kind = "source_refresh",
                .deduplication_key = "source-refresh-impact-" + fingerprint,
                .function_identity = "",
                .payload_json = project_session_detail::serialize_source_refresh_impact_task(impact),
                .input_fingerprint = fingerprint,
                .requested_revision = target_revision,
                .priority = priority,
                .gate_batch_id = **gate_batch_id,
                .parameters_json = project_session_detail::serialize_source_refresh_impact_parameters(fingerprint),
                .persistent = true,
                .restart_if_terminal = restart_existing_tasks,
                .task_name = "Refresh changed source dependencies"};
            const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
            if (!enqueued)
                return abort_preappend(enqueued.error());
            coordinator_count = 1U;
            if (on_functions_queued && !impact.direct_function_seeds.empty())
                on_functions_queued(impact.direct_function_seeds);
        }
        span.attribute("recode.mutation.refresh.function_rows_considered",
                       static_cast<std::int64_t>(impact.direct_function_seeds.size()));
        span.attribute("recode.mutation.refresh.source_refresh_coordinators",
                       static_cast<std::int64_t>(coordinator_count));
        span.attribute("recode.mutation.refresh.dependency_fanout_deferred_to_backfill",
                       needs_dependency_lookup && !indexed_lookup_available);
        span.attribute("recode.mutation.refresh.gate_created", gate_batch_id->has_value());
        span.attribute("recode.mutation.refresh.force_native_decompilation", task_options.force_native_decompilation);
        span.result(needs_dependency_lookup && !indexed_lookup_available ? "queued_waiting_for_index"
                                                                         : has_impact ? "source_refresh_queued"
                                                                                      : "no_refresh_work");
        return {};
    }

public:
    /// Admits one bounded direct/dependency refresh request without waiting for decompilation or source publication.
    /// @param refresh_keys Stable semantic dependencies whose indexed users should be regenerated.
    /// @param direct_refresh_functions Function identities that must be queued even without an index edge.
    /// @param force_native_decompilation Whether matching native artifacts should be recomputed.
    /// @param priority Durable queue priority; smaller values are scheduled before background work.
    /// @param on_functions_queued Optional callback invoked after each function page is durably admitted.
    /// @return Success once every affected queue page is durable, or a project/index/queue diagnostic.
    [[nodiscard]] core::Result<void>
    enqueue_mutation_refresh(const std::vector<decompilation_index::DependencyKey>& refresh_keys,
                             const std::vector<std::string>& direct_refresh_functions, bool force_native_decompilation,
                             std::int32_t priority,
                             const std::function<void(std::span<const std::string>)>& on_functions_queued = {},
                             bool restart_existing_tasks = false, std::uint64_t source_overlay_revision = 0U,
                             const std::vector<core::SourceFileIdentity>& include_file_seeds = {},
                             const std::vector<core::SourceFileIdentity>& source_file_regeneration_seeds = {},
                             bool regenerate_masm_companions = true, bool parallel_masm_companions = true,
                             bool retry_completed_missing_function_artifacts = false) {
        if (refresh_keys.empty() && direct_refresh_functions.empty() && include_file_seeds.empty() &&
            source_file_regeneration_seeds.empty())
            return {};
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::resource_unavailable,
                                  "A pinned project query is unavailable for queued function refresh",
                                  "Restore project read access and retry the source operation."));
        auto gate_batch_id = std::make_shared<std::optional<std::int64_t>>();
        const auto prepared = prepare_mutation_refresh(
            query->current_revision(), {}, refresh_keys, direct_refresh_functions, gate_batch_id,
            project_session_detail::DurableTaskOptions{force_native_decompilation}, priority, false,
            on_functions_queued, restart_existing_tasks, source_overlay_revision, include_file_seeds,
            source_file_regeneration_seeds, regenerate_masm_companions, parallel_masm_companions,
            retry_completed_missing_function_artifacts);
        if (!prepared)
            return std::unexpected(prepared.error());
        if (*gate_batch_id) {
            const auto released = task_queue_->release_batch(**gate_batch_id);
            if (!released)
                return std::unexpected(released.error());
        }
        if (task_dispatcher_)
            task_dispatcher_->wake();
        return {};
    }

private:
    /// Admits selected data-section tasks while deriving collision-safe artifact names from the complete bounded PE
    /// section catalog. The durable queue receives at most 128 rows per write transaction.
    [[nodiscard]] core::Result<std::size_t> enqueue_masm_data_section_regions(
        const std::vector<core::MemoryRegion>& regions, std::vector<std::string> selected_region_ids,
        std::uint64_t project_revision, std::uint64_t source_overlay_revision = 0U,
        std::uint64_t regeneration_generation = 0U,
        std::optional<std::int64_t> parent_task_id = std::nullopt) {
        if (!task_queue_ || !masm_generation_dispatcher_ || !projection_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "MASM data-section task runtime is unavailable"));
        {
            std::scoped_lock publisher_lock{generated_source_task_publisher_mutex_};
            if (!generated_masm_data_section_task_publisher_)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_unavailable,
                    "MASM data-section publisher is not registered for this backend session"));
        }
        std::ranges::sort(selected_region_ids);
        selected_region_ids.erase(std::unique(selected_region_ids.begin(), selected_region_ids.end()),
                                  selected_region_ids.end());
        std::map<std::string, std::size_t, std::less<>> same_name_counts;
        const auto eligible = project_session_detail::masm_data_regions(regions);
        for (const auto* region : eligible)
            if (region->file_backed)
                ++same_name_counts[region->name];

        constexpr std::size_t enqueue_page_size{128U};
        std::vector<task_queue::TaskRequest> requests;
        requests.reserve(enqueue_page_size);
        std::size_t queued{};
        for (const auto* eligible_region : eligible) {
            const auto& region = *eligible_region;
            if (!std::ranges::binary_search(selected_region_ids, region.id.value()))
                continue;
            auto task = project_session_detail::RegenerateMasmDataSectionTask{
                region, region.name, source_overlay_revision};
            task.regeneration_generation = regeneration_generation;
            if (!region.file_backed || same_name_counts[region.name] > 1U)
                task.artifact_name += "_rva_" + std::format("{:x}", region.range.start.offset);
            requests.push_back(project_session_detail::make_regenerate_masm_data_section_task_request(
                task, project_revision, parent_task_id));
            if (requests.size() < enqueue_page_size)
                continue;
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            queued += enqueued->size();
            requests.clear();
        }
        if (!requests.empty()) {
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            queued += enqueued->size();
        }
        if (queued != 0U) {
            masm_generation_dispatcher_->enable_dispatch();
            masm_generation_dispatcher_->wake();
        }
        return queued;
    }

    /// Queues a non-blocking section refresh after a committed symbol rename or ABI-signature change.
    /// The project mutation remains committed if optional generated-source scheduling fails; the failure is logged.
    void refresh_masm_data_sections_for_symbol_address(const core::Address& address,
                                                       std::uint64_t project_revision) {
        {
            std::scoped_lock publisher_lock{generated_source_task_publisher_mutex_};
            if (!generated_masm_data_section_task_publisher_)
                return;
        }
        if (!task_queue_ || !masm_generation_dispatcher_) {
            telemetry::log(telemetry::Severity::warning, "source",
                           "MASM symbol refresh could not be queued because the section task lane is unavailable");
            return;
        }
        const auto request = project_session_detail::make_refresh_masm_data_sections_for_symbol_task_request(
            project_session_detail::RefreshMasmDataSectionsForSymbolTask{address}, project_revision);
        const auto queued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!queued) {
            telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                      "queue_masm_data_section_symbol_refresh", queued.error());
            return;
        }
        masm_generation_dispatcher_->enable_dispatch();
        masm_generation_dispatcher_->wake();
        telemetry::log(telemetry::Severity::info, "source", "Queued MASM data-section dependency refresh",
                       std::array{telemetry::Field{"recode.source.masm.section.refresh_address",
                                                    core::format_address(address)}});
    }

    /// Queues a coalesced section-inventory rebuild after function artifacts and their owner source files settle.
    /// Newly materialized function/global declarations can make previously raw address fields symbolically
    /// resolvable; waiting for a later unrelated rename leaves section artifacts stale. The inventory request is
    /// constant-size and all section enumeration/rendering remains on the dedicated background MASM lane.
    void queue_masm_data_section_inventory_refresh_after_source_publication(
        std::uint64_t regeneration_generation = 0U, std::optional<std::int64_t> parent_task_id = std::nullopt) {
        {
            std::scoped_lock publisher_lock{generated_source_task_publisher_mutex_};
            if (!generated_masm_data_section_task_publisher_)
                return;
        }
        const auto queued = enqueue_masm_data_section_inventory_refresh(0U, regeneration_generation, parent_task_id);
        if (!queued) {
            telemetry::log_diagnostic(telemetry::Severity::warning, "source",
                                      "queue_masm_sections_after_function_source_publication", queued.error());
            return;
        }
        telemetry::log(telemetry::Severity::debug, "source",
                       "Queued MASM section refresh after function source publication",
                       std::array{telemetry::Field{"recode.source.masm.section.refresh_task_count",
                                                    static_cast<std::int64_t>(*queued)}});
    }

    /// Normalizes names across namespace children and the source entity families that share a C++ scope.
    /// The work is bounded to one serialized event frame and performs indexed, batched reads for exact names.
    [[nodiscard]] core::Result<std::optional<std::vector<core::events::EventDraft>>>
    normalize_project_entity_names(std::span<const core::events::EventDraft> drafts,
                                   std::vector<decompilation_index::DependencyKey>& affected_keys,
                                   std::vector<std::string>& direct_functions,
                                   std::vector<core::SourceFileIdentity>& source_file_regeneration_seeds) {
        using NameKey = std::pair<std::string, std::string>;
        using EntityKind = core::contracts::ProjectModelEntityNameKind;
        struct EntityRef final {
            std::size_t draft_index{};
            EntityKind kind{EntityKind::function};
            std::string id;
            std::string namespace_id;
            std::string namespace_path;
            std::string name;
            std::map<std::string, std::string> fields;
        };
        struct NamespaceRef final {
            std::size_t draft_index{};
            std::string id;
            std::string path;
            std::string parent_path;
            std::string name;
        };
        struct PendingAssignment final {
            EntityKind kind{EntityKind::function};
            std::string id;
            std::string namespace_id;
            std::string base_name;
            std::optional<std::size_t> draft_index;
            std::uint32_t suffix{1U};
        };
        struct AllocationCluster final {
            NameKey key;
            std::vector<std::size_t> assignment_indices;
            std::uint32_t first_suffix{};
            std::uint32_t latest_first_suffix{};
            std::uint32_t queried_through{};
            std::uint32_t next_extension{};
            std::uint64_t next_query_suffix{};
        };

        std::vector<EntityRef> entities;
        std::vector<NamespaceRef> namespaces;
        entities.reserve(drafts.size());
        namespaces.reserve(drafts.size() / 8U + 1U);
        std::map<std::string, std::size_t, std::less<>> incoming_by_identity;
        for (std::size_t index{}; index < drafts.size(); ++index) {
            const auto& draft = drafts[index];
            if (draft.event_type == "NamespaceCreated" || draft.event_type == "NamespaceRenamed") {
                const auto fields = core::events::decode_fields(draft.payload);
                const auto id = fields.find("namespace_id");
                const auto path = fields.find(draft.event_type == "NamespaceCreated" ? "path" : "new_path");
                if (id == fields.end() || path == fields.end() || id->second.empty() || path->second.empty())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Namespace name normalization received an invalid event"));
                const auto separator = path->second.rfind("::");
                const auto parent_path = separator == std::string::npos ? std::string{} : path->second.substr(0, separator);
                const auto name = separator == std::string::npos ? path->second : path->second.substr(separator + 2U);
                namespaces.push_back({index, id->second, path->second, parent_path, name});
                continue;
            }

            EntityKind kind{};
            bool selected{};
            if (draft.event_type == "FunctionStateChanged") {
                kind = EntityKind::function;
                selected = true;
            } else if (draft.event_type == "TypeStateChanged") {
                kind = EntityKind::data_type;
                selected = true;
            } else if (draft.event_type == "SymbolStateChanged") {
                kind = EntityKind::global_symbol;
                selected = true;
            }
            if (!selected)
                continue;
            auto fields = core::events::decode_fields(draft.payload);
            if (kind == EntityKind::global_symbol &&
                (fields["kind"] != "data" || fields["address_space"].empty() || fields["address"].empty()))
                continue;
            const auto id = fields.find("id");
            const auto name = fields.find("name");
            const auto namespace_id = fields.find("namespace_id");
            const auto namespace_path = fields.find("namespace");
            if (id == fields.end() || name == fields.end() || id->second.empty() || name->second.empty())
                continue;
            EntityRef entity{index, kind, id->second,
                             namespace_id == fields.end() ? std::string{} : namespace_id->second,
                             namespace_path == fields.end() ? std::string{} : namespace_path->second,
                             name->second, std::move(fields)};
            const auto identity =
                (kind == EntityKind::function ? "function" : kind == EntityKind::data_type ? "type" : "global") +
                std::string{"\x1f"} + entity.id;
            if (const auto existing = incoming_by_identity.find(identity); existing != incoming_by_identity.end()) {
                // A serialized commit frame can contain several snapshots for one stable ID. Keep only the final
                // state for name allocation; earlier snapshots are superseded before the transaction is visible.
                entities[existing->second] = std::move(entity);
            } else {
                incoming_by_identity.emplace(identity, entities.size());
                entities.push_back(std::move(entity));
            }
        }
        if (entities.empty() && namespaces.empty())
            return std::optional<std::vector<core::events::EventDraft>>{};

        std::map<std::string, std::string, std::less<>> namespace_path_by_id;
        std::map<std::string, std::string, std::less<>> namespace_id_by_pending_path;
        for (const auto& item : namespaces) {
            namespace_path_by_id.insert_or_assign(item.id, item.path);
            namespace_id_by_pending_path.insert_or_assign(item.path, item.id);
        }
        std::vector<std::string> parent_paths;
        std::set<std::string, std::less<>> unique_parent_paths;
        std::vector<core::NamespaceId> scope_ids;
        std::set<std::string, std::less<>> unique_scope_ids;
        for (const auto& item : namespaces)
            if (!item.parent_path.empty() && unique_parent_paths.insert(item.parent_path).second)
                parent_paths.push_back(item.parent_path);
        for (const auto& item : entities)
            if (!item.namespace_id.empty() && unique_scope_ids.insert(item.namespace_id).second)
                scope_ids.emplace_back(item.namespace_id);

        std::map<std::string, std::string, std::less<>> current_path_by_namespace_path;
        constexpr std::size_t namespace_batch_size{400U};
        for (std::size_t offset{}; offset < scope_ids.size(); offset += namespace_batch_size) {
            const auto count = std::min(namespace_batch_size, scope_ids.size() - offset);
            const auto mappings = projection_->namespace_paths_by_identity_checked(
                std::span<const core::NamespaceId>{scope_ids}.subspan(offset, count));
            if (!mappings)
                return std::unexpected(mappings.error());
            for (const auto& mapping : *mappings) {
                if (!namespace_path_by_id.contains(mapping.namespace_id.value()))
                    namespace_path_by_id.emplace(mapping.namespace_id.value(), mapping.current_path);
                current_path_by_namespace_path.insert_or_assign(mapping.current_path, mapping.namespace_id.value());
            }
        }
        for (std::size_t offset{}; offset < parent_paths.size(); offset += namespace_batch_size) {
            const auto count = std::min(namespace_batch_size, parent_paths.size() - offset);
            const auto mappings = projection_->namespace_ids_by_current_paths_checked(
                std::span<const std::string>{parent_paths}.subspan(offset, count));
            if (!mappings)
                return std::unexpected(mappings.error());
            for (const auto& mapping : *mappings)
                current_path_by_namespace_path.insert_or_assign(mapping.current_path, mapping.namespace_id.value());
        }
        for (const auto& item : entities)
            if (!item.namespace_id.empty() && !namespace_path_by_id.contains(item.namespace_id) &&
                !item.namespace_path.empty())
                namespace_path_by_id.emplace(item.namespace_id, item.namespace_path);

        std::map<std::string, std::string, std::less<>> parent_id_by_path;
        for (const auto& item : namespaces) {
            if (item.parent_path.empty())
                continue;
            if (const auto pending = namespace_id_by_pending_path.find(item.parent_path);
                pending != namespace_id_by_pending_path.end()) {
                parent_id_by_path.insert_or_assign(item.parent_path, pending->second);
            } else if (const auto current = current_path_by_namespace_path.find(item.parent_path);
                       current != current_path_by_namespace_path.end()) {
                parent_id_by_path.insert_or_assign(item.parent_path, current->second);
            } else {
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "A namespace name owner lookup could not resolve its parent namespace"));
            }
        }

        const auto query_owners = [this](std::span<const NameKey> keys)
            -> core::Result<std::map<NameKey, std::vector<core::contracts::ProjectModelEntityNameOwner>>> {
            std::map<NameKey, std::vector<core::contracts::ProjectModelEntityNameOwner>> result;
            std::vector<core::contracts::ProjectModelEntityNameOwnerCandidate> candidates;
            candidates.reserve(keys.size());
            std::set<NameKey> unique;
            for (const auto& key : keys)
                if (unique.insert(key).second)
                    candidates.push_back({key.second, core::NamespaceId{key.first}});
            constexpr std::size_t batch_size{core::contracts::maximum_project_model_entity_name_owner_lookup_count};
            for (std::size_t offset{}; offset < candidates.size(); offset += batch_size) {
                const auto count = std::min(batch_size, candidates.size() - offset);
                const auto owners = projection_->project_entity_name_owners_checked(
                    std::span<const core::contracts::ProjectModelEntityNameOwnerCandidate>{candidates}.subspan(
                        offset, count));
                if (!owners)
                    return std::unexpected(owners.error());
                for (const auto& owner : *owners)
                    result[{owner.namespace_id.value(), owner.name}].push_back(owner);
            }
            return result;
        };
        const auto query_namespace_paths = [this, &namespace_id_by_pending_path,
                                            namespace_batch_size](std::span<const std::string> paths)
            -> core::Result<std::set<std::string, std::less<>>> {
            std::set<std::string, std::less<>> result;
            for (const auto& path : paths)
                if (namespace_id_by_pending_path.contains(path))
                    result.insert(path);
            std::vector<std::string> unique_paths;
            unique_paths.reserve(paths.size());
            std::set<std::string, std::less<>> seen;
            for (const auto& path : paths)
                if (!path.empty() && seen.insert(path).second)
                    unique_paths.push_back(path);
            for (std::size_t offset{}; offset < unique_paths.size(); offset += namespace_batch_size) {
                const auto count = std::min(namespace_batch_size, unique_paths.size() - offset);
                const auto mappings = projection_->namespace_ids_by_current_paths_checked(
                    std::span<const std::string>{unique_paths}.subspan(offset, count));
                if (!mappings)
                    return std::unexpected(mappings.error());
                for (const auto& mapping : *mappings)
                    result.insert(mapping.current_path);
            }
            return result;
        };
        const auto query_source_namespace_paths = [this, namespace_batch_size](std::span<const std::string> paths)
            -> core::Result<std::set<std::string, std::less<>>> {
            std::set<std::string, std::less<>> result;
            std::vector<std::string> unique_paths;
            unique_paths.reserve(paths.size());
            std::set<std::string, std::less<>> seen;
            for (const auto& path : paths)
                if (!path.empty() && seen.insert(path).second)
                    unique_paths.push_back(path);
            for (std::size_t offset{}; offset < unique_paths.size(); offset += namespace_batch_size) {
                const auto count = std::min(namespace_batch_size, unique_paths.size() - offset);
                const auto mappings = projection_->namespace_ids_by_source_paths_checked(
                    std::span<const std::string>{unique_paths}.subspan(offset, count));
                if (!mappings)
                    return std::unexpected(mappings.error());
                for (const auto& mapping : *mappings)
                    result.insert(core::source_namespace_identifier_path(mapping.current_path));
            }
            return result;
        };

        const auto identity_for = [](EntityKind kind, std::string_view id) {
            const auto prefix = kind == EntityKind::function ? "function"
                                : kind == EntityKind::data_type ? "type"
                                                               : "global";
            return std::string{prefix} + "\x1f" + std::string{id};
        };
        const auto namespace_path_for_scope = [&namespace_path_by_id](std::string_view id) {
            if (id.empty())
                return std::string{};
            const auto found = namespace_path_by_id.find(std::string{id});
            return found == namespace_path_by_id.end() ? std::string{} : found->second;
        };
        const auto full_namespace_path = [](std::string_view parent, std::string_view name) {
            return parent.empty() ? std::string{name} : std::string{parent} + "::" + std::string{name};
        };

        std::vector<NameKey> base_keys;
        base_keys.reserve(entities.size() + namespaces.size());
        for (const auto& item : namespaces) {
            const auto parent = item.parent_path.empty() ? std::string{} : parent_id_by_path[item.parent_path];
            base_keys.emplace_back(parent, item.name);
        }
        for (const auto& item : entities)
            base_keys.emplace_back(item.namespace_id, item.name);
        const auto base_owner_result = query_owners(base_keys);
        if (!base_owner_result)
            return std::unexpected(base_owner_result.error());
        auto owners_by_name = std::move(*base_owner_result);

        std::vector<std::string> base_namespace_paths;
        base_namespace_paths.reserve(base_keys.size());
        for (const auto& [scope, name] : base_keys)
            base_namespace_paths.push_back(full_namespace_path(namespace_path_for_scope(scope), name));
        const auto base_namespace_path_result = query_namespace_paths(base_namespace_paths);
        if (!base_namespace_path_result)
            return std::unexpected(base_namespace_path_result.error());
        auto existing_namespace_paths = std::move(*base_namespace_path_result);

        std::vector<std::string> base_source_namespace_paths;
        base_source_namespace_paths.reserve(base_keys.size());
        for (const auto& item : namespaces)
            base_source_namespace_paths.push_back(core::source_namespace_identifier_path(item.path));
        for (const auto& item : entities) {
            auto source_path = core::source_namespace_identifier_path(namespace_path_for_scope(item.namespace_id));
            const auto source_name = core::source_symbol_identifier(item.name);
            if (!source_path.empty())
                source_path += "::";
            source_path += source_name;
            base_source_namespace_paths.push_back(std::move(source_path));
        }
        const auto base_source_namespace_path_result = query_source_namespace_paths(base_source_namespace_paths);
        if (!base_source_namespace_path_result)
            return std::unexpected(base_source_namespace_path_result.error());
        auto existing_source_namespace_paths = std::move(*base_source_namespace_path_result);
        for (const auto& item : namespaces)
            existing_source_namespace_paths.insert(core::source_namespace_identifier_path(item.path));

        std::map<NameKey, std::string> reserved_names;
        for (const auto& item : namespaces) {
            const auto parent = item.parent_path.empty() ? std::string{} : parent_id_by_path[item.parent_path];
            reserved_names.insert_or_assign(NameKey{parent, item.name}, "namespace\x1f" + item.id);
        }

        std::vector<PendingAssignment> assignments;
        std::map<std::string, std::size_t, std::less<>> assignment_by_identity;
        std::set<std::string, std::less<>> moving_identities;
        const auto add_assignment = [&](EntityKind kind, const std::string& id, const std::string& scope,
                                        const std::string& base, std::optional<std::size_t> draft_index,
                                        std::uint32_t first_suffix = 1U) {
            const auto identity = identity_for(kind, id);
            moving_identities.insert(identity);
            if (const auto existing = assignment_by_identity.find(identity); existing != assignment_by_identity.end()) {
                if (draft_index) {
                    assignments[existing->second].draft_index = draft_index;
                    assignments[existing->second].base_name = base;
                    assignments[existing->second].suffix = first_suffix;
                }
                return;
            }
            assignment_by_identity.emplace(identity, assignments.size());
            assignments.push_back({kind, id, scope, base, draft_index, first_suffix});
        };

        // Namespace children own their original spellings. Existing lower-priority entities are moved first.
        for (const auto& item : namespaces) {
            const auto scope = item.parent_path.empty() ? std::string{} : parent_id_by_path[item.parent_path];
            const auto found = owners_by_name.find({scope, item.name});
            if (found == owners_by_name.end())
                continue;
            for (const auto& owner : found->second) {
                const auto identity = identity_for(owner.kind, owner.entity_id);
                const auto incoming = incoming_by_identity.find(identity);
                if (incoming != incoming_by_identity.end() && entities[incoming->second].name != owner.name) {
                    moving_identities.insert(identity);
                    continue;
                }
                auto owner_base = owner.name;
                std::uint32_t owner_suffix{1U};
                if (owner.kind == EntityKind::global_symbol) {
                    if (!owner.source_name_base.empty())
                        owner_base = owner.source_name_base;
                    if (owner.source_name_suffix == std::numeric_limits<std::uint32_t>::max())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "Scoped global-symbol suffix space is exhausted"));
                    owner_suffix = owner.source_name_suffix + 1U;
                }
                add_assignment(owner.kind, owner.entity_id, scope, owner_base,
                               incoming == incoming_by_identity.end()
                                   ? std::nullopt
                                   : std::optional<std::size_t>{entities[incoming->second].draft_index},
                               owner_suffix);
            }
        }

        for (const auto& entity : entities) {
            const auto identity = identity_for(entity.kind, entity.id);
            if (assignment_by_identity.contains(identity))
                continue;
            const NameKey key{entity.namespace_id, entity.name};
            const auto owners = owners_by_name.find(key);
            const bool owner_conflict = owners != owners_by_name.end() &&
                                        std::ranges::any_of(owners->second, [&](const auto& owner) {
                                            return owner.entity_id != entity.id &&
                                                   !moving_identities.contains(identity_for(owner.kind, owner.entity_id));
                                        });
            const auto candidate_path = full_namespace_path(namespace_path_for_scope(entity.namespace_id), entity.name);
            const bool namespace_conflict = existing_namespace_paths.contains(candidate_path);
            auto source_candidate_path =
                core::source_namespace_identifier_path(namespace_path_for_scope(entity.namespace_id));
            const auto source_candidate_name = core::source_symbol_identifier(entity.name);
            if (!source_candidate_path.empty())
                source_candidate_path += "::";
            source_candidate_path += source_candidate_name;
            const bool source_namespace_conflict = existing_source_namespace_paths.contains(source_candidate_path);
            const auto reserved = reserved_names.find(key);
            const bool reserved_conflict = reserved != reserved_names.end() && reserved->second != identity;
            if (reserved_conflict || owner_conflict || namespace_conflict || source_namespace_conflict) {
                auto base = entity.name;
                std::uint32_t first_suffix{1U};
                if (entity.kind == EntityKind::global_symbol) {
                    if (const auto source_base = entity.fields.find("source_name_base");
                        source_base != entity.fields.end() && !source_base->second.empty())
                        base = source_base->second;
                    std::uint32_t existing_suffix{};
                    if (const auto source_suffix = entity.fields.find("source_name_suffix");
                        source_suffix != entity.fields.end() && !source_suffix->second.empty()) {
                        const auto [end, error] = std::from_chars(source_suffix->second.data(),
                                                                  source_suffix->second.data() + source_suffix->second.size(),
                                                                  existing_suffix);
                        if (error != std::errc{} || end != source_suffix->second.data() + source_suffix->second.size())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "A global-symbol source-name suffix is invalid during scoped normalization"));
                    }
                    if (existing_suffix == std::numeric_limits<std::uint32_t>::max())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch,
                            "Scoped global-symbol suffix space is exhausted"));
                    first_suffix = existing_suffix + 1U;
                }
                add_assignment(entity.kind, entity.id, entity.namespace_id, base, entity.draft_index, first_suffix);
            } else {
                reserved_names.emplace(key, identity);
            }
        }

        std::map<std::string, std::string, std::less<>> assigned_name_by_identity;
        std::map<std::string, std::uint32_t, std::less<>> suffix_by_identity;
        std::vector<AllocationCluster> allocation_clusters;
        std::map<NameKey, std::vector<std::size_t>> assignments_by_name;
        for (std::size_t index{}; index < assignments.size(); ++index)
            assignments_by_name[{assignments[index].namespace_id, assignments[index].base_name}].push_back(index);
        for (auto& [name_key, indices] : assignments_by_name) {
            std::ranges::sort(indices, [&](std::size_t left, std::size_t right) {
                return std::tie(assignments[left].suffix, left) < std::tie(assignments[right].suffix, right);
            });
            for (const auto index : indices) {
                const auto first_suffix = assignments[index].suffix;
                const bool starts_new_cluster =
                    allocation_clusters.empty() || allocation_clusters.back().key != name_key ||
                    static_cast<std::uint64_t>(first_suffix) >
                        static_cast<std::uint64_t>(allocation_clusters.back().latest_first_suffix) + 1U;
                if (starts_new_cluster) {
                    allocation_clusters.push_back(
                        {name_key, {index}, first_suffix, first_suffix, first_suffix, 1U});
                } else {
                    auto& cluster = allocation_clusters.back();
                    cluster.assignment_indices.push_back(index);
                    cluster.latest_first_suffix = first_suffix;
                }
            }
        }
        constexpr std::uint32_t maximum_candidate_query_batch{16'384U};
        for (auto& cluster : allocation_clusters) {
            const auto available_suffix_end = static_cast<std::uint64_t>(cluster.latest_first_suffix) +
                                              cluster.assignment_indices.size();
            if (available_suffix_end > std::numeric_limits<std::uint32_t>::max())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "Scoped entity-name suffix space is exhausted"));
            cluster.queried_through = static_cast<std::uint32_t>(available_suffix_end);
            cluster.next_extension = static_cast<std::uint32_t>(std::min<std::size_t>(
                maximum_candidate_query_batch, std::max<std::size_t>(1U, cluster.assignment_indices.size())));
            cluster.next_query_suffix = cluster.first_suffix;
        }

        std::map<NameKey, std::vector<core::contracts::ProjectModelEntityNameOwner>> candidate_owners_by_name;
        std::set<std::string, std::less<>> candidate_namespace_paths;
        std::size_t unassigned_count = assignments.size();
        // Each cluster is processed in nondecreasing first-suffix order. Carrying a cursor avoids
        // rescanning already rejected or locally reserved suffixes for every duplicate in a batch.
        std::vector<std::uint64_t> next_suffix_by_cluster;
        next_suffix_by_cluster.reserve(allocation_clusters.size());
        for (const auto& cluster : allocation_clusters)
            next_suffix_by_cluster.push_back(cluster.first_suffix);
        std::size_t expansion_start_cluster{};
        std::size_t query_start_cluster{};
        while (unassigned_count != 0U) {
            const auto has_unassigned = [&assignments, &assigned_name_by_identity, &identity_for](
                                            const AllocationCluster& cluster) {
                return std::ranges::any_of(cluster.assignment_indices, [&](std::size_t index) {
                    const auto identity = identity_for(assignments[index].kind, assignments[index].id);
                    return !assigned_name_by_identity.contains(identity);
                });
            };

            // Expand only a bounded total number of candidates per round. The cap bounds temporary memory,
            // while repeated windows keep searching until a free uint32 suffix is found or the suffix space ends.
            std::uint32_t expansion_budget = maximum_candidate_query_batch;
            for (std::size_t step{}; step < allocation_clusters.size() && expansion_budget != 0U; ++step) {
                const auto cluster_index = (expansion_start_cluster + step) % allocation_clusters.size();
                auto& cluster = allocation_clusters[cluster_index];
                if (!has_unassigned(cluster) || cluster.next_query_suffix <= cluster.queried_through)
                    continue;
                if (cluster.queried_through == std::numeric_limits<std::uint32_t>::max())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::resource_mismatch, "Scoped entity-name suffix space is exhausted"));
                const auto remaining_suffixes = static_cast<std::uint64_t>(
                    std::numeric_limits<std::uint32_t>::max() - cluster.queried_through);
                const auto extension = static_cast<std::uint32_t>(
                    std::min<std::uint64_t>({cluster.next_extension, expansion_budget, remaining_suffixes}));
                cluster.queried_through += extension;
                expansion_budget -= extension;
                cluster.next_extension = std::min<std::uint32_t>(
                    maximum_candidate_query_batch,
                    cluster.next_extension > maximum_candidate_query_batch / 2U
                        ? maximum_candidate_query_batch
                        : cluster.next_extension * 2U);
                expansion_start_cluster = (cluster_index + 1U) % allocation_clusters.size();
            }

            candidate_owners_by_name.clear();
            candidate_namespace_paths.clear();
            std::vector<NameKey> new_candidate_keys;
            std::vector<std::uint64_t> query_start_by_cluster(allocation_clusters.size());
            std::vector<std::uint64_t> query_end_by_cluster(allocation_clusters.size());
            std::set<NameKey> batch_candidate_keys;
            std::uint32_t query_budget = maximum_candidate_query_batch;
            for (std::size_t step{}; step < allocation_clusters.size() && query_budget != 0U; ++step) {
                const auto cluster_index = (query_start_cluster + step) % allocation_clusters.size();
                auto& cluster = allocation_clusters[cluster_index];
                if (!has_unassigned(cluster) || cluster.next_query_suffix > cluster.queried_through)
                    continue;
                const auto query_start = cluster.next_query_suffix;
                const auto available = static_cast<std::uint64_t>(cluster.queried_through) - query_start + 1U;
                const auto query_count = std::min<std::uint64_t>(available, query_budget);
                const auto query_end = query_start + query_count - 1U;
                query_start_by_cluster[cluster_index] = query_start;
                query_end_by_cluster[cluster_index] = query_end;
                for (std::uint64_t suffix = query_start; suffix <= query_end; ++suffix) {
                    const auto candidate = core::source_symbol_collision_identifier(
                        assignments[cluster.assignment_indices.front()].base_name,
                        static_cast<std::uint32_t>(suffix));
                    NameKey key{cluster.key.first, candidate};
                    if (batch_candidate_keys.insert(key).second)
                        new_candidate_keys.push_back(std::move(key));
                }
                cluster.next_query_suffix = query_end + 1U;
                query_budget -= static_cast<std::uint32_t>(query_count);
                query_start_cluster = (cluster_index + 1U) % allocation_clusters.size();
            }

            const auto candidate_owners_result = query_owners(new_candidate_keys);
            if (!candidate_owners_result)
                return std::unexpected(candidate_owners_result.error());
            for (const auto& [key, owners] : *candidate_owners_result) {
                auto& selected_owners = candidate_owners_by_name[key];
                selected_owners.insert(selected_owners.end(), owners.begin(), owners.end());
            }
            std::vector<std::string> new_candidate_paths;
            std::vector<std::string> new_candidate_source_paths;
            new_candidate_paths.reserve(new_candidate_keys.size());
            new_candidate_source_paths.reserve(new_candidate_keys.size());
            for (const auto& [scope, name] : new_candidate_keys) {
                new_candidate_paths.push_back(full_namespace_path(namespace_path_for_scope(scope), name));
                auto source_path = core::source_namespace_identifier_path(namespace_path_for_scope(scope));
                const auto source_name = core::source_symbol_identifier(name);
                if (!source_path.empty())
                    source_path += "::";
                source_path += source_name;
                new_candidate_source_paths.push_back(std::move(source_path));
            }
            constexpr std::size_t namespace_path_query_batch{400U};
            for (std::size_t offset{}; offset < new_candidate_paths.size(); offset += namespace_path_query_batch) {
                const auto count = std::min(namespace_path_query_batch, new_candidate_paths.size() - offset);
                const auto candidate_paths_result = query_namespace_paths(
                    std::span<const std::string>{new_candidate_paths}.subspan(offset, count));
                if (!candidate_paths_result)
                    return std::unexpected(candidate_paths_result.error());
                candidate_namespace_paths.insert(candidate_paths_result->begin(), candidate_paths_result->end());
            }
            const auto candidate_source_paths_result = query_source_namespace_paths(new_candidate_source_paths);
            if (!candidate_source_paths_result)
                return std::unexpected(candidate_source_paths_result.error());
            candidate_namespace_paths.insert(candidate_source_paths_result->begin(),
                                             candidate_source_paths_result->end());

            for (std::size_t cluster_index{}; cluster_index < allocation_clusters.size(); ++cluster_index) {
                const auto& cluster = allocation_clusters[cluster_index];
                const auto query_start = query_start_by_cluster[cluster_index];
                const auto query_end = query_end_by_cluster[cluster_index];
                if (query_end == 0U)
                    continue;
                for (const auto assignment_index : cluster.assignment_indices) {
                    const auto identity = identity_for(assignments[assignment_index].kind,
                                                       assignments[assignment_index].id);
                    if (assigned_name_by_identity.contains(identity))
                        continue;
                    const auto first_suffix = assignments[assignment_index].suffix;
                    auto& next_suffix = next_suffix_by_cluster[cluster_index];
                    next_suffix = std::max({next_suffix, static_cast<std::uint64_t>(first_suffix), query_start});
                    bool assigned{};
                    for (std::uint64_t suffix = next_suffix; suffix <= query_end; ++suffix) {
                        const auto candidate = core::source_symbol_collision_identifier(
                            assignments[assignment_index].base_name, static_cast<std::uint32_t>(suffix));
                        const NameKey key{assignments[assignment_index].namespace_id, candidate};
                        bool conflict{};
                        if (const auto reserved = reserved_names.find(key);
                            reserved != reserved_names.end() && reserved->second != identity)
                            conflict = true;
                        if (const auto found = candidate_owners_by_name.find(key);
                            found != candidate_owners_by_name.end())
                            for (const auto& owner : found->second)
                                if (owner.entity_id != assignments[assignment_index].id &&
                                    !moving_identities.contains(identity_for(owner.kind, owner.entity_id))) {
                                    conflict = true;
                                    break;
                                }
                        const auto candidate_path =
                            full_namespace_path(namespace_path_for_scope(assignments[assignment_index].namespace_id),
                                                candidate);
                        if (candidate_namespace_paths.contains(candidate_path))
                            conflict = true;
                        if (conflict)
                            continue;

                        assignments[assignment_index].suffix = static_cast<std::uint32_t>(suffix);
                        reserved_names.insert_or_assign(key, identity);
                        assigned_name_by_identity.insert_or_assign(identity, candidate);
                        suffix_by_identity.insert_or_assign(identity, static_cast<std::uint32_t>(suffix));
                        next_suffix = suffix + 1U;
                        --unassigned_count;
                        assigned = true;
                        break;
                    }
                    if (!assigned)
                        next_suffix = std::max(next_suffix, query_end + 1U);
                }
            }
        }

        if (assignments.empty())
            return std::optional<std::vector<core::events::EventDraft>>{};

        auto normalized = std::vector<core::events::EventDraft>{drafts.begin(), drafts.end()};
        std::vector<PendingAssignment> corrections;
        for (const auto& assignment : assignments) {
            if (assignment.draft_index)
                continue;
            corrections.push_back(assignment);
        }
        std::vector<core::events::EventDraft> correction_events;
        correction_events.reserve(corrections.size());
        const auto stable_key = [&assigned_name_by_identity, &identity_for](const PendingAssignment& assignment) {
            const auto identity = identity_for(assignment.kind, assignment.id);
            const auto assigned = assigned_name_by_identity.find(identity);
            const auto name = assigned == assigned_name_by_identity.end() ? std::string{} : assigned->second;
            return "entity-name-" + core::sha256_digest_hex(assignment.namespace_id + "\x1f" + assignment.base_name +
                                                            "\x1f" + assignment.id + "\x1f" + name);
        };
        const auto correlation = [&]() { return core::CorrelationId{core::make_identifier("entity-name", next_operation_++)}; };

        std::vector<std::string> function_ids;
        std::vector<std::string> type_ids;
        std::vector<std::string> symbol_ids;
        for (const auto& assignment : corrections) {
            if (assignment.kind == EntityKind::function)
                function_ids.push_back(assignment.id);
            else if (assignment.kind == EntityKind::data_type)
                type_ids.push_back(assignment.id);
            else
                symbol_ids.push_back(assignment.id);
        }
        std::map<std::string, core::FunctionSnapshot, std::less<>> functions_by_id;
        constexpr std::size_t function_snapshot_batch{core::contracts::maximum_function_snapshot_identity_batch_size};
        for (std::size_t offset{}; offset < function_ids.size(); offset += function_snapshot_batch) {
            const auto count = std::min(function_snapshot_batch, function_ids.size() - offset);
            const auto functions = projection_->function_snapshots_by_identity(
                std::span<const std::string>{function_ids}.subspan(offset, count));
            if (!functions)
                return std::unexpected(functions.error());
            for (const auto& function : *functions)
                functions_by_id.insert_or_assign(function.key.entity.value(), function);
        }
        std::map<std::string, core::DataTypeDescriptor, std::less<>> types_by_id;
        constexpr std::size_t type_snapshot_batch{core::contracts::maximum_project_model_type_descriptor_lookup_count};
        for (std::size_t offset{}; offset < type_ids.size(); offset += type_snapshot_batch) {
            const auto count = std::min(type_snapshot_batch, type_ids.size() - offset);
            const auto types = projection_->data_types_by_identity_checked(
                std::span<const std::string>{type_ids}.subspan(offset, count));
            if (!types)
                return std::unexpected(types.error());
            for (const auto& type : *types)
                types_by_id.insert_or_assign(type.id, type);
        }
        std::map<std::string, core::Symbol, std::less<>> symbols_by_id;
        constexpr std::size_t symbol_snapshot_batch{core::contracts::maximum_project_model_symbol_descriptor_lookup_count};
        for (std::size_t offset{}; offset < symbol_ids.size(); offset += symbol_snapshot_batch) {
            const auto count = std::min(symbol_snapshot_batch, symbol_ids.size() - offset);
            const auto symbols = projection_->symbols_by_identity_checked(
                std::span<const std::string>{symbol_ids}.subspan(offset, count));
            if (!symbols)
                return std::unexpected(symbols.error());
            for (const auto& symbol : *symbols)
                symbols_by_id.insert_or_assign(symbol.id.value(), symbol);
        }
        constexpr std::size_t source_member_owner_batch_size =
            core::contracts::maximum_generated_source_member_owner_batch_size;
        for (std::size_t offset{}; offset < symbol_ids.size(); offset += source_member_owner_batch_size) {
            const auto count = std::min(source_member_owner_batch_size, symbol_ids.size() - offset);
            std::vector<core::GeneratedSourceFileMember> members;
            members.reserve(count);
            for (const auto& symbol_id : std::span<const std::string>{symbol_ids}.subspan(offset, count))
                members.push_back({core::GeneratedSourceEntityKind::global, symbol_id,
                                   core::GeneratedSourceEntityRole::declaration});
            const auto owners = projection_->generated_source_member_owners(members);
            if (!owners)
                return std::unexpected(owners.error());
            for (const auto& owner : *owners)
                source_file_regeneration_seeds.push_back(
                    {owner.file_id});
        }
        for (std::size_t offset{}; offset < type_ids.size(); offset += source_member_owner_batch_size) {
            const auto count = std::min(source_member_owner_batch_size, type_ids.size() - offset);
            std::vector<core::GeneratedSourceFileMember> members;
            members.reserve(count);
            for (const auto& type_id : std::span<const std::string>{type_ids}.subspan(offset, count))
                members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                   core::GeneratedSourceEntityRole::declaration});
            const auto owners = projection_->generated_source_member_owners(members);
            if (!owners)
                return std::unexpected(owners.error());
            for (const auto& owner : *owners)
                source_file_regeneration_seeds.push_back(
                    {owner.file_id});
        }

        for (const auto& assignment : assignments) {
            const auto identity = identity_for(assignment.kind, assignment.id);
            const auto assigned = assigned_name_by_identity.find(identity);
            if (assigned == assigned_name_by_identity.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure, "A scoped entity-name assignment was not materialized"));
            if (assignment.draft_index) {
                auto& draft = normalized[*assignment.draft_index];
                auto fields = core::events::decode_fields(draft.payload);
                const auto original_idempotency_key = draft.idempotency_key;
                fields.insert_or_assign("name", assigned->second);
                if (assignment.kind == EntityKind::function || assignment.kind == EntityKind::data_type)
                    fields.insert_or_assign("source_name", assigned->second);
                if (assignment.kind == EntityKind::global_symbol) {
                    fields.insert_or_assign("source_name_base", assignment.base_name);
                    fields.insert_or_assign("source_name_suffix", std::to_string(suffix_by_identity[identity]));
                }
                draft.payload = core::events::encode_fields(fields);
                draft.idempotency_key = "entity-name-" + core::sha256_digest_hex(
                    original_idempotency_key + "\x1f" + identity + "\x1f" + assignment.namespace_id + "\x1f" +
                    assignment.base_name + "\x1f" + assigned->second);
                continue;
            }

            const auto event_correlation = correlation();
            if (assignment.kind == EntityKind::function) {
                const auto current = functions_by_id.find(assignment.id);
                if (current == functions_by_id.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "A conflicting function name owner disappeared"));
                auto function = current->second;
                function.name = assigned->second;
                function.source_name = assigned->second;
                auto correction = core::events::function_state_changed(
                    config_.id, function, event_correlation, "name-uniqueness", stable_key(assignment));
                correction_events.push_back(std::move(correction));
                direct_functions.push_back(assignment.id);
                affected_keys.push_back({decompilation_index::DependencyEntityKind::function, assignment.id, {}});
            } else if (assignment.kind == EntityKind::data_type) {
                const auto current = types_by_id.find(assignment.id);
                if (current == types_by_id.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "A conflicting data-type name owner disappeared"));
                auto type = current->second;
                type.name = assigned->second;
                type.source_name = assigned->second;
                ++type.revision;
                auto type_keys = project_session_detail::type_refresh_keys(&current->second, &type);
                affected_keys.insert(affected_keys.end(), type_keys.begin(), type_keys.end());
                auto correction = core::events::type_state_changed(config_.id, type, event_correlation);
                correction.idempotency_key = stable_key(assignment);
                correction_events.push_back(std::move(correction));
            } else {
                const auto current = symbols_by_id.find(assignment.id);
                if (current == symbols_by_id.end())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure, "A conflicting global-symbol name owner disappeared"));
                auto symbol = current->second;
                symbol.name = assigned->second;
                symbol.source_name_base = assignment.base_name;
                symbol.source_name_suffix = suffix_by_identity[identity];
                auto correction = core::events::symbol_state_changed(
                    config_.id, symbol, event_correlation, stable_key(assignment));
                correction_events.push_back(std::move(correction));
                affected_keys.push_back({decompilation_index::DependencyEntityKind::global_symbol, assignment.id, {}});
            }
        }
        for (auto& correction : correction_events)
            normalized.insert(normalized.begin(), std::move(correction));
        return std::optional<std::vector<core::events::EventDraft>>{std::move(normalized)};
    }

    /// Assigns one durable project-level name to every member of each affected global-data collision group.
    /// @param drafts One commit frame selected by the serialized coordinator writer lane.
    /// @return A transformed frame only when it contains address-backed data symbols, or the indexed-query diagnostic.
    [[nodiscard]] core::Result<std::optional<std::vector<core::events::EventDraft>>>
    normalize_global_symbol_names(std::span<const core::events::EventDraft> drafts) const {
        struct IncomingSymbol final {
            std::size_t draft_index{};
            std::string id;
            std::string name;
            std::string source_name;
            std::string source_name_base;
            std::string namespace_name;
            std::string address_space;
            std::string address;
            std::uint32_t source_name_suffix{};
        };
        struct Location final {
            std::string source_name_base;
            std::string namespace_name;
            std::string location_key;
            std::string address_space;
            std::string address;
            std::set<std::string, std::less<>> symbol_ids;
            std::uint32_t suffix{};
            bool needs_name_owner_check{};
        };
        struct LocationPlan final {
            Location* location{};
            std::string name;
        };
        struct SymbolAssignment final {
            std::string source_name;
            std::string source_name_base;
            std::string namespace_name;
            std::string name;
            std::uint32_t suffix{};
        };

        telemetry::Span span{"project.global_symbol_name.normalize", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.project.symbol_name.input_event_count", static_cast<std::int64_t>(drafts.size()));

        std::vector<IncomingSymbol> incoming;
        incoming.reserve(drafts.size());
        std::vector<core::contracts::ProjectModelSymbolCollisionCandidate> candidates;
        candidates.reserve(drafts.size());
        std::set<std::pair<std::string, std::string>> unique_candidates;
        for (std::size_t index{}; index < drafts.size(); ++index) {
            const auto& draft = drafts[index];
            if (draft.event_type != "SymbolStateChanged")
                continue;
            const auto fields = core::events::decode_fields(draft.payload);
            if (!core::events::has_supported_symbol_event_schema(draft.schema_version, fields))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Symbol event schema is unsupported during name assignment"));
            const auto read = [&fields](std::string_view key) -> std::string {
                const auto found = fields.find(std::string{key});
                return found == fields.end() ? std::string{} : found->second;
            };
            const auto id = read("id");
            const auto kind = read("kind");
            auto name = read("name");
            auto address = read("address");
            auto address_space = read("address_space");
            if (id.empty() || id != draft.aggregate_id)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Symbol event identity is invalid during name assignment"));
            // Only address-backed data symbols represent project globals. Function names, labels, and external names
            // keep their existing naming policy and do not enter the collision index.
            if (kind != "data" || address.empty())
                continue;
            if (name.empty() || address_space.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Global data symbol has no name or address"));

            auto source_name = read("source_name");
            if (source_name.empty())
                source_name = name;
            auto source_name_base = read("source_name_base");
            if (source_name_base.empty())
                source_name_base = core::source_symbol_identifier(source_name);
            auto namespace_name = read("namespace");
            std::uint32_t suffix{};
            const auto serialized_suffix = read("source_name_suffix");
            if (!serialized_suffix.empty()) {
                const auto [end, error] = std::from_chars(
                    serialized_suffix.data(), serialized_suffix.data() + serialized_suffix.size(), suffix);
                if (error != std::errc{} || end != serialized_suffix.data() + serialized_suffix.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::event_corrupt, "Global data symbol has an invalid name suffix"));
            }
            // A symbol copied for an explicit rename can carry stale collision metadata. Detect that case before
            // retaining its previous source-name group and let the new spelling enter its own indexed group.
            const auto expected_name = core::source_symbol_collision_identifier(source_name_base, suffix);
            if (name != expected_name) {
                source_name = name;
                source_name_base = core::source_symbol_identifier(source_name);
                suffix = 0U;
            }
            if (source_name_base.empty())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::event_corrupt, "Global data symbol has an empty source-name base"));
            if (unique_candidates.emplace(source_name_base, source_name).second)
                candidates.push_back({source_name_base, source_name});
            incoming.push_back({index, id, std::move(name), std::move(source_name), std::move(source_name_base),
                                std::move(namespace_name), std::move(address_space), std::move(address), suffix});
        }
        if (incoming.empty()) {
            span.result("no_global_data_symbols");
            return std::optional<std::vector<core::events::EventDraft>>{};
        }
        if (candidates.size() > core::contracts::maximum_project_model_symbol_collision_candidate_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "One commit frame contains too many distinct global symbol names to normalize",
                "Split the symbol publication into smaller commit frames."));

        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Cannot assign global symbol names without a pinned current project query"));
        auto selected_members = query->symbol_collision_members_checked(candidates);
        if (!selected_members)
            return std::unexpected(selected_members.error());
        span.attribute("recode.project.symbol_name.candidate_count", static_cast<std::int64_t>(candidates.size()));
        span.attribute("recode.project.symbol_name.current_member_count",
                       static_cast<std::int64_t>(selected_members->size()));

        using CollisionGroupKey = std::pair<std::string, std::string>;
        std::map<CollisionGroupKey, std::map<std::string, Location, std::less<>>> groups;
        std::unordered_map<std::string, core::contracts::ProjectModelSymbolCollisionMember> current_by_id;
        std::unordered_map<std::string, std::pair<CollisionGroupKey, std::string>> current_location_by_id;
        std::map<CollisionGroupKey, std::uint32_t> group_max_suffix;
        const auto make_location_key = [](std::string_view address_space, std::string_view address) {
            std::string key;
            key.reserve(address_space.size() + address.size() + 1U);
            key.append(address_space);
            key.push_back('\x1f');
            key.append(address);
            return key;
        };
        for (const auto& member : *selected_members) {
            const auto location_key = make_location_key(member.address_space, member.address);
            const CollisionGroupKey group_key{member.namespace_name, member.source_name_base};
            auto& location = groups[group_key][location_key];
            location.source_name_base = member.source_name_base;
            location.namespace_name = member.namespace_name;
            location.location_key = location_key;
            location.address_space = member.address_space;
            location.address = member.address;
            location.symbol_ids.emplace(member.symbol_id);
            if (member.source_name_suffix != 0U &&
                (location.suffix == 0U || member.source_name_suffix < location.suffix))
                location.suffix = member.source_name_suffix;
            group_max_suffix[group_key] = std::max(group_max_suffix[group_key], member.source_name_suffix);
            current_location_by_id.insert_or_assign(member.symbol_id, std::pair{group_key, location_key});
            current_by_id.insert_or_assign(member.symbol_id, member);
        }

        std::unordered_set<std::string> incoming_ids;
        incoming_ids.reserve(incoming.size());
        std::unordered_map<std::string, const IncomingSymbol*> incoming_by_id;
        incoming_by_id.reserve(incoming.size());
        for (const auto& symbol : incoming) {
            const auto location_key = make_location_key(symbol.address_space, symbol.address);
            const CollisionGroupKey group_key{symbol.namespace_name, symbol.source_name_base};
            if (const auto current_location = current_location_by_id.find(symbol.id);
                current_location != current_location_by_id.end()) {
                const auto& [old_group, old_key] = current_location->second;
                if (old_group != group_key || old_key != location_key) {
                    if (auto old_group_it = groups.find(old_group); old_group_it != groups.end()) {
                        if (auto old = old_group_it->second.find(old_key); old != old_group_it->second.end()) {
                            old->second.symbol_ids.erase(symbol.id);
                            if (old->second.symbol_ids.empty())
                                old_group_it->second.erase(old);
                        }
                        if (old_group_it->second.empty())
                            groups.erase(old_group_it);
                    }
                }
            }
            auto& location = groups[group_key][location_key];
            location.source_name_base = symbol.source_name_base;
            location.namespace_name = symbol.namespace_name;
            location.location_key = location_key;
            location.address_space = symbol.address_space;
            location.address = symbol.address;
            location.symbol_ids.emplace(symbol.id);
            auto suffix = symbol.source_name_suffix;
            if (const auto current = current_by_id.find(symbol.id);
                current != current_by_id.end() &&
                current->second.source_name_base == symbol.source_name_base &&
                current->second.namespace_name == symbol.namespace_name &&
                current->second.source_name == symbol.source_name) {
                suffix = std::max(suffix, current->second.source_name_suffix);
            }
            if (suffix != 0U && (location.suffix == 0U || suffix < location.suffix))
                location.suffix = suffix;
            group_max_suffix[group_key] = std::max(group_max_suffix[group_key], suffix);
            current_location_by_id.insert_or_assign(symbol.id, std::pair{group_key, location_key});
            incoming_ids.emplace(symbol.id);
            incoming_by_id.insert_or_assign(symbol.id, &symbol);
        }

        std::vector<LocationPlan> plans;
        std::unordered_map<std::string, SymbolAssignment> assignment_by_id;
        assignment_by_id.reserve(selected_members->size() + incoming.size());
        for (auto& [group_key, locations] : groups) {
            const auto& [namespace_name, source_name_base] = group_key;
            const bool collides = locations.size() > 1U;
            if (!collides && !locations.empty() && locations.begin()->second.suffix != 0U)
                locations.begin()->second.suffix = 0U;
            bool has_assigned_suffix = std::ranges::any_of(locations, [](const auto& item) {
                return item.second.suffix != 0U;
            });
            auto next_suffix = group_max_suffix[group_key];
            if (collides && !has_assigned_suffix) {
                next_suffix = 0U;
                for (auto& [location_key, location] : locations) {
                    static_cast<void>(location_key);
                    if (next_suffix == std::numeric_limits<std::uint32_t>::max())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch, "Global symbol suffix space is exhausted"));
                    location.suffix = ++next_suffix;
                    location.needs_name_owner_check = true;
                }
            } else if (collides) {
                for (auto& [location_key, location] : locations) {
                    static_cast<void>(location_key);
                    if (location.suffix == 0U) {
                        if (next_suffix == std::numeric_limits<std::uint32_t>::max())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::resource_mismatch, "Global symbol suffix space is exhausted"));
                        location.suffix = ++next_suffix;
                        location.needs_name_owner_check = true;
                    }
                }
            }

            for (auto& [location_key, location] : locations) {
                const auto name = location.suffix == 0U
                                      ? std::string{}
                                      : core::source_symbol_collision_identifier(source_name_base, location.suffix);
                if (location.needs_name_owner_check)
                    plans.push_back({&location, name});
                for (const auto& symbol_id : location.symbol_ids) {
                    std::string source_name;
                    if (const auto current = current_by_id.find(symbol_id); current != current_by_id.end())
                        source_name = current->second.source_name;
                    if (const auto incoming_symbol = incoming_by_id.find(symbol_id);
                        incoming_symbol != incoming_by_id.end())
                        source_name = incoming_symbol->second->source_name;
                    if (source_name.empty())
                        source_name = source_name_base;
                    const auto desired_name = location.suffix == 0U ? source_name_base : name;
                    assignment_by_id.insert_or_assign(
                        symbol_id, SymbolAssignment{std::move(source_name), source_name_base, namespace_name,
                                                    desired_name, location.suffix});
                }
            }
        }

        // Check suffix candidates against the current name index and other names assigned in this same frame. The
        // common case performs one set-oriented indexed lookup; retries happen only for actual occupied candidates.
        if (plans.size() > core::contracts::maximum_project_model_symbol_name_owner_lookup_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "One global-symbol collision frame requires too many exact name checks"));
        span.attribute("recode.project.symbol_name.owner_probe_location_count",
                       static_cast<std::int64_t>(plans.size()));
        std::map<std::pair<std::string, std::string>, std::string> reserved_names;
        for (const auto& [group_key, locations] : groups) {
            const auto& [namespace_name, source_name_base] = group_key;
            for (const auto& [location_key, location] : locations) {
                if (location.suffix == 0U) {
                    for (const auto& symbol_id : location.symbol_ids) {
                        const auto assignment = assignment_by_id.find(symbol_id);
                        if (assignment != assignment_by_id.end()) {
                            const auto source_identifier =
                                core::source_symbol_identifier(assignment->second.source_name);
                            reserved_names.try_emplace(
                                std::pair{namespace_name, source_identifier},
                                namespace_name + "\x1f" + source_name_base + "\x1f" + location_key);
                        }
                    }
                }
            }
        }

        std::vector<LocationPlan*> pending_plans;
        pending_plans.reserve(plans.size());
        for (auto& plan : plans)
            pending_plans.push_back(&plan);
        std::map<std::pair<std::string, std::string>, std::vector<std::string>> owners_by_name;
        std::set<std::pair<std::string, std::string>> checked_names;
        constexpr std::size_t maximum_name_conflict_probe_rounds{64U};
        std::size_t probe_round{};
        while (!pending_plans.empty()) {
            if (++probe_round > maximum_name_conflict_probe_rounds)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::resource_mismatch,
                    "Global symbol name suffix allocation encountered too many occupied candidates"));
            std::vector<core::contracts::ProjectModelSymbolNameOwnerCandidate> names_to_check;
            for (const auto* plan : pending_plans) {
                const auto name = core::source_symbol_collision_identifier(
                    plan->location->source_name_base, plan->location->suffix);
                const auto candidate_key = std::pair{plan->location->namespace_name, name};
                if (checked_names.emplace(candidate_key).second)
                    names_to_check.push_back({name, plan->location->namespace_name});
            }
            if (!names_to_check.empty()) {
                auto owners = query->symbol_name_owners_checked(names_to_check);
                if (!owners)
                    return std::unexpected(owners.error());
                for (const auto& name : names_to_check)
                    owners_by_name.try_emplace(std::pair{name.namespace_name, name.name});
                for (const auto& owner : *owners)
                    owners_by_name[{owner.namespace_name, owner.name}].push_back(owner.symbol_id);
            }

            std::vector<LocationPlan*> retry_plans;
            for (auto* plan : pending_plans) {
                const auto candidate = core::source_symbol_collision_identifier(
                    plan->location->source_name_base, plan->location->suffix);
                const auto location_identity =
                    plan->location->namespace_name + "\x1f" + plan->location->source_name_base + "\x1f" +
                    plan->location->location_key;
                const auto scoped_candidate = std::pair{plan->location->namespace_name, candidate};
                bool conflict{};
                if (const auto reserved = reserved_names.find(scoped_candidate);
                    reserved != reserved_names.end() && reserved->second != location_identity)
                    conflict = true;
                if (const auto owners = owners_by_name.find(scoped_candidate); owners != owners_by_name.end()) {
                    for (const auto& owner_id : owners->second) {
                        if (plan->location->symbol_ids.contains(owner_id))
                            continue;
                        const auto desired = assignment_by_id.find(owner_id);
                        if (desired != assignment_by_id.end() && desired->second.name != candidate)
                            continue;
                        conflict = true;
                        break;
                    }
                }
                if (conflict) {
                    if (plan->location->suffix == std::numeric_limits<std::uint32_t>::max())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_mismatch, "Global symbol suffix space is exhausted"));
                    ++plan->location->suffix;
                    plan->name = core::source_symbol_collision_identifier(
                        plan->location->source_name_base, plan->location->suffix);
                    for (const auto& symbol_id : plan->location->symbol_ids)
                        if (auto assignment = assignment_by_id.find(symbol_id); assignment != assignment_by_id.end()) {
                            assignment->second.suffix = plan->location->suffix;
                            assignment->second.name = plan->name;
                        }
                    retry_plans.push_back(plan);
                } else {
                    reserved_names.insert_or_assign(scoped_candidate, location_identity);
                }
            }
            pending_plans = std::move(retry_plans);
        }

        std::vector<std::string> identities_to_refresh;
        for (const auto& member : *selected_members) {
            if (incoming_ids.contains(member.symbol_id))
                continue;
            const auto assignment = assignment_by_id.find(member.symbol_id);
            if (assignment == assignment_by_id.end())
                continue;
            if (member.name != assignment->second.name ||
                member.stored_source_name_base != assignment->second.source_name_base ||
                member.source_name_suffix != assignment->second.suffix ||
                member.source_name != assignment->second.source_name)
                identities_to_refresh.push_back(member.symbol_id);
        }
        if (identities_to_refresh.size() > core::contracts::maximum_project_model_symbol_name_owner_lookup_count)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_mismatch,
                "One global-symbol collision group requires too many existing symbols to rename"));

        std::unordered_map<std::string, core::Symbol> current_symbols_to_rename;
        constexpr std::size_t symbol_identity_chunk_size{4'096U};
        current_symbols_to_rename.reserve(identities_to_refresh.size());
        for (std::size_t offset{}; offset < identities_to_refresh.size(); offset += symbol_identity_chunk_size) {
            const auto count = std::min(symbol_identity_chunk_size, identities_to_refresh.size() - offset);
            auto current_symbols = query->symbols_by_identity_checked(
                std::span<const std::string>{identities_to_refresh}.subspan(offset, count));
            if (!current_symbols)
                return std::unexpected(current_symbols.error());
            for (auto& symbol : *current_symbols)
                current_symbols_to_rename.insert_or_assign(symbol.id.value(), std::move(symbol));
        }

        std::map<CollisionGroupKey, const core::events::EventDraft*> cause_by_base;
        std::map<std::string, const core::events::EventDraft*, std::less<>> cause_by_source_name_base;
        for (const auto& symbol : incoming)
        {
            const auto* cause = &drafts[symbol.draft_index];
            cause_by_base.try_emplace(CollisionGroupKey{symbol.namespace_name, symbol.source_name_base}, cause);
            cause_by_source_name_base.try_emplace(symbol.source_name_base, cause);
        }
        std::vector<core::events::EventDraft> normalized;
        normalized.reserve(drafts.size() + identities_to_refresh.size());
        for (const auto& member : *selected_members) {
            if (incoming_ids.contains(member.symbol_id))
                continue;
            const auto assignment = assignment_by_id.find(member.symbol_id);
            const auto current_symbol = current_symbols_to_rename.find(member.symbol_id);
            if (assignment == assignment_by_id.end() || current_symbol == current_symbols_to_rename.end())
                continue;
            auto symbol = current_symbol->second;
            symbol.name = assignment->second.name;
            symbol.source_name = assignment->second.source_name;
            symbol.source_name_base = assignment->second.source_name_base;
            symbol.source_name_suffix = assignment->second.suffix;
            const auto cause = cause_by_base.find(
                CollisionGroupKey{assignment->second.namespace_name, assignment->second.source_name_base});
            const auto matching_base_cause = cause_by_source_name_base.find(assignment->second.source_name_base);
            const auto* cause_draft = cause != cause_by_base.end()
                                          ? cause->second
                                          : matching_base_cause != cause_by_source_name_base.end()
                                                ? matching_base_cause->second
                                                : nullptr;
            if (cause_draft == nullptr) {
                std::string available_causes;
                for (const auto& [key, draft] : cause_by_base) {
                    static_cast<void>(draft);
                    if (!available_causes.empty())
                        available_causes += ", ";
                    available_causes += "[namespace='" + key.first + "', base='" + key.second + "']";
                    if (available_causes.size() > 2'048U) {
                        available_causes += "...";
                        break;
                    }
                }
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "A global-symbol collision repair has no source commit to correlate with; target namespace='" +
                        assignment->second.namespace_name + "', base='" + assignment->second.source_name_base +
                        "', incoming causes=" + available_causes));
            }
            auto correction = core::events::symbol_state_changed(config_.id, symbol, cause_draft->correlation);
            const auto idempotency_seed = cause_draft->idempotency_key + "\x1f" + symbol.id.value() + "\x1f" +
                                          assignment->second.source_name_base + "\x1f" +
                                          std::to_string(assignment->second.suffix) + "\x1f" +
                                          core::sha256_digest_hex(correction.payload);
            correction.idempotency_key = "symbol-name-" + core::sha256_digest_hex(idempotency_seed);
            normalized.push_back(std::move(correction));
        }

        std::unordered_map<std::size_t, SymbolAssignment> assignments_by_draft;
        assignments_by_draft.reserve(incoming.size());
        for (std::size_t index{}; index < incoming.size(); ++index) {
            const auto& symbol = incoming[index];
            const auto assignment = assignment_by_id.find(symbol.id);
            if (assignment != assignment_by_id.end())
                assignments_by_draft.insert_or_assign(symbol.draft_index, assignment->second);
        }
        for (std::size_t index{}; index < drafts.size(); ++index) {
            const auto assignment = assignments_by_draft.find(index);
            if (assignment == assignments_by_draft.end()) {
                normalized.push_back(drafts[index]);
                continue;
            }
            auto draft = drafts[index];
            auto fields = core::events::decode_fields(draft.payload);
            const auto read = [&fields](std::string_view key) -> std::string_view {
                const auto found = fields.find(std::string{key});
                return found == fields.end() ? std::string_view{} : std::string_view{found->second};
            };
            const auto assigned_suffix = std::to_string(assignment->second.suffix);
            const bool assignment_changed =
                draft.schema_version != core::events::symbol_event_schema_version ||
                read("name") != std::string_view{assignment->second.name} ||
                read("source_name") != std::string_view{assignment->second.source_name} ||
                read("source_name_base") != std::string_view{assignment->second.source_name_base} ||
                read("source_name_suffix") != std::string_view{assigned_suffix};
            if (assignment_changed) {
                fields.insert_or_assign("name", assignment->second.name);
                fields.insert_or_assign("source_name", assignment->second.source_name);
                fields.insert_or_assign("source_name_base", assignment->second.source_name_base);
                fields.insert_or_assign("source_name_suffix", assigned_suffix);
                draft.schema_version = core::events::symbol_event_schema_version;
                draft.payload = core::events::encode_fields(fields);
                // A replay can acquire a different durable suffix after another address joins the collision group.
                // Namespace the normalized form by its assigned suffix so the producer's prior payload remains a
                // valid historical idempotency entry while repeated normalization of this form stays idempotent.
                if (!draft.idempotency_key.empty()) {
                    const auto idempotency_seed = draft.idempotency_key + "\x1f" + assigned_suffix;
                    draft.idempotency_key = "symbol-name-" + core::sha256_digest_hex(idempotency_seed);
                }
            }
            normalized.push_back(std::move(draft));
        }
        span.attribute("recode.project.symbol_name.output_event_count",
                       static_cast<std::int64_t>(normalized.size()));
        span.result("global_symbol_names_assigned");
        return std::optional<std::vector<core::events::EventDraft>>{std::move(normalized)};
    }

    /// Appends drafts and applies them through the coordinator while updating lifecycle revision.
    /// @param drafts Event drafts to append and apply in one commit.
    /// @param expected Expected current project revision for optimistic concurrency.
    /// @param refresh_keys Stable dependencies whose indexed users must be refreshed for this mutation.
    /// @param direct_refresh_functions Functions changed directly by the mutation even if they have no inbound edge.
    /// @param regenerate_masm_companions Whether the refresh should settle MASM companions after publishing C++.
    [[nodiscard]] core::Result<core::contracts::AppendResult> commit(std::span<const core::events::EventDraft> drafts,
                                                                     std::optional<core::Revision> expected,
                                                                     std::vector<decompilation_index::DependencyKey> refresh_keys = {},
                                                                     std::vector<std::string> direct_refresh_functions = {},
                                                                     std::vector<core::SourceFileIdentity> include_file_seeds = {},
                                                                     std::vector<core::SourceFileIdentity>
                                                                         source_file_regeneration_seeds = {},
                                                                     project_session_detail::DurableTaskOptions
                                                                         task_options = {},
                                                                     bool regenerate_masm_companions = true) {
        telemetry::Span span{"project.event_commit", telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "event_bus"};
        span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        // Shutdown rejects user/project writes but keeps exactly one cancelled run marker writable until analysis exits.
        const bool cancelled_run_terminal = drafts.size() == 1U &&
                                            drafts.front().event_type == "AnalysisRunStateChanged" &&
                                            drafts.front().idempotency_key.ends_with("-cancelled");
        // A closing project must still persist its terminal cancellation event so observers can finish the run.
        if (state_.status == ProjectStatus::closed ||
            (state_.status == ProjectStatus::closing && !cancelled_run_terminal)) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closed or closing",
                                                 "Retry the operation after opening the project again.");
            span.fail(error, "project_shutdown");
            return std::unexpected(error);
        }
        projections::ProjectionCommitHooks hooks;
        struct NameRefreshImpact final {
            std::vector<decompilation_index::DependencyKey> keys;
            std::vector<std::string> direct_functions;
            std::vector<core::SourceFileIdentity> source_files;
            bool function_registry_unchanged{};
        };
        auto name_refresh = std::make_shared<NameRefreshImpact>();
        hooks.transform_drafts = [this, name_refresh](core::Revision current_revision,
                                        std::span<const core::events::EventDraft> current_drafts) {
            static_cast<void>(current_revision);
            name_refresh->keys.clear();
            name_refresh->direct_functions.clear();
            name_refresh->source_files.clear();
            auto normalized_namespaces = normalize_event_namespace_ids(current_drafts);
            if (!normalized_namespaces)
                return core::Result<std::optional<std::vector<core::events::EventDraft>>>{
                    std::unexpected(normalized_namespaces.error())};
            const auto namespace_drafts = normalized_namespaces->has_value()
                                              ? std::span<const core::events::EventDraft>{**normalized_namespaces}
                                              : current_drafts;
            auto normalized_symbols = normalize_global_symbol_names(namespace_drafts);
            if (!normalized_symbols)
                return core::Result<std::optional<std::vector<core::events::EventDraft>>>{
                    std::unexpected(normalized_symbols.error())};
            const auto symbol_drafts = normalized_symbols->has_value()
                                           ? std::span<const core::events::EventDraft>{**normalized_symbols}
                                           : namespace_drafts;
            auto normalized_names = normalize_project_entity_names(
                symbol_drafts, name_refresh->keys, name_refresh->direct_functions, name_refresh->source_files);
            if (!normalized_names)
                return core::Result<std::optional<std::vector<core::events::EventDraft>>>{
                    std::unexpected(normalized_names.error())};
            if (normalized_names->has_value())
                return normalized_names;
            if (normalized_symbols->has_value())
                return normalized_symbols;
            return normalized_namespaces;
        };
        auto gate_batch_id = std::make_shared<std::optional<std::int64_t>>();
        hooks.before_append =
            [this, gate_batch_id, name_refresh, refresh_keys = std::move(refresh_keys),
             direct_refresh_functions = std::move(direct_refresh_functions),
             include_file_seeds = std::move(include_file_seeds),
             source_file_regeneration_seeds = std::move(source_file_regeneration_seeds), task_options,
             regenerate_masm_companions](
                core::Revision current_revision, std::span<const core::events::EventDraft> current_drafts) {
                name_refresh->function_registry_unchanged =
                    project_session_detail::preserves_function_registry_revision(current_drafts);
                auto combined_keys = refresh_keys;
                combined_keys.insert(combined_keys.end(), name_refresh->keys.begin(), name_refresh->keys.end());
                auto combined_functions = direct_refresh_functions;
                combined_functions.insert(combined_functions.end(), name_refresh->direct_functions.begin(),
                                          name_refresh->direct_functions.end());
                std::ranges::sort(combined_functions);
                combined_functions.erase(std::unique(combined_functions.begin(), combined_functions.end()),
                                         combined_functions.end());
                auto combined_source_files = source_file_regeneration_seeds;
                combined_source_files.insert(combined_source_files.end(), name_refresh->source_files.begin(),
                                             name_refresh->source_files.end());
                std::ranges::sort(combined_source_files);
                combined_source_files.erase(std::unique(combined_source_files.begin(), combined_source_files.end()),
                                            combined_source_files.end());
                if (combined_keys.empty() && combined_functions.empty() && include_file_seeds.empty() &&
                    combined_source_files.empty())
                    return core::Result<void>{};
                constexpr std::size_t source_seed_page_size{256U};
                const auto page_count = std::max<std::size_t>(
                    1U, (combined_source_files.size() + source_seed_page_size - 1U) / source_seed_page_size);
                for (std::size_t page{}; page < page_count; ++page) {
                    const auto offset = page * source_seed_page_size;
                    const auto count = std::min(source_seed_page_size, combined_source_files.size() - offset);
                    std::vector<core::SourceFileIdentity> source_page;
                    if (count != 0U)
                        source_page.insert(source_page.end(), combined_source_files.begin() + offset,
                                           combined_source_files.begin() + offset + count);
                    const bool first_page = page == 0U;
                    const auto prepared = prepare_mutation_refresh(
                        current_revision, current_drafts,
                        first_page ? combined_keys : std::vector<decompilation_index::DependencyKey>{},
                        first_page ? combined_functions : std::vector<std::string>{}, gate_batch_id, task_options, 20,
                        true, {}, false, task_options.source_overlay_revision,
                        first_page ? include_file_seeds : std::vector<core::SourceFileIdentity>{}, source_page,
                        regenerate_masm_companions);
                    if (!prepared)
                        return prepared;
                }
                return core::Result<void>{};
            };
        hooks.after_boundary = [this, gate_batch_id](std::string_view boundary) -> core::Result<void> {
            if (!*gate_batch_id)
                return {};
            if (boundary != "append_failed" && boundary != "projection_visible")
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Unknown project refresh gate boundary"));
            const auto released = task_queue_->release_batch(**gate_batch_id);
            if (!released)
                return std::unexpected(released.error());
            gate_batch_id->reset();
            if (task_dispatcher_)
                task_dispatcher_->wake();
            return {};
        };
        auto committed = coordinator_.commit(config_.id, drafts, expected, std::move(hooks));
        if (committed) {
            state_.revision = committed->committed_revision;
            if (name_refresh->function_registry_unchanged)
                advance_dependency_index_across_non_function_revision(committed->previous_revision.value,
                                                                      committed->committed_revision.value);
            span.result("ok");
        } else {
            span.fail("Project event batch commit failed");
        }
        return committed;
    }

    /// Publishes a potentially large logical operation as bounded visible chunks and tracks its completed prefix.
    /// @param drafts Ordered event drafts whose stable idempotency keys make a partial retry safe.
    /// @param expected Expected current project revision checked before the first chunk when supplied.
    /// @return Compact final revision/count summary or a diagnostic that identifies a committed partial operation.
    [[nodiscard]] core::Result<core::contracts::ChunkedCommitSummary>
    commit_chunked(std::span<const core::events::EventDraft> drafts, std::optional<core::Revision> expected,
                   std::vector<decompilation_index::DependencyKey> refresh_keys = {},
                   std::vector<std::string> direct_refresh_functions = {},
                   bool allow_generated_source_revision_rebase = false) {
        telemetry::Span span{"project.event_commit_chunked", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "event_bus"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.event.count", static_cast<std::int64_t>(drafts.size()));
        const bool cancelled_run_terminal = drafts.size() == 1U &&
                                            drafts.front().event_type == "AnalysisRunStateChanged" &&
                                            drafts.front().idempotency_key.ends_with("-cancelled");
        if (state_.status == ProjectStatus::closed ||
            (state_.status == ProjectStatus::closing && !cancelled_run_terminal)) {
            const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                 "Project is closed or closing",
                                                 "Retry the operation after opening the project again.");
            span.fail(error, "project_shutdown");
            return std::unexpected(error);
        }
        projections::ProjectionCommitHooks hooks;
        if (allow_generated_source_revision_rebase) {
            hooks.rebase_revision = [this](core::Revision original, core::Revision current) {
                const auto safe = generated_source_events_only(original, current);
                if (safe && *safe) {
                    telemetry::log(
                        telemetry::Severity::info, "analysis",
                        "Analysis commit rebased over generated-source state events",
                        std::array{telemetry::Field{"recode.project.id", config_.id.value()},
                                   telemetry::Field{"recode.project.revision.original_expected",
                                                    static_cast<std::int64_t>(original.value)},
                                   telemetry::Field{"recode.project.revision.rebased_to",
                                                    static_cast<std::int64_t>(current.value)},
                                   telemetry::Field{"recode.project.revision.intervening_event_count",
                                                    static_cast<std::int64_t>(current.value - original.value)}});
                }
                return safe;
            };
        }
        struct NameRefreshImpact final {
            std::vector<decompilation_index::DependencyKey> keys;
            std::vector<std::string> direct_functions;
            std::vector<core::SourceFileIdentity> source_files;
        };
        auto name_refresh = std::make_shared<NameRefreshImpact>();
        hooks.transform_drafts = [this, name_refresh](core::Revision current_revision,
                                        std::span<const core::events::EventDraft> current_drafts) {
            static_cast<void>(current_revision);
            name_refresh->keys.clear();
            name_refresh->direct_functions.clear();
            name_refresh->source_files.clear();
            auto normalized_namespaces = normalize_event_namespace_ids(current_drafts);
            if (!normalized_namespaces)
                return core::Result<std::optional<std::vector<core::events::EventDraft>>>{
                    std::unexpected(normalized_namespaces.error())};
            const auto namespace_drafts = normalized_namespaces->has_value()
                                              ? std::span<const core::events::EventDraft>{**normalized_namespaces}
                                              : current_drafts;
            auto normalized_symbols = normalize_global_symbol_names(namespace_drafts);
            if (!normalized_symbols)
                return core::Result<std::optional<std::vector<core::events::EventDraft>>>{
                    std::unexpected(normalized_symbols.error())};
            const auto symbol_drafts = normalized_symbols->has_value()
                                           ? std::span<const core::events::EventDraft>{**normalized_symbols}
                                           : namespace_drafts;
            auto normalized_names = normalize_project_entity_names(
                symbol_drafts, name_refresh->keys, name_refresh->direct_functions, name_refresh->source_files);
            if (!normalized_names)
                return core::Result<std::optional<std::vector<core::events::EventDraft>>>{
                    std::unexpected(normalized_names.error())};
            if (normalized_names->has_value())
                return normalized_names;
            if (normalized_symbols->has_value())
                return normalized_symbols;
            return normalized_namespaces;
        };
        auto gate_batch_id = std::make_shared<std::optional<std::int64_t>>();
        hooks.before_append =
            [this, gate_batch_id, name_refresh, refresh_keys = std::move(refresh_keys),
             direct_refresh_functions = std::move(direct_refresh_functions)](
                core::Revision current_revision, std::span<const core::events::EventDraft> current_drafts) {
                auto combined_keys = refresh_keys;
                combined_keys.insert(combined_keys.end(), name_refresh->keys.begin(), name_refresh->keys.end());
                auto combined_functions = direct_refresh_functions;
                combined_functions.insert(combined_functions.end(), name_refresh->direct_functions.begin(),
                                          name_refresh->direct_functions.end());
                std::ranges::sort(combined_functions);
                combined_functions.erase(std::unique(combined_functions.begin(), combined_functions.end()),
                                         combined_functions.end());
                auto combined_source_files = name_refresh->source_files;
                std::ranges::sort(combined_source_files);
                combined_source_files.erase(std::unique(combined_source_files.begin(), combined_source_files.end()),
                                            combined_source_files.end());
                if (combined_keys.empty() && combined_functions.empty() && combined_source_files.empty())
                    return core::Result<void>{};
                constexpr std::size_t source_seed_page_size{256U};
                const auto page_count = std::max<std::size_t>(
                    1U, (combined_source_files.size() + source_seed_page_size - 1U) / source_seed_page_size);
                for (std::size_t page{}; page < page_count; ++page) {
                    const auto offset = page * source_seed_page_size;
                    const auto count = std::min(source_seed_page_size, combined_source_files.size() - offset);
                    std::vector<core::SourceFileIdentity> source_page;
                    if (count != 0U)
                        source_page.insert(source_page.end(), combined_source_files.begin() + offset,
                                           combined_source_files.begin() + offset + count);
                    const bool first_page = page == 0U;
                    const auto prepared = prepare_mutation_refresh(
                        current_revision, current_drafts,
                        first_page ? combined_keys : std::vector<decompilation_index::DependencyKey>{},
                        first_page ? combined_functions : std::vector<std::string>{}, gate_batch_id,
                        project_session_detail::DurableTaskOptions{}, 20, true, {}, false, 0U,
                        std::vector<core::SourceFileIdentity>{}, source_page);
                    if (!prepared)
                        return prepared;
                }
                return core::Result<void>{};
            };
        hooks.after_boundary = [this, gate_batch_id](std::string_view boundary) -> core::Result<void> {
            if (!*gate_batch_id)
                return {};
            if (boundary != "append_failed" && boundary != "projection_visible")
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Unknown project refresh gate boundary"));
            const auto released = task_queue_->release_batch(**gate_batch_id);
            if (!released)
                return std::unexpected(released.error());
            gate_batch_id->reset();
            if (task_dispatcher_)
                task_dispatcher_->wake();
            return {};
        };
        auto committed = coordinator_.commit_chunked(config_.id, drafts, expected, std::move(hooks));
        // A later frame can fail after earlier frames became visible; read the actual projection checkpoint so the
        // lifecycle state keeps the successfully published prefix instead of reporting its pre-operation revision.
        state_.revision = projection_->checkpoint();
        if (!committed) {
            span.attribute("recode.project.revision.visible", static_cast<std::int64_t>(state_.revision.value));
            span.fail(committed.error(), "chunked_commit");
            return std::unexpected(committed.error());
        }
        span.attribute("recode.project.revision.previous",
                       static_cast<std::int64_t>(committed->previous_revision.value));
        span.attribute("recode.project.revision.committed",
                       static_cast<std::int64_t>(committed->committed_revision.value));
        span.attribute("recode.project.commit.chunk_count", static_cast<std::int64_t>(committed->chunk_count));
        span.attribute("recode.project.commit.event_count",
                       static_cast<std::int64_t>(committed->committed_event_count));
        span.result("published");
        return committed;
    }

    /// Confirms a small contiguous revision interval contains only derived source-file state events.
    /// @param after Exclusive revision at the start of the inspected interval.
    /// @param through Inclusive revision at its end.
    /// @return True when every intervening event is a generated-source update; false when not safely bounded.
    [[nodiscard]] core::Result<bool> generated_source_events_only(core::Revision after,
                                                                  core::Revision through) const {
        constexpr std::uint64_t maximum_intervening_events{4096U};
        if (through.value <= after.value || through.value - after.value > maximum_intervening_events)
            return false;
        const auto event_types = projection_store_->event_types_between(
            config_.id, after, through, static_cast<std::size_t>(maximum_intervening_events));
        if (!event_types)
            return std::unexpected(event_types.error());
        return !event_types->empty() && std::ranges::all_of(*event_types, [](const auto& event_type) {
                   return event_type == "GeneratedSourceFileStateChanged";
               });
    }

    /// Decodes a bounded entry-point window using the canonical Sleigh service.
    /// @param entry Function entry address to decode.
    /// @param upper_bound Optional exclusive address bound for the decode range.
    [[nodiscard]] core::Result<core::contracts::DecodeBatchResult> decode_entry(
        core::Address entry,
        const core::CorrelationId& /* Correlation identity attached to decoded instructions and emitted events. */,
        std::optional<core::Address> upper_bound) const {
        const auto current_operation_id = telemetry::current_operation_id();
        const auto operation_id = current_operation_id.empty() ? telemetry::make_operation_id() : current_operation_id;
        telemetry::Span span{"project.decode_entry", operation_id, telemetry::SpanKind::internal, "sleigh"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.decode.entry", core::format_address(entry));
        span.attribute("recode.decode.entry_space", entry.space.name());
        span.attribute("recode.decode.entry_offset_hex", std::format("0x{:x}", entry.offset));
        span.attribute("recode.decode.upper_bound", upper_bound ? core::format_address(*upper_bound) : "unbounded");
        if (upper_bound) {
            span.attribute("recode.decode.upper_bound_space", upper_bound->space.name());
            span.attribute("recode.decode.upper_bound_offset_hex", std::format("0x{:x}", upper_bound->offset));
        }
        span.attribute("recode.decode.processor_context", "x86_64_pe32_plus");
        span.attribute("recode.decode.instruction_limit", std::int64_t{256});
        if (!decoder_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Sleigh decoder is not initialized");
            span.fail(error, "decoder_acquisition");
            return std::unexpected(error);
        }
        core::contracts::DecodeBatchResult result;
        // The x86-64 SLA requires the same processor context used by the
        // Sleigh contract tests; an empty context silently selects legacy
        // 16-bit decoding for a PE32+ image.
        const core::ProcessorContext context{{{"addrsize", 2}, {"opsize", 1}, {"rexprefix", 0}, {"longMode", 1}}};
        std::set<core::Address> pending{entry};
        std::set<core::Address> visited;
        std::size_t image_read_failures{};
        std::size_t decode_failures{};
        std::size_t upper_bound_rejections{};
        std::size_t lower_bound_rejections{};
        std::size_t terminal_stops{};
        std::size_t zero_length_stops{};
        std::size_t trace_sample_count{};
        std::size_t trace_samples_suppressed{};
        std::string trace_samples;
        constexpr std::size_t maximum_trace_samples = 12U;
        const auto sample_address = [&](std::string_view reason, const core::Address& address) {
            if (!telemetry::enabled(telemetry::Severity::trace, "sleigh"))
                return;
            if (trace_sample_count >= maximum_trace_samples) {
                ++trace_samples_suppressed;
                return;
            }
            if (!trace_samples.empty())
                trace_samples.push_back(';');
            trace_samples.append(reason);
            trace_samples.push_back(':');
            trace_samples.append(core::format_address(address));
            ++trace_sample_count;
        };
        while (!pending.empty() && result.instructions.size() < 256U) {
            const auto address = *pending.begin();
            pending.erase(pending.begin());
            if (!visited.insert(address).second)
                continue;
            if (upper_bound && address >= *upper_bound) {
                ++upper_bound_rejections;
                sample_address("upper_bound", address);
                continue;
            }
            auto bytes = image_->read(address, 16);
            if (!bytes) {
                ++image_read_failures;
                sample_address("image_read_failed", address);
                continue;
            }
            core::contracts::DecodeRequest request{address, std::move(*bytes), context};
            auto decoded = decoder_->decode(request);
            if (!decoded) {
                ++decode_failures;
                sample_address("decode_failed", address);
                continue;
            }
            result.instructions.push_back(std::move(*decoded));
            const auto& instruction = result.instructions.back();
            if (instruction.flow.terminal) {
                ++terminal_stops;
                continue;
            }
            if (instruction.length == 0) {
                ++zero_length_stops;
                continue;
            }
            const auto next = instruction.address + instruction.length;
            if (instruction.flow.has_fallthrough) {
                const core::Address fallthrough{entry.space, next};
                if (!upper_bound || fallthrough < *upper_bound)
                    pending.insert(fallthrough);
                else {
                    ++upper_bound_rejections;
                    sample_address("fallthrough_upper_bound", fallthrough);
                }
            }
            if (instruction.flow.target && (instruction.flow.kind == core::FlowKind::branch ||
                                            instruction.flow.kind == core::FlowKind::conditional_branch)) {
                const core::Address target{entry.space, instruction.flow.target->offset};
                if (upper_bound && target >= *upper_bound) {
                    ++upper_bound_rejections;
                    sample_address("branch_upper_bound", target);
                } else if (target.offset < entry.offset) {
                    ++lower_bound_rejections;
                    sample_address("branch_before_entry", target);
                } else {
                    pending.insert(target);
                }
            }
        }
        const bool instruction_limit_reached = result.instructions.size() >= 256U && !pending.empty();
        const auto stop_reason = result.instructions.empty() ? "no_decoded_instructions"
                                 : instruction_limit_reached ? "instruction_cap_reached"
                                                             : "window_exhausted";
        std::ranges::sort(result.instructions,
                          [](const auto& left, const auto& right) { return left.address < right.address; });
        span.attribute("recode.decode.visited_address_count", static_cast<std::int64_t>(visited.size()));
        span.attribute("recode.decode.instruction_count", static_cast<std::int64_t>(result.instructions.size()));
        span.attribute("recode.decode.image_read_failure_count", static_cast<std::int64_t>(image_read_failures));
        span.attribute("recode.decode.instruction_decode_failure_count", static_cast<std::int64_t>(decode_failures));
        span.attribute("recode.decode.upper_bound_rejection_count", static_cast<std::int64_t>(upper_bound_rejections));
        span.attribute("recode.decode.lower_bound_rejection_count", static_cast<std::int64_t>(lower_bound_rejections));
        span.attribute("recode.decode.terminal_stop_count", static_cast<std::int64_t>(terminal_stops));
        span.attribute("recode.decode.zero_length_stop_count", static_cast<std::int64_t>(zero_length_stops));
        span.attribute("recode.decode.pending_address_count", static_cast<std::int64_t>(pending.size()));
        span.attribute("recode.decode.instruction_limit_reached", instruction_limit_reached);
        span.attribute("recode.decode.stop_reason", stop_reason);
        span.result(result.instructions.empty() ? "no_decoded_instructions" : stop_reason);
        telemetry::log(telemetry::Severity::debug, "sleigh", "Entry-point decode window completed",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.decode.entry", core::format_address(entry)},
                                  telemetry::Field{"recode.decode.stop_reason", std::string{stop_reason}},
                                  telemetry::Field{"recode.decode.visited_address_count",
                                                   static_cast<std::int64_t>(visited.size())},
                                  telemetry::Field{"recode.decode.instruction_count",
                                                   static_cast<std::int64_t>(result.instructions.size())},
                                  telemetry::Field{"recode.decode.image_read_failure_count",
                                                   static_cast<std::int64_t>(image_read_failures)},
                                  telemetry::Field{"recode.decode.instruction_decode_failure_count",
                                                   static_cast<std::int64_t>(decode_failures)},
                                  telemetry::Field{"recode.decode.pending_address_count",
                                                   static_cast<std::int64_t>(pending.size())},
                                  telemetry::Field{"recode.decode.instruction_limit_reached",
                                                   instruction_limit_reached}});
        telemetry::log(telemetry::Severity::trace, "sleigh", "Entry-point decode decision samples",
                       std::array{telemetry::Field{"recode.decode.decision_samples", std::move(trace_samples)},
                                  telemetry::Field{"recode.decode.decision_sample_limit",
                                                   static_cast<std::int64_t>(maximum_trace_samples)},
                                  telemetry::Field{"recode.decode.decision_samples_suppressed",
                                                   static_cast<std::int64_t>(trace_samples_suppressed)},
                                  telemetry::Field{"recode.decode.decision_samples_truncated",
                                                   trace_samples_suppressed > 0U}});
        return result;
    }

    /// Returns a completed task containing a deterministic error without exposing a null task.
    /// @param error Failure value to format or propagate.
    template <class T> [[nodiscard]] workers::Task<T> submit_error(core::Error error) {
        auto submitted = workers_->submit(
            config_.id, workers::WorkPriority::interactive,
            [error = std::move(error)](workers::CancellationToken) { return T{std::unexpected(error)}; });
        if (!submitted)
            throw std::runtime_error(submitted.error().message);
        return std::move(*submitted);
    }

    /// Handles one typed command payload and maps the result into a response.
    /// @param request Typed request containing the caller's inputs for this operation.
    template <class Command>
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const Command& /* Command variant rejected when no specialized handler is available. */,
                   const core::contracts::CommandRequest& request) {
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::rejected,
                                                std::nullopt,
                                                {},
                                                std::nullopt,
                                                {core::Diagnostic{core::Severity::warning,
                                                                  core::DiagnosticCode::unsupported,
                                                                  "Command is not enabled by this project session",
                                                                  {},
                                                                  {}}}};
    }

    /// Dispatches the primary-load command through the lifecycle method.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse> handle_command(
        const core::contracts::LoadPrimaryBinary& /* Request to load the project's primary binary artifact. */,
        const core::contracts::CommandRequest& request) {
        auto loaded = load_primary_binary();
        if (!loaded)
            return std::unexpected(loaded.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{loaded->revision},
                                                {},
                                                loaded->revision,
                                                {}};
    }

    /// Dispatches the analysis-start command through the lifecycle method.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::StartAnalysis& /* Request to start the project's configured analysis run. */,
                   const core::contracts::CommandRequest& request) {
        auto summary = analyze();
        if (!summary)
            return std::unexpected(summary.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{summary->committed_revision},
                                                {},
                                                summary->committed_revision,
                                                {}};
    }

    /// Persists a user rename in the direct function snapshot event stream.
    /// @param command Typed rename request containing the function entry and replacement name.
    /// @param request Typed command metadata containing correlation, idempotency, and revision expectations.
    /// @return Completed command response or the commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RenameFunction& command, const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Cannot rename an unknown function"));
        if (command.namespace_name && *command.namespace_name != current->namespace_name) {
            current->namespace_name = *command.namespace_name;
            // Namespace IDs denote ownership, so force the event normalizer to resolve the requested current path.
            current->namespace_id = {};
        }
        current->source_name = command.name;
        current->name = core::source_symbol_identifier(command.name);
        const auto draft = core::events::function_state_changed(config_.id, *current, request.correlation,
                                                                 command.source, request.id.value());
        const auto function_id = current->key.entity.value();
        std::vector<decompilation_index::DependencyKey> refresh_keys{
            {decompilation_index::DependencyEntityKind::function, function_id, {}}};
        std::vector<std::string> direct_refresh_functions{function_id};
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision, std::move(refresh_keys),
                                      std::move(direct_refresh_functions));
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current}, {},
                                                committed->committed_revision, {}};
    }

    /// Persists a user-assigned function signature so subsequent decompilations receive the updated prototype.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::AssignFunctionSignature& command,
                   const core::contracts::CommandRequest& request) {
        auto current = projection_->function_at(command.function.entry);
        if (!current)
            return std::unexpected(
                core::Error::make(core::DiagnosticCode::invalid_argument, "Cannot update an unknown function"));
        current->signature = command.signature;
        current->signature_state = core::FactState::present;
        current->no_return = command.signature.no_return;
        const auto draft = core::events::function_state_changed(config_.id, *current, request.correlation, "user",
                                                                request.id.value());
        const auto function_id = current->key.entity.value();
        std::vector<decompilation_index::DependencyKey> refresh_keys{
            {decompilation_index::DependencyEntityKind::function, function_id, {}}};
        std::vector<std::string> direct_refresh_functions{function_id};
        const auto committed = commit(std::span{&draft, 1}, request.expected_revision, std::move(refresh_keys),
                                      std::move(direct_refresh_functions));
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{*current},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a user-authored comment without changing the symbol identity or its generated source layout.
    /// @param command Typed comment assignment containing one stable symbol ID and replacement text.
    /// @param request Correlation, command identity, and revision fence for the durable edit.
    /// @return Completed command response or the lookup/commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::AssignSymbolComment& command,
                   const core::contracts::CommandRequest& request) {
        auto current = projection_->symbol_by_identity(command.symbol.value());
        if (!current)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Cannot update the comment for an unknown symbol"));
        current->comment = command.comment;
        const auto draft =
            core::events::symbol_state_changed(config_.id, *current, request.correlation, request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision);
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{command.symbol.value()},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a global rename after checking current address-backed name owners through SQLite indexes.
    /// @param command Stable global symbol identity and requested replacement spelling.
    /// @param request Correlation, idempotency, and optimistic revision metadata.
    /// @return Completed command response or an indexed duplicate-name diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RenameSymbol& command, const core::contracts::CommandRequest& request) {
        if (command.name.empty() || command.name.size() > 4096U)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Global symbol name must contain 1 to 4096 bytes"));
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Cannot validate a global rename without a project query"));
        const std::array<std::string, 1U> target_ids{command.symbol.value()};
        const auto selected_symbols = query->symbols_by_identity_checked(target_ids);
        if (!selected_symbols)
            return std::unexpected(selected_symbols.error());
        if (selected_symbols->empty() || selected_symbols->front().kind != core::SymbolKind::data ||
            !selected_symbols->front().address)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument, "Cannot rename an unknown address-backed global symbol"));
        auto symbol = selected_symbols->front();
        if (command.namespace_name && *command.namespace_name != symbol.namespace_name) {
            symbol.namespace_name = *command.namespace_name;
            // Clear the former owner so commit resolves or creates the namespace ID for the new path.
            symbol.namespace_id = {};
        }
        const auto target_namespace = symbol.namespace_name;
        const auto target_space = symbol.address->space.name();
        const auto target_address = std::to_string(symbol.address->offset);
        const auto source_name_base = core::source_symbol_identifier(command.name);
        const std::array<core::contracts::ProjectModelSymbolCollisionCandidate, 1U> candidates{{
            {source_name_base, command.name}}};
        auto same_base_members = query->symbol_collision_members_checked(candidates);
        if (!same_base_members)
            return std::unexpected(same_base_members.error());
        for (const auto& member : *same_base_members) {
            if (member.symbol_id == command.symbol.value())
                continue;
            if (member.namespace_name != target_namespace)
                continue;
            if (member.address_space != target_space || member.address != target_address)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "A global variable with that name already exists"));
        }

        const std::array<core::contracts::ProjectModelSymbolNameOwnerCandidate, 2U> requested_names{{
            {command.name, target_namespace}, {source_name_base, target_namespace}}};
        auto exact_name_owners = query->symbol_name_owners_checked(requested_names);
        if (!exact_name_owners)
            return std::unexpected(exact_name_owners.error());
        std::vector<std::string> other_owner_ids;
        other_owner_ids.reserve(exact_name_owners->size());
        for (const auto& owner : *exact_name_owners)
            if (owner.symbol_id != command.symbol.value())
                other_owner_ids.push_back(owner.symbol_id);
        std::ranges::sort(other_owner_ids);
        other_owner_ids.erase(std::unique(other_owner_ids.begin(), other_owner_ids.end()), other_owner_ids.end());
        if (!other_owner_ids.empty()) {
            const auto owner_symbols = query->symbols_by_identity_checked(other_owner_ids);
            if (!owner_symbols)
                return std::unexpected(owner_symbols.error());
            for (const auto& owner : *owner_symbols) {
                if (owner.kind == core::SymbolKind::data && owner.address &&
                    owner.address->space.name() == target_space && owner.address->offset == symbol.address->offset)
                    continue;
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument, "A global variable with that name already exists"));
            }
        }

        symbol.source_name = command.name;
        symbol.source_name_base = source_name_base;
        symbol.name = source_name_base;
        symbol.source_name_suffix = 0U;
        const auto draft = core::events::symbol_state_changed(config_.id, symbol, request.correlation,
                                                               request.id.value());
        const auto expected = request.expected_revision ? request.expected_revision
                                                        : std::optional{query->current_revision()};
        std::vector<decompilation_index::DependencyKey> refresh_keys{
            {decompilation_index::DependencyEntityKind::global_symbol, symbol.id.value(), {}}};
        const auto committed = commit(std::span{&draft, 1U}, expected, std::move(refresh_keys));
        if (!committed)
            return std::unexpected(committed.error());
        const auto updated_symbol = projection_->symbol_by_identity(command.symbol.value());
        const auto result_name = updated_symbol ? updated_symbol->name : source_name_base;
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{result_name},
                                                {},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a user-selected typed-data candidate without replacing other candidates at the same address.
    /// @param command Typed data definition requested by the user.
    /// @param request Correlation, command identity, and revision fence for the durable edit.
    /// @return The selected DataObject snapshot and committed revision, or a validation/commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::DefineData& command, const core::contracts::CommandRequest& request) {
        auto data = command.data;
        if (data.id.value().empty() || data.range.start.space != data.range.end.space ||
            data.range.start.offset > data.range.end.offset)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Typed data requires a stable identity and a valid inclusive range in one address space"));
        if (std::to_underlying(data.type_state) > std::to_underlying(core::FactState::present) ||
            std::to_underlying(data.value_state) > std::to_underlying(core::FactState::present) ||
            std::to_underlying(data.selection) > std::to_underlying(core::CandidateSelectionState::selected))
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Typed data contains an unsupported fact or selection state"));
        if ((data.type_state == core::FactState::present && data.type.value().empty()) ||
            (data.value_state == core::FactState::present && data.value.empty()))
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "A present typed-data fact must contain its type identity or non-empty value"));
        // Defining data is an explicit user decision; same-range candidates remain indexed under their own IDs.
        data.selection = core::CandidateSelectionState::selected;
        std::vector<core::DataObject> refresh_objects{data};
        const auto existing_objects = projection_->data_objects();
        const auto previous = std::ranges::find_if(existing_objects, [&](const core::DataObject& existing) {
            return existing.id == data.id;
        });
        if (previous != existing_objects.end())
            refresh_objects.push_back(*previous);
        auto refresh_keys = project_session_detail::data_object_refresh_keys(refresh_objects);
        telemetry::Span span{"project.data_object.define", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.data_object.selection", std::string{"selected"});
        const auto draft = core::events::data_object_state_changed(config_.id, data, request.correlation, "user",
                                                                   request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision, std::move(refresh_keys));
        if (!committed) {
            span.fail(committed.error(), "commit_data_object");
            return std::unexpected(committed.error());
        }
        span.result("committed");
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(data)},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision, {}};
    }

    /// Replaces a function's explicitly committed local-variable set in one function-entity event.
    /// @param command Function identity and complete committed variable set to persist.
    /// @param request Correlation, command identity, and revision fence for the durable edit.
    /// @return The updated FunctionSnapshot and committed revision, or a validation/commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse> handle_command(
        const core::contracts::AssignFunctionVariables& command, const core::contracts::CommandRequest& request) {
        telemetry::Span span{"project.function.assign_variables", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        span.attribute("recode.function.id", command.function.entity.value());
        span.attribute("recode.function.committed_variable_count",
                       static_cast<std::int64_t>(command.variables.size()));
        const auto fail = [&span](const core::Error& error, std::string_view stage)
            -> core::Result<core::contracts::CommandResponse> {
            span.fail(error, stage);
            return std::unexpected(error);
        };
        const auto candidates = projection_->function_candidates_at(command.function.entry);
        if (!candidates)
            return fail(candidates.error(), "resolve_function_candidates");
        auto current = std::ranges::find_if(*candidates, [&](const core::FunctionSnapshot& function) {
            return function.key.entity == command.function.entity;
        });
        if (current == candidates->end())
            return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                          "Cannot update variables for an unknown function"),
                        "resolve_function_identity");
        auto updated = *current;
        updated.variables = command.variables;
        std::set<std::string> variable_ids;
        for (auto& variable : updated.variables) {
            if (variable.id.value().empty() || !variable_ids.insert(variable.id.value()).second)
                return fail(core::Error::make(
                                core::DiagnosticCode::invalid_argument,
                                "Committed function variables require unique, non-empty stable identities"),
                            "validate_variable_identity");
            if (std::to_underlying(variable.name_state) > std::to_underlying(core::FactState::present) ||
                std::to_underlying(variable.type_state) > std::to_underlying(core::FactState::present) ||
                std::to_underlying(variable.storage_state) > std::to_underlying(core::FactState::present) ||
                std::to_underlying(variable.live_ranges_state) > std::to_underlying(core::FactState::present) ||
                (variable.name_state == core::FactState::present && variable.name.empty()) ||
                (variable.type_state == core::FactState::present && variable.type.value().empty()) ||
                (variable.storage_state == core::FactState::present && variable.storage.pieces.empty()) ||
                (variable.live_ranges_state == core::FactState::present && variable.live_ranges.empty()))
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Committed function variable facts have inconsistent knowledge states"),
                            "validate_variable_facts");
            if (std::ranges::any_of(variable.live_ranges, [](const core::AddressRange& range) {
                    return range.start.space != range.end.space || range.start.offset > range.end.offset;
                }))
                return fail(core::Error::make(core::DiagnosticCode::invalid_argument,
                                              "Committed function variable contains an invalid live range"),
                            "validate_variable_ranges");
            // A concrete field is stronger evidence than an omitted state; canonicalize it before event serialization.
            variable.committed = true;
            if (!variable.name.empty())
                variable.name_state = core::FactState::present;
            if (!variable.type.value().empty())
                variable.type_state = core::FactState::present;
            if (!variable.storage.pieces.empty())
                variable.storage_state = core::FactState::present;
            if (!variable.live_ranges.empty())
                variable.live_ranges_state = core::FactState::present;
        }
        updated.variables_state = updated.variables.empty() ? core::FactState::empty : core::FactState::present;
        const auto draft = core::events::function_state_changed(config_.id, updated, request.correlation, "user",
                                                                 request.id.value());
        std::vector<std::string> direct_refresh_functions{updated.key.entity.value()};
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision, {},
                                      std::move(direct_refresh_functions));
        if (!committed)
            return fail(committed.error(), "commit_function_variables");
        span.result("committed");
        telemetry::log(telemetry::Severity::info, "project", "Persisted committed function variables",
                       std::array{telemetry::Field{"recode.function.id", command.function.entity.value()},
                                  telemetry::Field{"recode.function.committed_variable_count",
                                                   static_cast<std::int64_t>(updated.variables.size())}});
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(updated)},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision, {}};
    }

    /// Appends a tombstone and removes only the requested typed-data candidate from current state.
    /// @param command Stable identity of the typed-data candidate being removed.
    /// @param request Correlation, command identity, and revision fence for the durable edit.
    /// @return Committed revision or a missing-candidate/storage diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::RemoveDataObject& command, const core::contracts::CommandRequest& request) {
        const auto candidates = projection_->data_objects();
        const auto removed = std::ranges::find(candidates, command.data_object, &core::DataObject::id);
        if (removed == candidates.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Cannot remove an unknown typed-data candidate"));
        const std::array<core::DataObject, 1> refresh_objects{*removed};
        auto refresh_keys = project_session_detail::data_object_refresh_keys(refresh_objects);
        telemetry::Span span{"project.data_object.remove", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "project"};
        const auto draft = core::events::data_object_removed(config_.id, command.data_object, request.correlation,
                                                             request.id.value());
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision, std::move(refresh_keys));
        if (!committed) {
            span.fail(committed.error(), "remove_data_object");
            return std::unexpected(committed.error());
        }
        span.result("removed");
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{committed->committed_revision},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision, {}};
    }

    /// Commits one sparse instruction overlay after checking its immutable publication precondition.
    /// @param command Typed instruction edit or history-preserving toggle.
    /// @param request Command metadata containing the caller's revision fence and correlation identity.
    /// @return Completed command response with the revision that made the overlay visible.
    /// @throws Returns a conflict before append when the selected base publication is stale or absent.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::SetInstructionOverride& command,
                   const core::contracts::CommandRequest& request) {
        const auto& value = command.override_value;
        const bool toggles_history = value.operation == core::events::InstructionOverrideOperation::revert ||
                                     value.operation == core::events::InstructionOverrideOperation::restore;
        if (value.override_identity.empty() || value.override_identity.size() > 256U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Instruction override identity must contain 1 through 256 bytes"));
        if (toggles_history) {
            if (value.target_override_identity.empty() || value.target_override_identity.size() > 256U)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Undo and redo require a target override identity of at most 256 bytes"));
        } else {
            if (value.module_identity.empty() || value.base_producer_identity.empty() ||
                value.base_candidate_identity.empty() || value.candidate_identity.empty() ||
                value.candidate_identity != value.base_candidate_identity)
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction overrides require the sole publication identity"));
            if (value.operation == core::events::InstructionOverrideOperation::replace) {
                if (!value.instruction || value.instruction->key.address != value.address ||
                    value.instruction->length == 0U || value.instruction->bytes.size() != value.instruction->length)
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::invalid_argument,
                        "Replacement instructions must contain nonempty bytes and match the selected address"));
            }
            if (value.operation == core::events::InstructionOverrideOperation::set_mask &&
                value.instruction_mask.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Instruction masks must contain at least one byte"));
            if (value.operation == core::events::InstructionOverrideOperation::set_context &&
                value.processor_context.values.empty())
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Processor context overrides must contain named values"));

            auto lookup = projection_->lookup_listing_address(value.address);
            if (!lookup)
                return std::unexpected(lookup.error());
            const auto* base = lookup->instruction && lookup->instruction->instruction.key.address == value.address
                                   ? std::addressof(*lookup->instruction)
                                   : nullptr;
            if (base == nullptr)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Instruction override base publication is no longer active",
                    "Refresh the Listing and retry the edit against its current publication."));
            const auto candidate_base = base->base_candidate_identity.empty()
                                            ? base->candidate_identity
                                            : base->base_candidate_identity;
            const auto candidate_publication = base->base_publication_identity.empty()
                                                   ? base->publication_identity
                                                   : base->base_publication_identity;
            const auto candidate_producer = base->base_producer_identity.empty()
                                                ? base->producer_id
                                                : base->base_producer_identity;
            if (base->module_id != value.module_identity || candidate_base != value.base_candidate_identity ||
                base->candidate_identity != value.candidate_identity ||
                candidate_producer != value.base_producer_identity ||
                (!value.base_publication_identity.empty() &&
                 candidate_publication != value.base_publication_identity))
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Instruction override base publication is no longer active",
                    "Refresh the Listing and retry the edit against its current publication."));
            if (value.operation == core::events::InstructionOverrideOperation::set_mask &&
                value.instruction_mask.size() != base->instruction.length)
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::invalid_argument,
                    "Instruction mask length must match the selected instruction boundary"));
        }

        // A fresh checkpoint is captured when a caller omitted its fence; commit_locked still serializes competing edits.
        const auto expected = request.expected_revision.value_or(projection_->checkpoint());
        const auto draft = core::events::instruction_override_changed(config_.id, value, request.correlation);
        std::vector<decompilation_index::DependencyKey> refresh_keys{
            {decompilation_index::DependencyEntityKind::memory_region, core::format_address(value.address), {}}};
        const auto committed = commit(std::span{&draft, 1U}, expected, std::move(refresh_keys));
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{committed->committed_revision},
                                                {committed->batch.events.front().event_id},
                                                committed->committed_revision,
                                                {}};
    }

    /// Persists a newly created function as a direct complete snapshot event.
    /// @param command Typed request containing the complete function snapshot to add.
    /// @param request Typed command metadata containing correlation, idempotency, and revision expectations.
    /// @return Completed command response or the commit diagnostic.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CreateFunction& command, const core::contracts::CommandRequest& request) {
        auto function = command.function;
        if (function.source_name.empty() || core::source_symbol_identifier(function.source_name) != function.name)
            function.source_name = function.name;
        function.name = core::source_symbol_identifier(function.source_name);
        const auto draft = core::events::function_state_changed(config_.id, function, request.correlation,
                                                                 "user", request.id.value());
        const auto function_id = function.key.entity.value();
        std::vector<decompilation_index::DependencyKey> refresh_keys{
            {decompilation_index::DependencyEntityKind::function, function_id, {}}};
        std::vector<std::string> direct_refresh_functions{function_id};
        const auto committed = commit(std::span{&draft, 1U}, request.expected_revision, std::move(refresh_keys),
                                      std::move(direct_refresh_functions));
        if (!committed)
            return std::unexpected(committed.error());
        return core::contracts::CommandResponse{request.id, core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(function)}, {},
                                                committed->committed_revision, {}};
    }

    /// Runs a selected decompilation synchronously when explicitly requested as an inline command.
    /// @param command Typed command variant handled by this overload.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::DecompileFunction& command, const core::contracts::CommandRequest& request) {
        auto result = decompile(command.function).get();
        if (!result)
            return std::unexpected(result.error());
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::move(*result)},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// Closes a session only after the command has passed through its owning project handler.
    /// @param request Typed request containing the caller's inputs for this operation.
    [[nodiscard]] core::Result<core::contracts::CommandResponse>
    handle_command(const core::contracts::CloseProject& /* Request to close this project session. */,
                   const core::contracts::CommandRequest& request) {
        close();
        return core::contracts::CommandResponse{request.id,
                                                core::contracts::CommandStatus::completed,
                                                core::contracts::CommandResult{std::monostate{}},
                                                {},
                                                projection_->checkpoint(),
                                                {}};
    }

    /// The config associated with this project session.
    ProjectConfig config_;
    /// Mutex that protects the associated mutable state from concurrent access.
    mutable std::mutex mutex_;
    /// Atomic decoder ownership for read-only requests that cannot wait on the session commit mutex.
    std::atomic<std::shared_ptr<sleigh_service::SleighService>> decoder_read_handle_;
    /// Read-only canonical project-memory provider revoked before teardown; SQLite region lookup and object reads
    /// remain bounded and do not pin the session commit lock.
    std::atomic<std::shared_ptr<const core::contracts::IMemoryProvider>> memory_read_handle_;
    /// Wakes close() after the active coordinator commits a terminal state and releases its shared operation handle.
    std::condition_variable analysis_finished_;
    /// True from coordinator entry until analyze_impl has reacquired the session lock after every exit.
    bool analysis_running_{};
    /// Cancellation handle shared with the coordinator so close() can stop unlocked analyzer work.
    std::shared_ptr<workers::OperationControl> active_analysis_operation_;
    /// Serializes startup activation across worker threads, including the shared-header publication prerequisite.
    std::mutex decompilation_activation_mutex_;
    /// Rate-limits repeated startup-gate diagnostics while still reporting a changed blocking reason immediately.
    mutable std::mutex decompilation_gate_telemetry_mutex_;
    mutable std::string last_decompilation_gate_reason_;
    mutable std::chrono::steady_clock::time_point last_decompilation_gate_report_{};
    /// Records that backend composition has requested initial decompilation after initialization.
    std::atomic_bool decompilation_activation_requested_{false};
    /// Opens mutation refresh admission after startup analysis and shared-header publication are ready.
    std::atomic_bool initial_decompilation_backfill_ready_{false};
    /// Records whether recovered work and first-pass backfill are released from the initialization barrier.
    std::atomic_bool decompilation_dispatch_enabled_{false};
    /// Prevents queued C++ files from being published before their project-wide include dependencies exist.
    std::atomic_bool generated_project_headers_published_{false};
    /// Avoids repeating the same prerequisite-publication warning while the startup dispatcher retries admission.
    std::atomic_bool generated_project_headers_failure_reported_{false};
    /// Mutable project state updated as events are committed.
    ProjectState state_;
    /// Worker pool that runs analysis and decompilation work for the project.
    std::shared_ptr<workers::WorkerPool> workers_;
    /// Event bus used to publish committed project changes.
    std::shared_ptr<event_bus::EventBus> bus_;
    /// Project-scoped observer identity removed when this session closes or is destroyed.
    std::optional<core::contracts::SubscriptionId> automatic_analysis_subscription_;
    /// Maps committed event types to registered native analyzers that should run after a commit.
    recode::runtime::analysis::TriggerIndex automatic_analysis_trigger_index_;
    /// Mutex that protects the bounded pending-trigger mailbox and its scheduling lifecycle.
    mutable std::mutex automatic_analysis_mutex_;
    /// Newly committed trigger envelopes waiting for one native analysis delta wave.
    std::vector<core::events::EventEnvelope> automatic_analysis_pending_events_;
    /// Sum of payload bytes retained by the pending automatic trigger mailbox.
    std::size_t automatic_analysis_pending_payload_bytes_{};
    /// Highest project event sequence already considered by the trigger observer for at-least-once deduplication.
    std::uint64_t automatic_analysis_last_seen_sequence_{};
    /// Latest matching trigger accepted by the mailbox, used to detect new work without retrying one failed wave
    /// forever.
    std::uint64_t automatic_analysis_last_trigger_sequence_{};
    /// Requests one full native refresh after the bounded pending mailbox cannot retain every causative event.
    bool automatic_analysis_full_refresh_required_{};
    /// Indicates that a durable analysis-lane task owns or is queued to drain the trigger mailbox.
    bool automatic_analysis_worker_scheduled_{};
    /// Durable task currently executing this session's automatic trigger scope, when claimed.
    std::optional<std::int64_t> automatic_analysis_active_task_id_;
    /// Keeps a fresh onboarding project idle until its first explicit full analysis profile.
    bool automatic_analysis_enabled_{true};
    /// Prevents new scheduling after close even when EventBus already copied a callback for delivery.
    bool automatic_analysis_stopping_{};
    /// Append-only event log that persists committed project changes.
    std::shared_ptr<event_store::AppendOnlyLog> log_;
    /// Project-local object store shared by publication and both replay projections.
    std::shared_ptr<storage_objects::ObjectStore> object_store_;
    /// SQLite store that persists the current project projections.
    std::shared_ptr<storage::SqliteProjectionStore> projection_store_;
    /// Software-model projection updated by committed events.
    std::shared_ptr<projections::SoftwareModelProjection> projection_;
    /// Durable task state and dispatch gates for recoverable runtime work.
    std::shared_ptr<task_queue::SqliteTaskQueue> task_queue_;
    /// Durable artifacts and indexed dependency relationships for decompiled functions.
    std::shared_ptr<decompilation_index::SqliteDependencyIndex> dependency_index_;
    /// Per-project enum spelling index, bounded to 32 MiB and invalidated only by type-family events.
    decompilation_index::EnumValueNameIndexCache enum_value_name_index_cache_;
    /// Protects replacement of the optional source-layer callback used by file-publishing queue tasks.
    mutable std::mutex generated_source_task_publisher_mutex_;
    /// Source-layer callback retained only by the active project composition root for one-file refreshes.
    GeneratedSourceFileTaskPublisher generated_source_file_task_publisher_;
    /// Source-layer callback that materializes one managed `.cpp` file's MASM companion from its current bytes.
    GeneratedMasmCompanionTaskPublisher generated_masm_companion_task_publisher_;
    /// Source-layer callback that streams one initialized non-code image region into recode/asm.
    GeneratedMasmDataSectionTaskPublisher generated_masm_data_section_task_publisher_;
    /// Source-layer callback that registers generated function paths before concurrent task publication begins.
    GeneratedSourceFunctionLayoutPreparer generated_source_function_layout_preparer_;
    /// Backend source callback that invalidates bounded dependent pages before their queued source tasks can run.
    GeneratedSourceFunctionInvalidator generated_source_function_invalidator_;
    /// Source-layer callback that materializes project-wide headers before any decompilation task can run.
    GeneratedProjectHeadersPublisher generated_project_headers_publisher_;
    /// Source-layer callback that assigns any missing shared-header layouts in a background coordinator step.
    GeneratedProjectHeaderLayoutPreparer generated_project_header_layout_preparer_;
    /// Source-layer callback that records manifests after all shared-header file tasks complete.
    GeneratedProjectHeaderFinalizer generated_project_header_finalizer_;
    /// Protects callbacks copied by active analysis tasks while the backend reconfigures project services.
    mutable std::mutex analysis_task_callbacks_mutex_;
    /// Backend-owned request decoder installed before a recovered durable analysis task may run.
    AnalysisTaskOptionsDecoder analysis_task_options_decoder_;
    /// Best-effort RPC publisher for per-run progress snapshots.
    AnalysisTaskProgressPublisher analysis_task_progress_publisher_;
    /// Backend-owned completion callback that refreshes generated source after facts commit.
    AnalysisTaskCompletionHandler analysis_task_completion_handler_;
    /// True after request validation and callbacks are ready for analyzer task admission.
    std::atomic_bool analysis_dispatch_enabled_{false};
    /// Runtime-owned lane that claims durable work only after startup recovery reaches the project-visible boundary.
    std::unique_ptr<task_queue::DurableTaskDispatcher> task_dispatcher_;
    /// Single-worker durable lane shared by initial and repeated analyzer runs.
    std::unique_ptr<task_queue::DurableTaskDispatcher> analysis_dispatcher_;
    /// Pool-derived section lane (one to four slots) that bounds concurrent PE-section facts and staged output.
    std::unique_ptr<task_queue::DurableTaskDispatcher> masm_generation_dispatcher_;
    /// Eight-slot per-file lane for function MASM companions; each input file is capped at 128 MiB.
    std::unique_ptr<task_queue::DurableTaskDispatcher> masm_companion_dispatcher_;
    /// Project-owned resumable scanner joined before either SQLite-backed runtime component is closed.
    std::jthread dependency_backfill_thread_;
    /// Project-owned count-only Listing rank repair, bounded to 16 address scopes per SQLite transaction.
    std::jthread listing_rank_backfill_thread_;
    /// Unique runtime-session identity stored on pre-append task dispatch gates.
    std::string runtime_session_id_;
    /// Commit coordinator that serializes event and projection updates.
    projections::ProjectionCoordinator coordinator_;
    /// Registry used to look up project analyzers.
    std::shared_ptr<recode::runtime::analysis::AnalyzerRegistry> analyzer_registry_;
    /// Analysis scheduler that runs registered analyzers.
    recode::runtime::analysis::AnalysisScheduler scheduler_;
    /// PE loader used to materialize the primary binary.
    pe_service::PeLoaderService loader_;
    /// Binary image associated with the selected process or project.
    std::shared_ptr<pe_service::PeImage> image_;
    /// Parsed compatibility PE metadata reused across analyzer tasks for this session; project bytes stay query-backed.
    project_analysis::LegacyPeImageCache legacy_pe_image_cache_;
    /// P-code decoder used to interpret instruction bytes.
    std::shared_ptr<sleigh_service::SleighService> decoder_;
    /// Decompiler service used to lift analyzed functions.
    std::shared_ptr<decompiler_service::DecompilerService> decompiler_;
    /// Architecture resolved for the active project image.
    std::shared_ptr<const core::ArchitectureDescription> architecture_;
    /// Next operation sequence number allocated by this project session.
    std::uint64_t next_operation_{1};
};

} // namespace recode::runtime::project
