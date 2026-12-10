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
import pe_loader;
import recode.service.sleigh;
import recode.service.analyzers.entry_materialization;
import recode.runtime.project.config;
import recode.runtime.project.state;
import recode.runtime.project.loading.primary_binary_loader;
import recode.runtime.project.analysis.coordinator;
import recode.runtime.project.analysis.legacy_analysis_adapter;
import recode.runtime.program_analysis.object_body_store;
import recode.runtime.program_analysis.analysis_catalog;
import recode.runtime.program_analysis.source_provider;
import recode.runtime.program_analysis.graph_page_codec;
import recode.runtime.program_analysis.graph_page_store;
import recode.runtime.program_analysis.graph_repository;
import recode.runtime.program_analysis.machine_data_provider;
import recode.runtime.program_analysis.process_memory_sampler;
import recode.runtime.program_analysis.psm_build_admission;
import recode.runtime.program_analysis.source_identity;
import recode.runtime.task_queue.sqlite_store;
import recode.runtime.task_queue.dispatcher;
import recode.runtime.decompilation_index.index;
import recode.runtime.decompilation_index.snapshot;
import recode.core.digest;
import recode.core.contracts.global_dfg;
import recode.service.global_dfg;
import recode.service.class_recovery;
import recode.service.class_recovery.source_manifest;
import recode.service.class_recovery.snapshot_store;

namespace project_session_detail {

namespace core = recode::core;
namespace storage = recode::runtime::storage;
namespace task_queue = recode::runtime::task_queue;
namespace telemetry = recode::observability::telemetry;

/// Captures the source/profile identity and exact default ABI semantics used by one project DFG generation.
struct GlobalDfgRuntimeSourceProfile final {
    /// Stable source dependencies that fence local graph reuse and generation publication.
    recode::runtime::program_analysis::GlobalDfgSourceProfileInput identity;
    /// Resolved convention passed to Global DFG, hashed into `identity` when present.
    std::optional<core::AbiCallingConventionProfile> default_calling_convention_profile;
    /// Resolved language identity used to select architecture-specific ABI behavior.
    std::string language_id;
    /// Primary artifact format used to decide whether the default ABI is supported.
    std::string artifact_format;
    /// Compiler specification identity associated with the resolved ABI profile.
    std::string compiler_spec_id;
};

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
    bool source_file_seeds_staged{};
    bool source_file_seeds_enqueued{};
    bool entity_file_discovery_complete{};
    bool include_file_discovery_complete{};
    bool pending_file_discovery_started{};
    bool pending_file_discovery_complete{};
    bool source_files_complete{};
    bool source_file_page_enqueued{};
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
};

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
    bool function_scan_complete{};
    recode::core::SourceFileIdentity source_file_cursor;
    std::vector<recode::core::SourceFileIdentity> page_source_files;
    bool source_file_page_enqueued{};
    std::uint64_t completed_source_files{};
    std::uint64_t failed_source_files{};
    bool source_files_complete{};
    /// Source run watermark frozen before the first function page is admitted.
    std::int64_t artifact_source_run_id_exclusive_ceiling{};
};

/// Bounds the number of identity/fingerprint pairs retained by the persistent all-functions coordinator.
inline constexpr std::size_t maximum_decompile_all_page_size{2'000U};
/// Keeps enough distinct output files in flight to saturate the source workers' 14 x 50 work-unit capacity.
inline constexpr std::size_t maximum_decompile_all_source_file_page_size{1'000U};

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

/// Builds the one canonical parentless request used by direct refreshes and both project coordinators.
/// Queue input fingerprints remain empty because artifact builders compute the actual function-content fingerprint;
/// the queue generation is the requested project revision plus these canonical output options.
/// @param function_identity Stable globally shared function identity.
/// @param requested_revision Project revision whose visible state the decompiler must read.
/// @param options Output and source-overlay behavior included in generation comparison.
/// @param priority Queue scheduling priority; lower values are selected sooner.
/// @param gate_batch_id Optional mutation gate that must be released before the function becomes claimable.
/// @param restart_if_terminal Whether a matching failed terminal generation may be retried.
/// @param restart_payload_json Optional handler payload used by an explicit task restart action.
/// @return Canonical function request with no parent link and an empty queue input fingerprint.
[[nodiscard]] task_queue::TaskRequest make_decompile_function_task_request(
    std::string_view function_identity, std::uint64_t requested_revision, DurableTaskOptions options,
    std::int32_t priority, std::optional<std::int64_t> gate_batch_id = std::nullopt,
    bool restart_if_terminal = false, std::string restart_payload_json = {}, std::string task_name = {}) {
    return task_queue::TaskRequest{
        .queue_name = "decompilation",
        .task_kind = "decompile_function",
        .deduplication_key = std::string{function_identity},
        .function_identity = std::string{function_identity},
        .payload_json = serialize_task_options(options),
        .input_fingerprint = "",
        .requested_revision = requested_revision,
        .priority = priority,
        .gate_batch_id = gate_batch_id,
        .parameters_json = serialize_function_task_parameters(function_identity),
        .parent_task_id = std::nullopt,
        .restart_if_terminal = restart_if_terminal,
        .retry_failed_terminal_only = true,
        .restart_payload_json = std::move(restart_payload_json),
        .task_name = task_name.empty() ? decompile_function_task_name(function_identity) : std::move(task_name)};
}

/// Serializes the fixed task parameters that identify one persistent project-wide operation.
[[nodiscard]] std::string serialize_decompile_all_parameters() {
    return R"({"scope":"all_functions"})";
}

/// Records one restartable DFG inventory checkpoint; PSM fixed-point state is deliberately not implied here.
struct ProgramSemanticsBuildTask final {
    std::uint64_t project_revision{};
    std::optional<core::contracts::ProjectModelFunctionCursor> cursor;
    std::optional<std::string> membership_cursor;
    std::string stage{"build_dfg"};
    std::string generation_id;
    bool include_psm{};
};

/// Serializes one bounded source cursor for the durable DFG-only build step.
[[nodiscard]] std::string serialize_program_semantics_build_task(const ProgramSemanticsBuildTask& task) {
    nlohmann::json cursor = nullptr;
    if (task.cursor)
        cursor = {{"addressSpace", task.cursor->address_space}, {"entryOffset", task.cursor->entry_offset},
                  {"functionId", task.cursor->function_id}};
    nlohmann::json membership_cursor = nullptr;
    if (task.membership_cursor)
        membership_cursor = *task.membership_cursor;
    return nlohmann::json{{"schemaVersion", 1}, {"product", task.include_psm ? "dfg_psm" : "dfg"},
                          {"stage", task.stage},
                          {"projectRevision", task.project_revision}, {"cursor", std::move(cursor)},
                          {"membershipCursor", std::move(membership_cursor)},
                          {"generationId", task.generation_id.empty() ? nlohmann::json(nullptr)
                                                                        : nlohmann::json(task.generation_id)}}
        .dump();
}

/// Parses and bounds the durable inventory cursor before it is used against the project query.
[[nodiscard]] std::optional<ProgramSemanticsBuildTask>
parse_program_semantics_build_task(std::string_view payload_json) {
    const auto is_nonnegative_integer = [](const nlohmann::json& value) {
        if (value.is_number_unsigned())
            return true;
        return value.is_number_integer() && value.get<std::int64_t>() >= 0;
    };
    const auto json = nlohmann::json::parse(payload_json, nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !is_nonnegative_integer(json["schemaVersion"]) || json["schemaVersion"].get<int>() != 1 ||
        !json.contains("product") || !json["product"].is_string() ||
        (json["product"].get<std::string>() != "dfg" && json["product"].get<std::string>() != "dfg_psm") ||
        !json.contains("stage") || !json["stage"].is_string() ||
        (json["stage"].get<std::string>() != "build_dfg" &&
         json["stage"].get<std::string>() != "reconcile_graph_revisions" &&
         json["stage"].get<std::string>() != "restore_dfg_for_psm" &&
         json["stage"].get<std::string>() != "build_psm") ||
        !json.contains("projectRevision") || !is_nonnegative_integer(json["projectRevision"]) ||
        !json.contains("cursor") || !json.contains("membershipCursor") ||
        (!json["membershipCursor"].is_null() && !json["membershipCursor"].is_string()) ||
        !json.contains("generationId") ||
        (!json["generationId"].is_null() && !json["generationId"].is_string()))
        return std::nullopt;
    ProgramSemanticsBuildTask task;
    task.stage = json["stage"].get<std::string>();
    task.include_psm = json["product"].get<std::string>() == "dfg_psm";
    task.project_revision = json["projectRevision"].get<std::uint64_t>();
    if (json["generationId"].is_string()) {
        task.generation_id = json["generationId"].get<std::string>();
        if (task.generation_id.empty() || task.generation_id.size() > 256U)
            return std::nullopt;
    }
    const bool psm_stage = task.stage == "restore_dfg_for_psm" || task.stage == "build_psm";
    if ((psm_stage && !task.include_psm) ||
        (task.stage != "build_dfg" && task.generation_id.empty()))
        return std::nullopt;
    if (json["membershipCursor"].is_string()) {
        task.membership_cursor = json["membershipCursor"].get<std::string>();
        if (task.membership_cursor->empty() || task.membership_cursor->size() > 16U * 1024U)
            return std::nullopt;
    }
    if (json["cursor"].is_null())
        return task;
    const auto& cursor = json["cursor"];
    if (!cursor.is_object() || !cursor.contains("addressSpace") || !cursor["addressSpace"].is_string() ||
        !cursor.contains("entryOffset") || !is_nonnegative_integer(cursor["entryOffset"]) ||
        !cursor.contains("functionId") || !cursor["functionId"].is_string())
        return std::nullopt;
    const auto address_space = cursor["addressSpace"].get<std::string>();
    const auto function_id = cursor["functionId"].get<std::string>();
    if (address_space.empty() || address_space.size() > 4096U || function_id.empty() || function_id.size() > 4096U)
        return std::nullopt;
    task.cursor = core::contracts::ProjectModelFunctionCursor{
        address_space, cursor["entryOffset"].get<std::uint64_t>(), function_id};
    return task;
}

/// Records bounded progress through retired bundle rows and historical publication-order candidates.
struct ProgramAnalysisGcTask final {
    std::uint64_t after_retirement_id{};
    std::uint64_t after_publication_order{};
    std::string after_snapshot_locator;
};

/// Serializes only keyset cursors; product reachability and deletion phase remain durable in the analysis catalog.
[[nodiscard]] std::string serialize_program_analysis_gc_task(const ProgramAnalysisGcTask& task) {
    return nlohmann::json{{"schemaVersion", 1}, {"afterRetirementId", task.after_retirement_id},
                          {"afterPublicationOrder", task.after_publication_order},
                          {"afterSnapshotLocator", task.after_snapshot_locator}}
        .dump();
}

/// Parses nonnegative SQLite-safe GC cursors without retaining any project inventory in the queue payload.
[[nodiscard]] std::optional<ProgramAnalysisGcTask> parse_program_analysis_gc_task(std::string_view payload_json) {
    const auto is_nonnegative_integer = [](const nlohmann::json& value) {
        return value.is_number_unsigned() ||
               (value.is_number_integer() && value.get<std::int64_t>() >= 0);
    };
    const auto json = nlohmann::json::parse(payload_json, nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !is_nonnegative_integer(json["schemaVersion"]) || json["schemaVersion"].get<int>() != 1 ||
        !json.contains("afterRetirementId") || !is_nonnegative_integer(json["afterRetirementId"]) ||
        !json.contains("afterPublicationOrder") || !is_nonnegative_integer(json["afterPublicationOrder"]))
        return std::nullopt;
    ProgramAnalysisGcTask task{json["afterRetirementId"].get<std::uint64_t>(),
                               json["afterPublicationOrder"].get<std::uint64_t>(), {}};
    if (json.contains("afterSnapshotLocator")) {
        if (!json["afterSnapshotLocator"].is_string())
            return std::nullopt;
        task.after_snapshot_locator = json["afterSnapshotLocator"].get<std::string>();
        if (task.after_snapshot_locator.size() > 128U)
            return std::nullopt;
    }
    constexpr auto maximum_sqlite_integer = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    if (task.after_retirement_id > maximum_sqlite_integer || task.after_publication_order > maximum_sqlite_integer)
        return std::nullopt;
    return task;
}

/// The current integration stage deliberately requests a DFG-only bundle and keeps the identity stable per product.
[[nodiscard]] std::string serialize_program_semantics_build_parameters(bool include_psm = false) {
    return include_psm ? R"({"schemaVersion":1,"products":["global_dfg","program_semantic_model"]})"
                       : R"({"schemaVersion":1,"products":["global_dfg"]})";
}

/// Formats the generation-membership key shared with the immutable function-body catalog.
[[nodiscard]] std::string program_function_key(const core::FunctionKey& function) {
    return function.entity.value() + "@" + function.entry.space.name() + ":" +
           std::to_string(function.entry.offset);
}

/// Reduces expected per-function source limits to stable frontier reasons without persisting diagnostics or paths.
[[nodiscard]] std::optional<std::string_view> program_analysis_frontier_reason(const core::Error& error) noexcept {
    switch (error.code) {
    case core::DiagnosticCode::invalid_argument: return "function_input_invalid";
    case core::DiagnosticCode::resource_unavailable: return "function_input_unavailable_or_over_budget";
    case core::DiagnosticCode::resource_mismatch: return "function_source_identity_mismatch";
    case core::DiagnosticCode::unsupported: return "function_input_unsupported";
    default: return std::nullopt;
    }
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
    return nlohmann::json{{"schemaVersion", 2},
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
                          {"functionScanComplete", task.function_scan_complete},
                          {"sourceFileCursorId", task.source_file_cursor.id},
                          {"pageSourceFiles", std::move(source_files)},
                          {"sourceFilePageEnqueued", task.source_file_page_enqueued},
                          {"completedSourceFiles", task.completed_source_files},
                          {"failedSourceFiles", task.failed_source_files},
                          {"sourceFilesComplete", task.source_files_complete},
                          {"signatureArtifactRunCeiling", task.artifact_source_run_id_exclusive_ceiling}}
        .dump();
}

/// Parses a coordinator payload while enforcing a fixed maximum retained function page.
[[nodiscard]] std::optional<DecompileAllFunctionsTask> parse_decompile_all_task(std::string_view payload_json) {
    const auto json = nlohmann::json::parse(payload_json, nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() || json["schemaVersion"].get<int>() != 2 ||
        !json.contains("projectRevision") || !json["projectRevision"].is_number_unsigned() ||
        !json.contains("worklistRunId") || !json["worklistRunId"].is_number_unsigned() ||
        !json.contains("completedFunctions") || !json["completedFunctions"].is_number_unsigned() ||
        !json.contains("totalFunctions") || !json["totalFunctions"].is_number_unsigned() ||
        !json.contains("cursor") || !json["cursor"].is_string() || !json.contains("pageStart") ||
        !json["pageStart"].is_string() || !json.contains("pageEnd") || !json["pageEnd"].is_string() ||
        !json.contains("pageFunctions") || !json["pageFunctions"].is_array() ||
        json["pageFunctions"].size() > maximum_decompile_all_page_size || !json.contains("pageEnqueued") ||
        !json["pageEnqueued"].is_boolean() || !json.contains("forceAll") || !json["forceAll"].is_boolean())
        return std::nullopt;
    for (const auto name : {"functionScanComplete", "sourceFilePageEnqueued", "sourceFilesComplete"})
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
    task.function_scan_complete = json["functionScanComplete"].get<bool>();
    task.source_file_cursor = {json["sourceFileCursorId"].get<std::string>()};
    task.source_file_page_enqueued = json["sourceFilePageEnqueued"].get<bool>();
    task.completed_source_files = json["completedSourceFiles"].get<std::uint64_t>();
    task.failed_source_files = json["failedSourceFiles"].get<std::uint64_t>();
    task.source_files_complete = json["sourceFilesComplete"].get<bool>();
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
    const auto state = nlohmann::json{
        {"schemaVersion", 2}, {"keys", std::move(keys)}, {"directFunctions", std::move(functions)},
        {"includeFiles", serialize_files(task.include_file_seeds)},
        {"sourceFiles", serialize_files(task.source_file_seeds)},
        {"sourceFileSeedsEnqueued", task.source_file_seeds_enqueued},
        {"forceNativeDecompilation", task.options.force_native_decompilation},
        {"sourceOverlayRevision", task.options.source_overlay_revision}, {"priority", task.priority},
        {"restartExistingTasks", task.restart_existing_tasks}, {"projectRevision", task.project_revision},
        {"worklistRunId", task.worklist_run_id},
        {"functionDiscoveryCursor", task.function_discovery_cursor},
        {"functionWorkCursor", task.function_work_cursor}, {"pageFunctions", task.page_functions},
        {"functionSeedsStaged", task.function_seeds_staged},
        {"functionDiscoveryComplete", task.function_discovery_complete},
        {"functionsComplete", task.functions_complete}, {"functionPageEnqueued", task.function_page_enqueued},
        {"discoveredFunctions", task.discovered_functions}, {"completedFunctions", task.completed_functions},
        {"functionErrorCount", task.function_error_count},
        {"functionCoverageIncomplete", task.function_coverage_incomplete},
        {"entityFileCursorId", task.entity_file_cursor.id},
        {"includeFileCursorId", task.include_file_cursor.id},
        {"pendingFileCursorId", task.pending_file_cursor.id},
        {"fileWorkCursorId", task.file_work_cursor.id}, {"pageSourceFiles", serialize_files(task.page_source_files)},
        {"sourceFileSeedsStaged", task.source_file_seeds_staged},
        {"entityFileDiscoveryComplete", task.entity_file_discovery_complete},
        {"includeFileDiscoveryComplete", task.include_file_discovery_complete},
        {"pendingFileDiscoveryStarted", task.pending_file_discovery_started},
        {"pendingFileDiscoveryComplete", task.pending_file_discovery_complete},
        {"sourceFilesComplete", task.source_files_complete},
        {"sourceFilePageEnqueued", task.source_file_page_enqueued},
        {"discoveredSourceFiles", task.discovered_source_files},
        {"completedSourceFiles", task.completed_source_files},
        {"sourceFileErrorCount", task.source_file_error_count},
        {"sourceFileCoverageIncomplete", task.source_file_coverage_incomplete}};
    return "source-refresh-impact-v2;" + state.dump();
}

/// Parses a bounded impact-scope coordinator state without accepting unbounded persisted pages or seed lists.
[[nodiscard]] std::optional<SourceRefreshImpactTask>
parse_source_refresh_impact_task(std::string_view payload) {
    constexpr std::string_view prefix{"source-refresh-impact-v2;"};
    constexpr std::size_t maximum_seeds{256U};
    constexpr std::size_t maximum_page_size{500U};
    constexpr std::size_t maximum_identity_bytes{4096U};
    if (!payload.starts_with(prefix))
        return std::nullopt;
    const auto json = nlohmann::json::parse(payload.substr(prefix.size()), nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() || json["schemaVersion"].get<int>() != 2)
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
    for (const auto name : {"keys", "directFunctions", "includeFiles", "sourceFiles", "pageFunctions", "pageSourceFiles"})
        if (!json.contains(name) || !json[name].is_array())
            return std::nullopt;
    if (json["keys"].size() > maximum_seeds || json["directFunctions"].size() > maximum_page_size ||
        json["includeFiles"].size() > maximum_seeds || json["sourceFiles"].size() > maximum_seeds ||
        json["pageFunctions"].size() > maximum_page_size || json["pageSourceFiles"].size() > maximum_page_size ||
        !json.contains("forceNativeDecompilation") || !json["forceNativeDecompilation"].is_boolean() ||
        !is_u64("sourceOverlayRevision") || !json.contains("priority") || !json["priority"].is_number_integer() ||
        json["priority"].get<std::int64_t>() < std::numeric_limits<std::int32_t>::min() ||
        json["priority"].get<std::int64_t>() > std::numeric_limits<std::int32_t>::max() ||
        !is_bool("restartExistingTasks") || !is_u64("projectRevision") || !is_u64("worklistRunId") ||
        !is_cursor("functionDiscoveryCursor") || !is_cursor("functionWorkCursor") ||
        !is_bool("functionSeedsStaged") || !is_bool("functionDiscoveryComplete") ||
        !is_bool("functionsComplete") || !is_bool("functionPageEnqueued") ||
        !is_u64("discoveredFunctions") || !is_u64("completedFunctions") || !is_u64("functionErrorCount") ||
        !is_bool("functionCoverageIncomplete") ||
        !is_bool("sourceFileSeedsStaged") ||
        (json.contains("sourceFileSeedsEnqueued") && !json["sourceFileSeedsEnqueued"].is_boolean()) ||
        !is_bool("entityFileDiscoveryComplete") ||
        !is_bool("includeFileDiscoveryComplete") || !is_bool("pendingFileDiscoveryStarted") ||
        !is_bool("pendingFileDiscoveryComplete") || !is_bool("sourceFilesComplete") ||
        !is_bool("sourceFilePageEnqueued") || !is_u64("discoveredSourceFiles") ||
        !is_u64("completedSourceFiles") || !is_u64("sourceFileErrorCount") ||
        !is_bool("sourceFileCoverageIncomplete"))
        return std::nullopt;

    SourceRefreshImpactTask task;
    task.options.force_native_decompilation = json["forceNativeDecompilation"].get<bool>();
    task.options.source_overlay_revision = json["sourceOverlayRevision"].get<std::uint64_t>();
    task.priority = json["priority"].get<std::int32_t>();
    task.restart_existing_tasks = json["restartExistingTasks"].get<bool>();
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
    task.source_file_seeds_enqueued = json.contains("sourceFileSeedsEnqueued") &&
                                         json["sourceFileSeedsEnqueued"].get<bool>();
    task.entity_file_discovery_complete = json["entityFileDiscoveryComplete"].get<bool>();
    task.include_file_discovery_complete = json["includeFileDiscoveryComplete"].get<bool>();
    task.pending_file_discovery_started = json["pendingFileDiscoveryStarted"].get<bool>();
    task.pending_file_discovery_complete = json["pendingFileDiscoveryComplete"].get<bool>();
    task.source_files_complete = json["sourceFilesComplete"].get<bool>();
    task.source_file_page_enqueued = json["sourceFilePageEnqueued"].get<bool>();
    task.discovered_source_files = json["discoveredSourceFiles"].get<std::uint64_t>();
    task.completed_source_files = json["completedSourceFiles"].get<std::uint64_t>();
    task.source_file_error_count = json["sourceFileErrorCount"].get<std::uint64_t>();
    task.source_file_coverage_incomplete = json["sourceFileCoverageIncomplete"].get<bool>();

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
    for (auto key : {"functionDiscoveryCursor", "functionWorkCursor", "pageFunctions", "functionSeedsStaged",
                     "functionDiscoveryComplete", "functionsComplete", "functionPageEnqueued", "discoveredFunctions",
                     "completedFunctions", "functionErrorCount", "functionCoverageIncomplete", "worklistRunId",
                     "entityFileCursorId", "includeFileCursorId", "pendingFileCursorId", "fileWorkCursorId",
                     "pageSourceFiles", "sourceFileSeedsStaged",
                     "entityFileDiscoveryComplete", "includeFileDiscoveryComplete", "pendingFileDiscoveryStarted",
                     "pendingFileDiscoveryComplete", "sourceFilesComplete", "sourceFilePageEnqueued",
                     "discoveredSourceFiles", "completedSourceFiles", "sourceFileErrorCount",
                     "sourceFileCoverageIncomplete"})
        json.erase(key);
    return recode::core::sha256_digest_hex("source-refresh-impact-generation-v2;" + json.dump());
}

/// Builds a compact stable key for one physical file in all durable source-task lookups.
[[nodiscard]] std::string source_file_task_resource_key(const recode::core::SourceFileIdentity& identity) {
    std::string material{"source-file-resource-v2;"};
    material += std::to_string(identity.id.size());
    material.push_back(':');
    material += identity.id;
    return "source-file-" + recode::core::sha256_digest_hex(material);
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

/// Serializes execution data for one generated-file regeneration; cache scope is execution-only state.
[[nodiscard]] std::string serialize_regenerate_source_file_task(const RegenerateSourceFileTask& task) {
    const nlohmann::json payload{{"schemaVersion", 3},
                                 {"fileId", task.identity.id},
                                 {"sourceCacheGenerationId", task.source_cache_generation_id}};
    return "regenerate-source-file-v3;" + payload.dump();
}

/// Parses the current file identity plus optional execution-only cache scope.
[[nodiscard]] std::optional<RegenerateSourceFileTask>
parse_regenerate_source_file_task(std::string_view payload) {
    constexpr std::string_view prefix{"regenerate-source-file-v3;"};
    if (!payload.starts_with(prefix))
        return std::nullopt;
    const auto json = nlohmann::json::parse(payload.substr(prefix.size()), nullptr, false);
    if (json.is_discarded() || !json.is_object() || !json.contains("schemaVersion") ||
        !json["schemaVersion"].is_number_integer() || json["schemaVersion"].get<int>() != 3 ||
        !json.contains("fileId") || !json["fileId"].is_string() ||
        json["fileId"].get_ref<const std::string&>().empty() ||
        json["fileId"].get_ref<const std::string&>().size() > 4096U)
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
    return RegenerateSourceFileTask{{json["fileId"].get<std::string>()}, source_cache_generation_id};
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
                                         std::uint64_t source_cache_generation_id = 0U) {
    const auto resource_key = source_file_task_resource_key(task.identity);
    const nlohmann::json parameters{{"fileId", task.identity.id}};
    return {.queue_name = "decompilation",
            .task_kind = "regenerate_source_file",
            .deduplication_key = resource_key,
            .function_identity = resource_key,
            .payload_json = serialize_regenerate_source_file_task({task.identity, source_cache_generation_id}),
            .input_fingerprint = source_file_regeneration_fingerprint(task.identity, project_revision,
                                                                     source_overlay_revision,
                                                                     forced_generation_id),
            .requested_revision = project_revision,
            .priority = priority,
            .gate_batch_id = gate_batch_id,
            .parameters_json = parameters.dump(),
            .persistent = false,
            .restart_if_terminal = restart_if_terminal,
            .retry_failed_terminal_only = restart_if_terminal,
            .task_name = "Regenerate source file: " + task.identity.id};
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
        constexpr std::size_t maximum_cached_region_count{512U};
        const core::contracts::ProjectModelEnumeration enumeration{
            core::contracts::ProjectModelEnumerationKind::memory_regions};
        const auto page = query_->project_model_enumeration_page(enumeration, 0U, maximum_cached_region_count);
        if (!page || page->total_count > maximum_cached_region_count)
            return {};
        const auto* rows = std::get_if<std::vector<core::MemoryRegion>>(&page->rows);
        if (rows == nullptr)
            return {};
        region_catalog_ = *rows;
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
    const core::SourceFileIdentity&, std::uint64_t, std::string_view, std::uint64_t, std::stop_token)>;

/// Persists one bounded set of generated function-file layouts before its decompilation tasks are admitted.
/// The expected revision fences layout planning against unrelated project mutations.
using GeneratedSourceFunctionLayoutPreparer = std::function<core::Result<core::Revision>(
    std::span<const core::FunctionSnapshot>, core::Revision)>;

/// Invalidates process-local generated source for one bounded page of affected functions before their tasks run.
using GeneratedSourceFunctionInvalidator = std::function<void(std::span<const std::string>)>;

/// Publishes project-wide type/global headers after startup analysis settles and before function workers are released.
using GeneratedProjectHeadersPublisher = std::function<core::Result<void>()>;

/// Bounds committed trigger envelopes retained while automatic native analysis is waiting or running.
inline constexpr std::size_t maximum_automatic_analysis_pending_events{4096U};
/// Bounds retained payload bytes so a burst of large analysis events cannot exhaust session memory.
inline constexpr std::size_t maximum_automatic_analysis_pending_payload_bytes{32U * 1024U * 1024U};
/// Stops one automatic drain from looping forever if a producer feedback cycle does not reach quiescence.
inline constexpr std::size_t maximum_automatic_analysis_waves{8U};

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
        // Analysis catalog initialization is intentionally O(1): it creates only a namespaced table and never
        // enumerates project functions during open. Failure leaves the project usable and is exposed when analysis is
        // requested, rather than blocking the interactive project lifecycle.
        std::shared_ptr<program_analysis::ObjectStoreGlobalDfgFunctionBodyStore> global_dfg_body_store;
        std::shared_ptr<program_analysis::ProgramAnalysisCatalog> program_analysis_catalog;
        const auto analysis_catalog_connection = projection_store->open_auxiliary_connection();
        if (!analysis_catalog_connection) {
            telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                      "global_dfg_body_catalog_open", analysis_catalog_connection.error());
        } else {
            const auto opened_body_store = program_analysis::ObjectStoreGlobalDfgFunctionBodyStore::open(
                *object_store, *analysis_catalog_connection);
            if (!opened_body_store) {
                telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                          "global_dfg_body_catalog_initialize", opened_body_store.error());
            } else {
                global_dfg_body_store = *opened_body_store;
            }
        }
        const auto analysis_generation_connection = projection_store->open_auxiliary_connection();
        if (!analysis_generation_connection) {
            telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                      "dfg_generation_catalog_open", analysis_generation_connection.error());
        } else {
            const auto opened_catalog = program_analysis::ProgramAnalysisCatalog::open(
                *analysis_generation_connection, config.id.value());
            if (!opened_catalog) {
                telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                          "dfg_generation_catalog_initialize", opened_catalog.error());
            } else {
                program_analysis_catalog = *opened_catalog;
            }
        }
        std::shared_ptr<program_analysis::ObjectStoreDfgGraphPageStore> global_dfg_graph_page_store;
        const auto graph_page_connection = projection_store->open_auxiliary_connection();
        if (!graph_page_connection) {
            telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                      "global_dfg_graph_page_store_open", graph_page_connection.error());
        } else {
            const auto opened_pages = program_analysis::ObjectStoreDfgGraphPageStore::open(
                *object_store, *graph_page_connection);
            if (!opened_pages) {
                telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                          "global_dfg_graph_page_store_initialize", opened_pages.error());
            } else {
                global_dfg_graph_page_store = *opened_pages;
            }
        }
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
                               std::move(*runtime_queue), std::move(*dependency_index),
                               std::move(global_dfg_body_store), std::move(program_analysis_catalog),
                               std::move(global_dfg_graph_page_store)));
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
                        core::DiagnosticCode::resource_limit_exceeded,
                        "Runtime worker failed while executing durable work"));
                }
            });
        if (const auto started = session->task_dispatcher_->start(true); !started)
            return fail_open("runtime_task_dispatcher_start", started.error());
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
        // Project open performs only the two indexed one-row probes; the durable task owns every cleanup mutation.
        // A catalog probe failure is diagnostic and must not make an otherwise usable project unavailable.
        const auto scheduled_analysis_gc = session->enqueue_program_analysis_gc_if_needed();
        if (!scheduled_analysis_gc)
            telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                      "schedule_retired_analysis_cleanup", scheduled_analysis_gc.error());
        if (const auto subscribed = session->subscribe_to_automatic_analysis(); !subscribed)
            return fail_open("analysis_trigger_subscription", subscribed.error());
        if (!session->config_.defer_task_dispatch_until_callbacks_registered) {
            session->task_dispatcher_->enable_dispatch();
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
        if (task_dispatcher_)
            task_dispatcher_->stop();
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
        {
            // A copied source callback may outlive unsubscribe; stop the analysis-refresh mailbox at the same boundary.
            std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
            program_analysis_source_stopping_ = true;
            program_analysis_refresh_pending_ = false;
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
        if (task_dispatcher_)
            task_dispatcher_->stop();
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

    /// Reads the active DFG-only generation through its singleton SQLite pointer lookup.
    /// @return No value before the first successful publication, otherwise the immutable generation and coverage.
    [[nodiscard]] core::Result<std::optional<program_analysis::ActiveDfgGeneration>>
    active_global_dfg_generation() const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->active_dfg_generation();
    }

    /// Reads the active PSM snapshot metadata through its indexed singleton pointer lookup.
    [[nodiscard]] core::Result<std::optional<program_analysis::ActivePsmGeneration>>
    active_program_semantic_model_generation() const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->active_psm_generation();
    }

    /// Reads one bounded PSM group page through the durable function-to-group posting index.
    [[nodiscard]] core::Result<program_analysis::PsmFunctionGroupIndexPage>
    program_semantic_model_function_groups(std::string_view generation_id, std::string_view function_key,
                                          std::optional<std::uint32_t> after_group_id,
                                          std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->psm_function_group_index_page(
            generation_id, function_key, after_group_id, limit);
    }

    /// Resolves one generation-pinned graph node to its bounded contextual PSM object-group views.
    [[nodiscard]] core::Result<program_analysis::PsmNodeViewIndexPage> program_semantic_model_node_views(
        std::string_view generation_id, std::string_view function_key, std::string_view node_kind,
        std::uint64_t local_id, std::optional<std::uint32_t> after_group_id, std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->psm_node_view_index_page(
            generation_id, function_key, node_kind, local_id, after_group_id, limit);
    }

    /// Reads one bounded PSM field-evidence page for a single semantic object group.
    [[nodiscard]] core::Result<program_analysis::PsmFieldIndexPage>
    program_semantic_model_group_fields(std::string_view generation_id, std::uint32_t group_id,
                                        std::optional<std::uint32_t> after_field_index,
                                        std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->psm_group_field_index_page(
            generation_id, group_id, after_field_index, limit);
    }

    /// Reads machine field evidence by a stable Low P-code operation or value anchor.
    [[nodiscard]] core::Result<program_analysis::PsmFieldAnchorIndexPage>
    program_semantic_model_field_evidence(std::string_view generation_id,
                                           program_analysis::PsmFieldAnchorKind anchor_kind,
                                           std::string_view stable_anchor,
                                           std::optional<program_analysis::PsmFieldAnchorCursor> after_cursor,
                                           std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->psm_field_anchor_index_page(
            generation_id, anchor_kind, stable_anchor, after_cursor, limit);
    }

    /// Reads one bounded PSM object-group relation page from the durable indexed projection.
    [[nodiscard]] core::Result<program_analysis::PsmGroupRelationIndexPage>
    program_semantic_model_group_relations(std::string_view generation_id, std::uint32_t group_id,
                                           std::optional<std::uint32_t> after_related_group_id,
                                           std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->psm_group_relation_index_page(
            generation_id, group_id, after_related_group_id, limit);
    }

    /// Reads a bounded incoming or outgoing typed relation page for one stable function-local DFG node.
    [[nodiscard]] core::Result<program_analysis::PsmSemanticRelationIndexPage>
    program_semantic_model_relations(std::string_view generation_id, std::string_view function_key,
                                     std::string_view node_kind, std::uint64_t local_id,
                                     std::string_view direction,
                                     std::optional<std::uint8_t> relation_kind,
                                     std::optional<program_analysis::PsmSemanticRelationCursor> after_cursor,
                                     std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->psm_semantic_relation_index_page(
            generation_id, function_key, node_kind, local_id, direction, relation_kind, after_cursor, limit);
    }

    /// Reads one bounded page of proof-DAG items for a semantic relation in a pinned PSM generation.
    [[nodiscard]] core::Result<program_analysis::PsmSemanticProofIndexPage>
    program_semantic_model_proofs(std::string_view generation_id, std::uint32_t relation_index,
                                  std::optional<program_analysis::PsmSemanticProofCursor> after_cursor,
                                  std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->psm_semantic_proof_index_page(
            generation_id, relation_index, after_cursor, limit);
    }

    /// Reads one generation-pinned PSM group summary and a bounded page of contributing functions.
    [[nodiscard]] core::Result<program_analysis::PsmGroupSummaryPage>
    program_semantic_model_group_summary(std::string_view generation_id, std::uint32_t group_id,
                                         std::optional<std::string_view> after_function_key,
                                         std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis catalog is unavailable"));
        return program_analysis_catalog_->psm_group_summary_page(
            generation_id, group_id, after_function_key, limit);
    }

    /// Reads one deduplicated typed guard/caller context without materializing the PSM snapshot.
    [[nodiscard]] core::Result<std::optional<std::string>>
    program_semantic_model_context(std::string_view generation_id, std::uint32_t context_id) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis catalog is unavailable"));
        return program_analysis_catalog_->psm_context_index_entry(generation_id, context_id);
    }

    /// Reads one bounded, indexed page of unresolved semantic dependencies for an immutable PSM generation.
    [[nodiscard]] core::Result<program_analysis::PsmFrontierIndexPage>
    program_semantic_model_frontiers(std::string_view generation_id,
        std::optional<std::string_view> function_key, std::optional<std::uint32_t> group_id,
        std::optional<std::string_view> reason, std::optional<std::uint32_t> after_frontier_index,
        std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis catalog is unavailable"));
        return program_analysis_catalog_->psm_frontier_index_page(
            generation_id, function_key, group_id, reason, after_frontier_index, limit);
    }

    /// Reads one bounded, generation-pinned indirect-call target page for a single function.
    [[nodiscard]] core::Result<program_analysis::PsmDispatchIndexPage> program_semantic_model_dispatch(
        std::string_view generation_id, std::string_view function_key,
        std::optional<std::string_view> callsite_anchor,
        std::optional<std::string_view> after_callsite_anchor, std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis catalog is unavailable"));
        return program_analysis_catalog_->psm_dispatch_index_page(
            generation_id, function_key, callsite_anchor, after_callsite_anchor, limit);
    }

    /// Resolves one durable CALLIND dispatch fact through the indexed graph-local operation ID.
    [[nodiscard]] core::Result<std::optional<program_analysis::PsmDispatchIndexRow>>
    program_semantic_model_dispatch_for_operation(std::string_view generation_id,
        std::string_view function_key, std::uint64_t operation_local_id) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis catalog is unavailable"));
        return program_analysis_catalog_->psm_dispatch_index_for_operation(
            generation_id, function_key, operation_local_id);
    }

    /// Reads a bounded page of semantic-tag assignments captured in the immutable PSM generation.
    [[nodiscard]] core::Result<program_analysis::PsmTagAssignmentIndexPage> program_semantic_model_tags(
        std::string_view generation_id, std::optional<std::string_view> tag,
        std::optional<std::uint64_t> after_assignment_index, std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis catalog is unavailable"));
        return program_analysis_catalog_->psm_tag_assignment_index_page(
            generation_id, tag, after_assignment_index, limit);
    }

    /// Reads the atomically published DFG/PSM product manifest.
    [[nodiscard]] core::Result<std::optional<program_analysis::ActiveAnalysisBundle>>
    active_program_analysis_bundle() const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->active_analysis_bundle();
    }

    /// Atomically selects and pins the active DFG/PSM bundle before a multi-page runtime query starts reading it.
    [[nodiscard]] core::Result<program_analysis::ProgramAnalysisBundleReadPin>
    pin_active_program_analysis_bundle(std::string_view owner_id,
                                       std::chrono::milliseconds lease_duration = std::chrono::minutes{5}) {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->pin_active_analysis_bundle(owner_id, lease_duration);
    }

    /// Renews one live bundle pin; expired leases remain expired and must not be revived.
    [[nodiscard]] core::Result<program_analysis::ProgramAnalysisBundleReadPin>
    renew_program_analysis_bundle_pin(std::uint64_t pin_id, std::string_view owner_id,
                                      std::chrono::milliseconds lease_duration = std::chrono::minutes{5}) {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->renew_analysis_bundle_pin(pin_id, owner_id, lease_duration);
    }

    /// Checks a cursor's persistent pin capability before releasing its process-local graph worklist.
    [[nodiscard]] core::Result<void> validate_program_analysis_bundle_pin(
        std::uint64_t pin_id, std::string_view owner_id, std::string_view bundle_id) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->validate_analysis_bundle_pin(pin_id, owner_id, bundle_id);
    }

    /// Releases one bundle pin after its cursor completes or is explicitly abandoned.
    [[nodiscard]] core::Result<void> release_program_analysis_bundle_pin(std::uint64_t pin_id,
                                                                         std::string_view owner_id) {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->release_analysis_bundle_pin(pin_id, owner_id);
    }

    /// Reads one bounded membership page from a sealed DFG generation.
    /// @param generation_id Immutable generation identity selected by the caller.
    /// @param after_function_key Exclusive keyset cursor from the preceding page.
    /// @param limit Maximum page size, capped by the catalog at 1024 records.
    [[nodiscard]] core::Result<program_analysis::DfgGenerationFunctionPage>
    global_dfg_generation_function_page(std::string_view generation_id,
                                        std::optional<std::string_view> after_function_key,
                                        std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->dfg_function_page(generation_id, after_function_key, limit);
    }

    /// Reads one exact member from a sealed DFG generation through its composite primary-key lookup.
    [[nodiscard]] core::Result<program_analysis::DfgGenerationFunction>
    global_dfg_generation_function(std::string_view generation_id, std::string_view function_key) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->dfg_generation_function(generation_id, function_key);
    }

    /// Finds body-backed functions at one exact code entry through the persistent DFG generation's address index.
    [[nodiscard]] core::Result<std::vector<program_analysis::DfgGenerationFunction>>
    global_dfg_generation_functions_at_entry(std::string_view generation_id, std::string_view address_space,
                                             std::uint64_t entry_offset, std::uint32_t limit) const {
        if (!program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Program-analysis generation catalog is unavailable"));
        return program_analysis_catalog_->dfg_generation_functions_at_entry(
            generation_id, address_space, entry_offset, limit);
    }

    /// Reads a durable section page directly from ObjectStore after verifying the active source and graph revisions.
    /// This path deliberately does not acquire or reconstruct a whole local graph body.
    [[nodiscard]] core::Result<program_analysis::DfgGraphSectionPage>
    global_dfg_generation_function_section_page(std::string_view generation_id, std::string_view function_key,
                                                program_analysis::DfgGraphSection section, std::uint64_t offset,
                                                std::uint32_t page_size) const {
        telemetry::Span span{"program_analysis.runtime.read_graph_section_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!program_analysis_catalog_ || !global_dfg_graph_page_store_) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Durable Global DFG graph-page storage is unavailable");
            span.fail(error, "resolve_graph_page_store");
            return std::unexpected(std::move(error));
        }
        const auto active = program_analysis_catalog_->active_dfg_generation();
        if (!active) {
            span.fail(active.error(), "read_active_generation");
            return std::unexpected(active.error());
        }
        const auto current_revision = projection_->checkpoint().value;
        if (!active->has_value() || active->value().generation_id != generation_id ||
            active->value().source_revision != current_revision) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Selected Global DFG generation is stale or is not the active generation");
            span.fail(error, "validate_active_source_epoch");
            return std::unexpected(std::move(error));
        }
        const auto membership = program_analysis_catalog_->dfg_generation_function(generation_id, function_key);
        if (!membership) {
            span.fail(membership.error(), "read_function_membership");
            return std::unexpected(membership.error());
        }
        if (membership->availability != program_analysis::DfgFunctionAvailability::built) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Selected function has no local Global DFG graph pages",
                                           membership->frontier_reason);
            span.fail(error, "function_has_no_graph_pages");
            return std::unexpected(std::move(error));
        }
        auto page = global_dfg_graph_page_store_->read_section_page(
            generation_id, function_key, membership->graph_revision, section, offset, page_size);
        if (!page) {
            span.fail(page.error(), "read_object_page");
            return std::unexpected(page.error());
        }
        span.attribute("recode.program_analysis.current_revision", static_cast<std::int64_t>(current_revision));
        span.attribute("recode.program_analysis.graph_revision", static_cast<std::int64_t>(page->graph_revision));
        span.attribute("recode.program_analysis.graph_page.rows", static_cast<std::int64_t>(page->rows_json.size()));
        span.result("read");
        return page;
    }

    /// Acquires one exact graph body from the active/fresh DFG generation, cold-restoring it if needed.
    [[nodiscard]] core::Result<core::contracts::GlobalDfgLocalGraphLease>
    lease_global_dfg_generation_function(std::string_view generation_id, std::string_view function_key) const {
        telemetry::Span span{"program_analysis.runtime.lease_generation_function", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        if (!program_analysis_catalog_ || !global_dfg_body_store_) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Durable Global DFG generation storage is unavailable");
            span.fail(error, "resolve_dfg_storage");
            return std::unexpected(std::move(error));
        }
        const auto service = global_dfg_service();
        if (!service) {
            span.fail(service.error(), "resolve_global_dfg_service");
            return std::unexpected(service.error());
        }
        const auto current_revision = projection_->checkpoint().value;
        auto lease = program_analysis::lease_active_dfg_function(
            *program_analysis_catalog_, *global_dfg_body_store_, **service, generation_id, function_key,
            current_revision);
        if (!lease) {
            span.fail(lease.error(), "lease_active_dfg_function");
            return std::unexpected(lease.error());
        }
        span.attribute("recode.program_analysis.current_revision", static_cast<std::int64_t>(current_revision));
        span.result("leased");
        return std::move(*lease);
    }

    /// Runs one page of the existing Global DFG transparent value-flow traversal against the session-owned service.
    /// The service retains its opaque cursor and lazily reloads function bodies as interprocedural work reaches them.
    [[nodiscard]] core::Result<core::contracts::GlobalDfgValueFlowPage> global_dfg_value_flow_page(
        const core::contracts::GlobalDfgValueFlowPageRequest& request) const {
        telemetry::Span span{"program_analysis.runtime.value_flow_page", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        const auto service = global_dfg_service();
        if (!service) {
            span.fail(service.error(), "resolve_global_dfg_service");
            return std::unexpected(service.error());
        }
        auto page = (*service)->value_flow_page(request);
        if (!page) {
            span.fail(page.error(), "traverse_value_flow_page");
            return std::unexpected(page.error());
        }
        span.attribute("recode.program_analysis.value_flow.nodes", static_cast<std::int64_t>(page->nodes.size()));
        span.attribute("recode.program_analysis.value_flow.transitions",
                       static_cast<std::int64_t>(page->transitions.size()));
        span.attribute("recode.program_analysis.value_flow.has_more", page->has_more);
        span.attribute("recode.program_analysis.value_flow.incomplete", page->incomplete);
        span.result("page");
        return page;
    }

    /// Reads the current query revision through a one-row metadata page without materializing graph bodies.
    [[nodiscard]] core::Result<std::uint64_t> global_dfg_target_snapshot_version() const {
        telemetry::Span span{"program_analysis.runtime.read_target_snapshot_revision",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        const auto service = global_dfg_service();
        if (!service) {
            span.fail(service.error(), "resolve_global_dfg_service");
            return std::unexpected(service.error());
        }
        core::contracts::GlobalDfgFunctionInventoryPageRequest page_request;
        page_request.limit = 1U;
        auto page = (*service)->get_function_inventory_page(page_request);
        if (!page) {
            span.fail(page.error(), "read_function_inventory_revision");
            return std::unexpected(page.error());
        }
        span.attribute("recode.program_analysis.target_snapshot_version",
                       static_cast<std::int64_t>(page->target_snapshot_version));
        span.result("read");
        return page->target_snapshot_version;
    }

    /// Releases an abandoned transparent value-flow continuation from the bounded Global DFG cursor cache.
    /// @param cursor Exact service-issued cursor; release is idempotent for an already-expired session.
    /// @return No value after the owning service has removed or confirmed absence of the retained worklist.
    [[nodiscard]] core::Result<void> release_global_dfg_value_flow_cursor(
        const core::contracts::GlobalDfgValueFlowCursor& cursor) const {
        telemetry::Span span{"program_analysis.runtime.release_value_flow_cursor",
                             telemetry::current_operation_id(), telemetry::SpanKind::internal,
                             "program_analysis"};
        const auto service = global_dfg_service();
        if (!service) {
            span.fail(service.error(), "resolve_global_dfg_service");
            return std::unexpected(service.error());
        }
        const auto released = (*service)->release_value_flow_cursor(cursor);
        if (!released) {
            span.fail(released.error(), "release_value_flow_session");
            return std::unexpected(released.error());
        }
        span.result("released_or_expired");
        return {};
    }

    /// Returns the project-owned Global DFG service once native decoding and durable input storage are available.
    /// @return Shared service with bounded graph residency and ObjectStore-backed canonical function inputs.
    /// @errors Returns resource_unavailable when native decoding or the durable body catalog is unavailable.
    [[nodiscard]] core::Result<std::shared_ptr<core::contracts::IGlobalDataFlowService>>
    global_dfg_service() const {
        telemetry::Span span{"program_analysis.runtime.global_dfg_service", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        const auto decoder = decoder_for_read();
        if (!decoder) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Global DFG requires an initialized native project decoder");
            span.fail(error, "decoder_unavailable");
            return std::unexpected(error);
        }
        if (!global_dfg_body_store_) {
            const auto error = core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Global DFG durable function-body storage is unavailable",
                "Restore projection.sqlite and ObjectStore write access, then reopen the project.");
            span.fail(error, "body_store_unavailable");
            return std::unexpected(error);
        }

        const auto runtime_profile = capture_global_dfg_runtime_source_profile(decoder);
        if (!runtime_profile) {
            span.fail(runtime_profile.error(), "capture_runtime_source_profile");
            return std::unexpected(runtime_profile.error());
        }

        std::shared_ptr<pe_service::PeImage> current_image;
        bool relocation_inventory_current{};
        {
            std::scoped_lock session_lock{mutex_};
            if (state_.status == ProjectStatus::closed || state_.status == ProjectStatus::closing) {
                const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                     "Project closed while requesting Global DFG");
                span.fail(error, "project_closed");
                return std::unexpected(error);
            }
            current_image = image_;
            relocation_inventory_current = global_dfg_relocation_inventory_current_.load(std::memory_order_acquire);
        }

        std::scoped_lock service_lock{global_dfg_service_mutex_};
        const auto machine_data_epoch = global_dfg_machine_data_source_epoch_.load(std::memory_order_acquire);
        const auto& effect_profile_fingerprint = runtime_profile->identity.effect_profile_fingerprint;
        const bool cached_effect_profile_matches =
            global_dfg_service_effect_profile_fingerprint_ == effect_profile_fingerprint;
        if (global_dfg_service_ && cached_effect_profile_matches &&
            global_dfg_machine_data_provider_epoch_ == machine_data_epoch) {
            span.result("reused");
            return global_dfg_service_;
        }
        const auto machine_data_provider = program_analysis::ProjectGlobalDfgMachineDataProvider::capture(
            std::static_pointer_cast<const core::contracts::IProjectQuery>(projection_), object_store_,
            current_image ? &current_image->parsed_image() : nullptr, relocation_inventory_current);
        if (!machine_data_provider) {
            span.fail(machine_data_provider.error(), "capture_project_machine_data");
            return std::unexpected(machine_data_provider.error());
        }
        if (global_dfg_service_ && cached_effect_profile_matches) {
            const auto refreshed = global_dfg_service_->replace_machine_data_provider(*machine_data_provider);
            if (!refreshed) {
                span.fail(refreshed.error(), "replace_project_machine_data");
                return std::unexpected(refreshed.error());
            }
            global_dfg_machine_data_provider_epoch_ = machine_data_epoch;
            span.attribute("recode.program_analysis.machine_data.snapshot_version",
                           static_cast<std::int64_t>(*refreshed));
            span.result("machine_data_refreshed");
            return global_dfg_service_;
        }
        core::contracts::GlobalDfgServiceOptions options;
        options.function_body_store = global_dfg_body_store_;
        options.machine_data_provider = *machine_data_provider;
        options.default_calling_convention_profile = runtime_profile->default_calling_convention_profile;
        span.attribute("recode.program_analysis.abi_profile_fingerprint",
                       runtime_profile->identity.effect_profile_fingerprint);
        span.attribute("recode.program_analysis.abi_profile",
                       runtime_profile->default_calling_convention_profile
                           ? runtime_profile->default_calling_convention_profile->id
                           : "unavailable_or_not_configured");
        global_dfg_service_ = recode::services::global_dfg::make_global_dfg_service(std::move(options));
        global_dfg_machine_data_provider_epoch_ = machine_data_epoch;
        global_dfg_service_effect_profile_fingerprint_ = effect_profile_fingerprint;
        span.attribute("recode.program_analysis.dfg_body_store_enabled", true);
        span.attribute("recode.program_analysis.machine_data_provider_enabled", true);
        span.result("created");
        return global_dfg_service_;
    }

    /// Builds one project function's local graph from bounded Low P-code pages under a revision fence.
    /// @param function Function snapshot returned by this project's indexed query.
    /// @param function_row_sequence Durable sequence belonging to that exact function snapshot.
    /// @param policy Per-function body, instruction, and P-code resource limits.
    /// @return Immutable local graph whose canonical input record is backed by the project ObjectStore.
    /// @errors Returns conflict if the projection revision changes while source pages or graph construction are in
    ///         flight; such a graph is removed before the stale result is returned.
    [[nodiscard]] core::Result<std::shared_ptr<const core::contracts::GlobalDfgLocalGraph>>
    build_global_dfg_function(const core::FunctionSnapshot& function, std::uint64_t function_row_sequence,
                              program_analysis::GlobalDfgFunctionSourcePolicy policy = {}) {
        return build_global_dfg_function(function, function_row_sequence, std::string_view{}, 0U,
                                         std::string_view{}, policy);
    }

    /// Builds one local graph while fencing its canonical body publication to the durable whole-program task.
    [[nodiscard]] core::Result<std::shared_ptr<const core::contracts::GlobalDfgLocalGraph>>
    build_global_dfg_function(const core::FunctionSnapshot& function, std::uint64_t function_row_sequence,
                              std::string_view generation_id, std::uint64_t writer_fence,
                              std::string_view writer_owner,
                              program_analysis::GlobalDfgFunctionSourcePolicy policy = {}) {
        telemetry::Span span{"program_analysis.runtime.build_local_graph", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.function.id", function.key.entity.value());
        std::scoped_lock build_lock{global_dfg_build_mutex_};
        const auto service = global_dfg_service();
        if (!service) {
            span.fail(service.error(), "acquire_global_dfg_service");
            return std::unexpected(service.error());
        }
        const auto source_revision = projection_->checkpoint().value;
        const auto decoder = decoder_for_read();
        if (!decoder) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                 "Native decoder closed before Low P-code materialization");
            span.fail(error, "decoder_revoked");
            return std::unexpected(error);
        }
        std::string language_id;
        {
            std::scoped_lock session_lock{mutex_};
            language_id = architecture_ ? architecture_->language_id : config_.primary_artifact.architecture_hint;
        }
        core::ProcessorContext default_context;
        if (config_.primary_artifact.format == "PE" &&
            language_id.starts_with("x86:LE:64:"))
            default_context = core::ProcessorContext{{{"addrsize", 2U}, {"opsize", 1U},
                                                      {"rexprefix", 0U}, {"longMode", 1U}}};
        program_analysis::GlobalDfgProjectSourceProvider source_provider{
            *projection_,
            [decoder](const core::Instruction& instruction, const core::ProcessorContext& context) {
                return decoder->decode(core::contracts::DecodeRequest{
                    instruction.key.address, instruction.bytes, context});
            },
            std::move(default_context)};
        const auto input = source_provider.load_function_input(function, function_row_sequence, policy);
        if (!input) {
            span.fail(input.error(), "load_low_pcode_input");
            return std::unexpected(input.error());
        }
        if (projection_->checkpoint().value != source_revision) {
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict,
                "Project source changed while the Global DFG function input was being read",
                "Retry the function build against the current project revision.");
            span.fail(error, "source_revision_changed_during_read");
            return std::unexpected(error);
        }
        std::optional<program_analysis::ObjectStoreGlobalDfgFunctionBodyStore::ScopedWriterFence> body_writer_fence;
        if (!generation_id.empty()) {
            auto scoped_fence = global_dfg_body_store_->scoped_writer_fence(
                generation_id, writer_fence, writer_owner);
            if (!scoped_fence) {
                span.fail(scoped_fence.error(), "establish_body_object_writer_fence");
                return std::unexpected(scoped_fence.error());
            }
            body_writer_fence.emplace(std::move(*scoped_fence));
        } else if (writer_fence != 0U || !writer_owner.empty()) {
            const auto error = core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "An unfenced local Global DFG build cannot carry a partial generation-writer identity");
            span.fail(error, "validate_optional_body_writer_fence");
            return std::unexpected(error);
        }
        const auto built = (*service)->build_function(*input);
        if (!built) {
            span.fail(built.error(), "build_local_graph");
            return std::unexpected(built.error());
        }
        if (projection_->checkpoint().value != source_revision) {
            static_cast<void>((*service)->remove_function(function.key));
            const auto error = core::Error::make(
                core::DiagnosticCode::conflict,
                "Project source changed before the Global DFG graph could be accepted",
                "Retry the function build; the stale local graph was removed.");
            span.fail(error, "source_revision_changed_during_build");
            return std::unexpected(error);
        }
        span.attribute("recode.program_analysis.source_revision", static_cast<std::int64_t>(source_revision));
        span.attribute("recode.program_analysis.graph_version", static_cast<std::int64_t>((*built)->graph_version));
        span.attribute("recode.program_analysis.instruction_count", static_cast<std::int64_t>(input->instructions.size()));
        std::uint64_t low_pcode_operation_count{};
        for (const auto& instruction : input->instructions)
            low_pcode_operation_count += instruction.pcode.operations.size();
        span.attribute("recode.program_analysis.low_pcode_operation_count",
                       static_cast<std::int64_t>(low_pcode_operation_count));
        span.result("built_and_revision_checked");
        return std::move(*built);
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

    /// Returns whether this project composition supports durable physical-file regeneration.
    [[nodiscard]] bool source_regeneration_enabled() const {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        return static_cast<bool>(generated_source_file_task_publisher_);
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
    /// @param publisher Backend source service that writes current type headers and `globals/default.h` from SQLite.
    /// @post The initial decompilation pass cannot begin before this callback has completed successfully.
    void set_generated_project_headers_publisher(GeneratedProjectHeadersPublisher publisher) {
        std::scoped_lock lock{generated_source_task_publisher_mutex_};
        generated_project_headers_publisher_ = std::move(publisher);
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

    /// Resolves source-file display paths for one bounded reverse-index result page with a single set query.
    [[nodiscard]] core::Result<std::vector<decompilation_index::SourceFileIndexRecord>>
    source_file_records(std::span<const core::SourceFileIdentity> identities) const {
        if (!dependency_index_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project source dependency index is unavailable"));
        return dependency_index_->source_file_records(identities);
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

    /// Resolves the stable one-per-project semantic-build task by its product-selection identity.
    [[nodiscard]] core::Result<std::optional<task_queue::TaskRecord>>
    runtime_program_semantics_task(bool include_psm = false) const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->find_task("decompilation", "build_program_semantics",
                                      project_session_detail::serialize_program_semantics_build_parameters(include_psm),
                                      include_psm ? "program_semantics_dfg_psm" : "program_semantics_dfg");
    }

    /// Starts or reuses one durable project-wide analysis task with an explicit product set.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_program_semantics_build(bool include_psm = false) {
        if (!task_queue_ || !program_analysis_catalog_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project task queue or analysis catalog is unavailable"));
        program_analysis_requested_.store(true, std::memory_order_release);
        if (include_psm)
            program_analysis_psm_requested_.store(true, std::memory_order_release);
        const auto revision = projection_->checkpoint().value;
        if (revision == 0U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project has no committed source revision to analyze"));
        const auto runtime_profile = capture_global_dfg_runtime_source_profile(decoder_for_read());
        if (!runtime_profile)
            return std::unexpected(runtime_profile.error());
        const auto& source_profile_input = runtime_profile->identity;
        const auto source_profile_fingerprint =
            program_analysis::make_global_dfg_profile_fingerprint(source_profile_input);
        if (!source_profile_fingerprint)
            return std::unexpected(source_profile_fingerprint.error());
        const auto compatible_generation_prefix = "dfg-" + *source_profile_fingerprint + "-";
        const auto parameters = project_session_detail::serialize_program_semantics_build_parameters(include_psm);
        const auto existing = runtime_program_semantics_task(include_psm);
        if (!existing)
            return std::unexpected(existing.error());
        if (existing->has_value() && existing->value().status == "completed" &&
            existing->value().requested_revision == revision &&
            existing->value().result_key ==
                (include_psm ? "psm_generation_published" : "dfg_generation_published")) {
            const auto active = program_analysis_catalog_->active_dfg_generation();
            if (!active)
                return std::unexpected(active.error());
            if (active->has_value() && active->value().source_revision == revision &&
                active->value().generation_id.starts_with(compatible_generation_prefix)) {
                if (!include_psm)
                    return task_queue::EnqueueResult{existing->value().task_id, true, false};
                const auto psm = program_analysis_catalog_->active_psm_generation();
                if (!psm)
                    return std::unexpected(psm.error());
                if (psm->has_value() && psm->value().fresh &&
                    psm->value().generation.source_revision == revision)
                    return task_queue::EnqueueResult{existing->value().task_id, true, false};
            }
        }

        project_session_detail::ProgramSemanticsBuildTask initial;
        initial.project_revision = revision;
        initial.stage = "build_dfg";
        initial.include_psm = include_psm;
        const auto payload = project_session_detail::serialize_program_semantics_build_task(initial);
        const task_queue::TaskRequest request{
            .queue_name = "decompilation",
            .task_kind = "build_program_semantics",
            .deduplication_key = include_psm ? "program_semantics_dfg_psm" : "program_semantics_dfg",
            .payload_json = payload,
            .input_fingerprint = std::to_string(revision),
            .requested_revision = revision,
            .priority = 300,
            .parameters_json = parameters,
            .persistent = true,
            .restart_if_terminal = true,
            .retry_failed_terminal_only = true,
            .restart_payload_json = payload,
            .task_name = include_psm ? "Build Global DFG and Program Semantic Model" : "Build Global DFG"};
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued)
            return std::unexpected(enqueued.error());
        if (task_dispatcher_)
            task_dispatcher_->wake();
        return enqueued->front();
    }

    /// Starts or reuses the durable DFG-only product.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_program_semantics_dfg_build() {
        return start_program_semantics_build(false);
    }

    /// Starts or reuses DFG construction followed by PSM derivation.
    [[nodiscard]] core::Result<task_queue::EnqueueResult> start_program_semantic_model_build() {
        return start_program_semantics_build(true);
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
        if (summary->pending_functions == 0U && existing->has_value() &&
            existing->value().status == "completed" &&
            existing->value().result_key != "all_internal_functions_sources_partial")
            return task_queue::EnqueueResult{existing->value().task_id, true, false};

        const auto current_task = existing->value_or(task_queue::TaskRecord{});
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
            .priority = 200,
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
            if (task_dispatcher_)
                task_dispatcher_->wake();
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
                      std::optional<std::string_view> task_kind = std::nullopt) const {
        if (!task_queue_)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project runtime task queue is unavailable"));
        return task_queue_->list("decompilation", after_task_id, limit, status, function_identity, search_text,
                                 task_kind);
    }

    /// Reads a durable source/CFG/DFG result only when it matches the current pinned function input identity.
    /// @param function_identity Stable function ID selected by the current query model.
    /// @return Current matching artifact, empty on a cache miss or removed function, or a storage diagnostic.
    [[nodiscard]] core::Result<std::optional<decompilation_index::FunctionArtifactEnvelope>>
    durable_artifact(std::string_view function_identity) const {
        if (!dependency_index_ || function_identity.empty())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Durable artifact lookup requires an open index and function ID"));
        const auto pinned = projection_->pinned_snapshot();
        if (!pinned)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "No immutable project query is available for artifact lookup"));
        const auto function = pinned->function_by_identity(function_identity);
        if (!function)
            return std::unexpected(function.error());
        if (!function->has_value())
            return std::optional<decompilation_index::FunctionArtifactEnvelope>{};
        const auto fingerprint =
            decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(function->value());
        return dependency_index_->get_artifact(function_identity, fingerprint);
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
        for (const auto& entity : extraction_entities) {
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
                extraction_entities, kind, &core::contracts::MigrationEntityProgress::kind);
            if (planned == extraction_entities.end()) {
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
    /// Enqueues one durable GC pass when catalog probes find retired history, and also schedules the bounded PSM
    /// snapshot orphan sweep. The project-open work stays to constant-size indexed probes and task enqueue; snapshot
    /// locator pages and reachability checks run only after background task dispatch is enabled.
    [[nodiscard]] core::Result<bool> enqueue_program_analysis_gc_if_needed() {
        if (!task_queue_ || !program_analysis_catalog_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "Program-analysis cleanup requires the task queue and analysis catalog"));
        telemetry::Span span{"program_analysis.gc.enqueue_if_needed", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        const auto pending = program_analysis_catalog_->pending_analysis_bundle_retirements(0U, 1U);
        if (!pending) {
            span.fail(pending.error(), "probe_pending_retirements");
            return std::unexpected(pending.error());
        }
        const auto candidates = program_analysis_catalog_->analysis_bundle_gc_candidate_page(0U, 2U, 1U);
        if (!candidates) {
            span.fail(candidates.error(), "probe_gc_candidates");
            return std::unexpected(candidates.error());
        }
        recode::core::contracts::SemanticSnapshotStoreLimits store_limits;
        store_limits.maximum_snapshot_bytes = 256U * 1024U * 1024U;
        store_limits.maximum_store_bytes = 4ULL * 1024ULL * 1024ULL * 1024ULL;
        recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
            config_.directory / "program-analysis" / "psm-snapshots", store_limits};
        const auto snapshot_probe = snapshot_store.has_indexed_snapshots_without_migration();
        const bool snapshot_orphan_sweep_requested = !snapshot_probe || *snapshot_probe;
        if (!snapshot_probe)
            telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                      "psm_snapshot_orphan_probe", snapshot_probe.error());
        const bool work_available = snapshot_orphan_sweep_requested || !pending->retirements.empty() || !candidates->candidates.empty() ||
                                   candidates->has_more || candidates->deferred_by_staging ||
                                   candidates->deferred_by_reader_grace;
        span.attribute("recode.program_analysis.gc.pending_probe_count",
                       static_cast<std::int64_t>(pending->retirements.size()));
        span.attribute("recode.program_analysis.gc.candidate_probe_count",
                       static_cast<std::int64_t>(candidates->candidates.size()));
        span.attribute("recode.program_analysis.gc.snapshot_orphan_sweep_requested",
                       snapshot_orphan_sweep_requested);
        span.attribute("recode.program_analysis.gc.work_available", work_available);
        if (!work_available) {
            span.result("no_work");
            return false;
        }
        const auto active_bundle = program_analysis_catalog_->active_analysis_bundle();
        if (!active_bundle) {
            span.fail(active_bundle.error(), "read_gc_task_fingerprint");
            return std::unexpected(active_bundle.error());
        }
        const auto revision = projection_->checkpoint().value;
        const auto publication_revision = active_bundle->has_value()
                                              ? active_bundle->value().publication_revision
                                              : 0U;
        const auto fingerprint = std::to_string(revision) + ":" + std::to_string(publication_revision);
        const auto initial_payload = project_session_detail::serialize_program_analysis_gc_task({});
        const task_queue::TaskRequest request{
            .queue_name = "decompilation",
            .task_kind = "reclaim_program_analysis",
            .deduplication_key = "program_analysis_gc",
            .function_identity = "program_analysis_gc",
            .payload_json = initial_payload,
            .input_fingerprint = fingerprint,
            .requested_revision = revision,
            .priority = 800,
            .parameters_json = R"({"schemaVersion":1,"scope":"retired_analysis_artifacts"})",
            .persistent = true,
            .restart_if_terminal = true,
            .retry_failed_terminal_only = false,
            .restart_payload_json = initial_payload,
            .task_name = "Reclaim retired program-analysis artifacts"};
        const auto enqueued = task_queue_->enqueue_page(std::span{&request, 1U});
        if (!enqueued || enqueued->size() != 1U) {
            auto error = enqueued ? core::Error::make(core::DiagnosticCode::projection_failure,
                                                      "GC task enqueue returned an invalid result count")
                                  : enqueued.error();
            span.fail(error, "enqueue_gc_task");
            return std::unexpected(std::move(error));
        }
        span.attribute("recode.task.id", enqueued->front().task_id);
        span.attribute("recode.task_queue.coalesced", enqueued->front().coalesced);
        span.attribute("recode.task_queue.new_run", enqueued->front().new_run);
        span.result("enqueued");
        if (task_dispatcher_)
            task_dispatcher_->wake();
        return true;
    }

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

    /// Reconciles coverage only after all currently claimable decompilation tasks are terminal.
    /// @return Success when coverage is current or the queue still owns work.
    [[nodiscard]] core::Result<void> reconcile_dependency_coverage_if_idle() {
        if (!task_queue_)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable, "Dependency task queue is unavailable"));
        const auto counts = task_queue_->counts("decompilation");
        if (!counts)
            return std::unexpected(counts.error());
        if (counts->pending != 0U || counts->running != 0U || counts->retry_wait != 0U)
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
        const auto parsed = project_session_detail::parse_decompile_all_task(task.payload_json);
        if (task.task_kind != "source_refresh" ||
            task.parameters_json != project_session_detail::serialize_decompile_all_parameters() ||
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
        if (state.worklist_run_id == 0U)
            state.worklist_run_id = task.active_run_id;
        const auto backfill = dependency_index_->backfill_progress();
        if (!backfill)
            return std::unexpected(backfill.error());
        auto query = projection_->pinned_snapshot();
        if (!query || !backfill->has_value() || !backfill->value().enumeration_complete ||
            backfill->value().project_revision != query->current_revision().value)
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{500});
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
                return yield_decompile_all_task(task, state, std::chrono::milliseconds{500});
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
            state.function_scan_complete = false;
            state.source_file_cursor = {};
            state.page_source_files.clear();
            state.source_file_page_enqueued = false;
            state.completed_source_files = 0U;
            state.failed_source_files = 0U;
            state.source_files_complete = false;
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
            for (const auto& function : state.page_functions) {
                const auto task_name = task_names.find(function.function_identity);
                requests.push_back(project_session_detail::make_decompile_function_task_request(
                    function.function_identity, current_revision,
                    project_session_detail::DurableTaskOptions{state.force_all}, 100, std::nullopt, true,
                    project_session_detail::serialize_task_options(
                        project_session_detail::DurableTaskOptions{true}),
                    task_name == task_names.end() ? std::string{} : task_name->second));
            }
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            state.page_enqueued = true;
            if (task_dispatcher_)
                task_dispatcher_->wake();
            span.attribute("recode.task_queue.page_size", static_cast<std::int64_t>(state.page_functions.size()));
            span.result("page_admitted");
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{500});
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
        if (active_children != 0U)
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{500});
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

        if (!source_regeneration_enabled()) {
            if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id,
                                                                                   state.worklist_run_id);
                !cleared)
                return std::unexpected(cleared.error());
            return task_queue::TaskHandlerResult{"all_internal_function_artifacts_complete", false};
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
                state.source_files_complete = true;
                if (state.failed_source_files == 0U)
                    if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id,
                                                                                           state.worklist_run_id);
                        !cleared)
                        return std::unexpected(cleared.error());
                span.attribute("recode.source_refresh.all_functions.unique_source_files",
                               static_cast<std::int64_t>(state.completed_source_files));
                source_page_span.result("worklist_complete");
                return task_queue::TaskHandlerResult{
                    state.failed_source_files == 0U ? "all_internal_functions_and_sources_complete"
                                                    : "all_internal_functions_sources_partial",
                    false};
            }
            state.page_source_files = page->source_files;
            state.source_file_page_enqueued = false;
            source_page_span.result("page_loaded");
        }
        std::vector<std::string> resource_keys;
        resource_keys.reserve(state.page_source_files.size());
        for (const auto& identity : state.page_source_files)
            resource_keys.push_back(project_session_detail::source_file_task_resource_key(identity));
        if (!state.source_file_page_enqueued) {
            telemetry::Span enqueue_span{"task_queue.decompile_all.source_file_page_enqueue",
                                         telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                         "task_queue"};
            enqueue_span.attribute("recode.task_queue.page_size",
                                   static_cast<std::int64_t>(state.page_source_files.size()));
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(state.page_source_files.size());
            for (const auto& identity : state.page_source_files)
                requests.push_back(project_session_detail::make_regenerate_source_file_task_request(
                    {identity}, state.project_revision, 100, std::nullopt, 0U, true,
                    state.force_all ? state.worklist_run_id : 0U, state.worklist_run_id));
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            state.source_file_page_enqueued = true;
            if (task_dispatcher_)
                task_dispatcher_->wake();
            enqueue_span.result("page_admitted");
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{500});
        }
        telemetry::Span status_span{"task_queue.decompile_all.source_file_page_status",
                                    telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                    "task_queue"};
        status_span.attribute("recode.task_queue.page_size",
                              static_cast<std::int64_t>(state.page_source_files.size()));
        const auto file_counts = task_queue_->task_page_counts("decompilation", "regenerate_source_file", resource_keys);
        if (!file_counts)
            return std::unexpected(file_counts.error());
        if (file_counts->total() != state.page_source_files.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Project-wide refresh lost one or more globally shared source-file tasks"));
        status_span.attribute("recode.task_queue.completed_count", static_cast<std::int64_t>(file_counts->completed));
        status_span.attribute("recode.task_queue.active_count", static_cast<std::int64_t>(file_counts->active()));
        status_span.attribute("recode.task_queue.failed_count", static_cast<std::int64_t>(file_counts->failed));
        if (file_counts->active() != 0U) {
            status_span.result("page_in_progress");
            return yield_decompile_all_task(task, state, std::chrono::milliseconds{500});
        }
        status_span.result("page_complete");
        state.failed_source_files += file_counts->failed + file_counts->cancelled + file_counts->superseded;
        state.completed_source_files += file_counts->completed + file_counts->failed + file_counts->cancelled +
                                        file_counts->superseded;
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

    /// Stages current owner files for a bounded set of function identities using the indexed member-owner query.
    [[nodiscard]] core::Result<void> stage_function_source_files(
        std::uint64_t task_id, std::uint64_t worklist_run_id, std::span<const std::string> function_ids) {
        if (function_ids.empty())
            return {};
        constexpr auto member_limit = core::contracts::maximum_generated_source_member_owner_batch_size;
        constexpr auto function_limit = member_limit / 2U;
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Project query is unavailable while staging function output files"));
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
            if (!owners)
                return std::unexpected(owners.error());
            std::vector<core::SourceFileIdentity> identities;
            identities.reserve(owners->size());
            for (const auto& owner : *owners)
                identities.push_back({owner.file_id});
            if (const auto staged = dependency_index_->stage_source_refresh_files(task_id, worklist_run_id,
                                                                                   identities);
                !staged)
                return std::unexpected(staged.error());
        }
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
                                        std::stop_token stop) {
        constexpr std::uint32_t page_limit{500U};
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
                    state.keys, state.entity_file_cursor, page_limit);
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
                    state.include_file_seeds, state.include_file_cursor, page_limit);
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
            const auto pending = dependency_index_->query_pending_source_files(state.pending_file_cursor, page_limit);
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
                state.source_files_complete = true;
                const bool incomplete = state.source_file_coverage_incomplete || state.source_file_error_count != 0U ||
                                        state.function_error_count != 0U || state.function_coverage_incomplete;
                if (!incomplete)
                    if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id,
                                                                                           state.worklist_run_id);
                        !cleared)
                        return std::unexpected(cleared.error());
                return task_queue::TaskHandlerResult{
                    incomplete ? "source_refresh_partial" : "source_refresh_complete", false};
            }
            state.page_source_files = page->source_files;
            state.source_file_page_enqueued = false;
        }

        std::vector<std::string> resource_keys;
        resource_keys.reserve(state.page_source_files.size());
        for (const auto& identity : state.page_source_files)
            resource_keys.push_back(project_session_detail::source_file_task_resource_key(identity));
        if (!state.source_file_page_enqueued) {
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(state.page_source_files.size());
            for (const auto& identity : state.page_source_files)
                requests.push_back(project_session_detail::make_regenerate_source_file_task_request(
                    {identity}, state.project_revision, state.priority, std::nullopt,
                    state.options.source_overlay_revision, true,
                    (state.restart_existing_tasks || state.options.force_native_decompilation)
                        ? state.worklist_run_id
                        : 0U,
                    state.worklist_run_id));
            const auto enqueued = task_queue_->enqueue_page(requests);
            if (!enqueued)
                return std::unexpected(enqueued.error());
            state.source_file_page_enqueued = true;
            if (task_dispatcher_)
                task_dispatcher_->wake();
            return yield(std::chrono::milliseconds{500});
        }

        const auto counts = task_queue_->task_page_counts("decompilation", "regenerate_source_file", resource_keys);
        if (!counts)
            return std::unexpected(counts.error());
        if (counts->total() != state.page_source_files.size())
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::projection_failure,
                "Source-refresh coordinator lost one or more globally shared file regeneration tasks"));
        if (counts->active() != 0U)
            return yield(std::chrono::milliseconds{500});
        const auto errors = counts->failed + counts->cancelled + counts->superseded;
        state.discovered_source_files += state.page_source_files.size();
        state.completed_source_files += counts->completed + errors;
        state.source_file_error_count += errors;
        state.file_work_cursor = state.page_source_files.back();
        state.page_source_files.clear();
        state.source_file_page_enqueued = false;
        return yield(std::chrono::milliseconds{0});
    }

    /// Runs one unified impact scope: discover and finish function artifacts, then regenerate its unique files.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_source_refresh_impact_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"task_queue.source_refresh", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        constexpr std::uint32_t page_limit{500U};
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
            if (const auto cleared = dependency_index_->clear_source_refresh_files(task.task_id, state.worklist_run_id);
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
            state.source_file_seeds_staged = false;
            state.source_file_seeds_enqueued = false;
            state.entity_file_discovery_complete = state.keys.empty();
            state.include_file_discovery_complete = state.include_file_seeds.empty();
            state.pending_file_discovery_started = false;
            state.pending_file_discovery_complete = false;
            state.source_files_complete = false;
            state.source_file_page_enqueued = false;
            state.discovered_source_files = 0U;
            state.completed_source_files = 0U;
            state.source_file_error_count = 0U;
            state.source_file_coverage_incomplete = false;
            return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{0});
        }

        // Publish explicit entity files as soon as their mutation is committed. These files do not
        // require the project-wide dependency backfill; waiting for it here delayed simple type/global
        // renames even when their selected headers were already known.
        if (source_regeneration_enabled() && !state.source_file_seeds.empty() &&
            state.direct_function_seeds.empty() && !state.source_file_seeds_enqueued) {
            const auto cache_generation =
                (state.restart_existing_tasks || state.options.force_native_decompilation)
                    ? state.worklist_run_id
                    : 0U;
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(state.source_file_seeds.size());
            for (const auto& identity : state.source_file_seeds)
                requests.push_back(project_session_detail::make_regenerate_source_file_task_request(
                    {identity}, state.project_revision, state.priority, std::nullopt,
                    state.options.source_overlay_revision, true, cache_generation, state.worklist_run_id));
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
                            state.source_file_seeds_staged = false;
                            state.source_file_seeds_enqueued = false;
                            state.entity_file_discovery_complete = state.keys.empty();
                            state.include_file_discovery_complete = state.include_file_seeds.empty();
                            state.pending_file_discovery_started = false;
                            state.pending_file_discovery_complete = false;
                            state.source_files_complete = false;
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
                const auto task_names = function_query
                                            ? project_session_detail::decompile_function_task_names(
                                                  *function_query, state.page_functions)
                                            : std::unordered_map<std::string, std::string>{};
                std::vector<task_queue::TaskRequest> requests;
                requests.reserve(state.page_functions.size());
                for (const auto& function_identity : state.page_functions) {
                    const auto name = task_names.find(function_identity);
                    requests.push_back(project_session_detail::make_decompile_function_task_request(
                        function_identity, state.project_revision, state.options, state.priority, std::nullopt,
                        state.restart_existing_tasks, {},
                        name == task_names.end() ? std::string{} : name->second));
                }
                const auto enqueued = task_queue_->enqueue_page(requests);
                if (!enqueued)
                    return std::unexpected(enqueued.error());
                state.function_page_enqueued = true;
                if (task_dispatcher_)
                    task_dispatcher_->wake();
                return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{500});
            }
            if (!state.functions_complete && state.function_page_enqueued) {
                const auto counts = task_queue_->function_page_counts("decompilation", state.page_functions);
                if (!counts)
                    return std::unexpected(counts.error());
                if (counts->total() != state.page_functions.size())
                    return std::unexpected(core::Error::make(
                        core::DiagnosticCode::projection_failure,
                        "Source-refresh coordinator lost one or more globally shared function tasks"));
                if (counts->active() != 0U)
                    return yield_source_refresh_impact_task(task, state, std::chrono::milliseconds{500});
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
        const auto result = execute_source_refresh_impact_files(task, state, stop);
        if (!result)
            return std::unexpected(result.error());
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
        span.attribute("recode.source.file.identity_bytes", static_cast<std::int64_t>(parsed->identity.id.size()));
        span.attribute("recode.source.file.cache_generation_id",
                       static_cast<std::int64_t>(source_cache_generation));
        const auto output = publisher(parsed->identity, task.requested_revision, task.input_fingerprint,
                                      source_cache_generation, stop);
        if (!output) {
            span.fail(output.error(), "source_file_publication");
            return std::unexpected(output.error());
        }
        span.result("published");
        return task_queue::TaskHandlerResult{"source_file_regenerated", false};
    }

    /// Executes one bounded, restartable DFG-generation stage of the project-level semantic build task.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_program_semantics_dfg_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"program_analysis.task.build_dfg_step", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.task.run_id", task.active_run_id);
        span.attribute("recode.task.attempt_count", static_cast<std::int64_t>(task.attempt_count));
        const auto parsed = project_session_detail::parse_program_semantics_build_task(task.payload_json);
        std::string_view claim_failure;
        if (!parsed)
            claim_failure = "invalid_payload";
        else if (task.task_kind != "build_program_semantics")
            claim_failure = "wrong_task_kind";
        else if (!task.persistent)
            claim_failure = "not_persistent";
        else if (task.task_id <= 0)
            claim_failure = "invalid_task_id";
        else if (task.active_run_id <= 0)
            claim_failure = "invalid_active_run_id";
        else if (task.attempt_count == 0U)
            claim_failure = "missing_attempt_fence";
        else if (task.lease_owner.empty())
            claim_failure = "missing_lease_owner";
        else if (task.parameters_json != project_session_detail::serialize_program_semantics_build_parameters(
                                             parsed && parsed->include_psm))
            claim_failure = "unexpected_product_parameters";
        if (!claim_failure.empty()) {
            span.attribute("recode.program_analysis.task.validation_failure", claim_failure);
            span.attribute("recode.program_analysis.task.task_kind", task.task_kind);
            span.attribute("recode.program_analysis.task.payload_bytes",
                           static_cast<std::int64_t>(task.payload_json.size()));
            span.attribute("recode.program_analysis.task.parameters", task.parameters_json);
            auto error = core::Error::make(core::DiagnosticCode::unsupported,
                                           "Program semantic task validation failed at " + std::string{claim_failure});
            span.fail(error, "validate_task_claim");
            return std::unexpected(std::move(error));
        }
        const auto state = *parsed;
        const auto current_revision = projection_->checkpoint().value;
        if (state.project_revision == 0U || task.requested_revision != state.project_revision ||
            current_revision != state.project_revision) {
            auto error = core::Error::make(
                core::DiagnosticCode::conflict,
                "Project source changed while the DFG generation task was queued or running",
                "Start a new project semantic build against the current source revision.");
            span.fail(error, "validate_source_epoch");
            return std::unexpected(std::move(error));
        }
        if (!program_analysis_catalog_ || !global_dfg_body_store_ || !global_dfg_graph_page_store_) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Durable DFG generation or graph-page storage is unavailable");
            span.fail(error, "resolve_durable_analysis_stores");
            return std::unexpected(std::move(error));
        }
        const auto runtime_profile = capture_global_dfg_runtime_source_profile(decoder_for_read());
        if (!runtime_profile) {
            span.fail(runtime_profile.error(), "capture_runtime_source_profile");
            return std::unexpected(runtime_profile.error());
        }
        const auto& source_profile_input = runtime_profile->identity;
        const auto profile_fingerprint = program_analysis::make_global_dfg_profile_fingerprint(source_profile_input);
        if (!profile_fingerprint) {
            span.fail(profile_fingerprint.error(), "compute_source_profile_fingerprint");
            return std::unexpected(profile_fingerprint.error());
        }
        const auto profile_generation_prefix = "dfg-" + *profile_fingerprint + "-";
        std::string generation_prefix;
        std::string machine_data_fingerprint;
        auto generation_id = state.generation_id;
        if (generation_id.empty()) {
            if (state.stage != "build_dfg") {
                const auto error = core::Error::make(
                    core::DiagnosticCode::event_corrupt,
                    "A non-initial Program Analysis stage has no pinned DFG generation identity");
                span.fail(error, "missing_generation_source_identity");
                return std::unexpected(error);
            }
            const auto service = global_dfg_service();
            if (!service) {
                span.fail(service.error(), "capture_machine_data_source_identity");
                return std::unexpected(service.error());
            }
            const auto machine_data_manifest = (*service)->get_machine_data_manifest();
            if (!machine_data_manifest) {
                span.fail(machine_data_manifest.error(), "read_machine_data_source_identity");
                return std::unexpected(machine_data_manifest.error());
            }
            const auto machine_identity = program_analysis::make_global_dfg_machine_data_fingerprint(
                machine_data_manifest->content_id);
            if (!machine_identity) {
                span.fail(machine_identity.error(), "validate_machine_data_source_identity");
                return std::unexpected(machine_identity.error());
            }
            machine_data_fingerprint = *machine_identity;
            generation_prefix = profile_generation_prefix + machine_data_fingerprint + "-";
            if (projection_->checkpoint().value != state.project_revision) {
                const auto error = core::Error::make(
                    core::DiagnosticCode::conflict,
                    "Project source changed while the Global DFG machine-data identity was captured");
                span.fail(error, "validate_source_after_machine_manifest_capture");
                return std::unexpected(error);
            }
            const auto generation_material = config_.id.value() + ":" + std::to_string(task.task_id) + ":" +
                                             std::to_string(task.active_run_id) + ":" +
                                             std::to_string(state.project_revision) + ":" +
                                             *profile_fingerprint + ":" + machine_data_manifest->content_id;
            generation_id = generation_prefix + core::sha256_digest_hex(generation_material);
            span.attribute("recode.program_analysis.dfg_generation.machine_data_content_id",
                           machine_data_manifest->content_id);
            span.attribute("recode.program_analysis.dfg_generation.machine_data_region_count",
                           static_cast<std::int64_t>(machine_data_manifest->regions.size()));
        } else {
            // The first DFG page pins its complete source identity in the durable task payload. Later pages recover
            // that prefix from the bounded generation ID instead of re-copying the entire machine-data manifest.
            constexpr std::size_t fingerprint_bytes{64U};
            const auto profile_matches = generation_id.starts_with(profile_generation_prefix);
            const auto machine_start = profile_generation_prefix.size();
            const auto machine_field_available = generation_id.size() >= machine_start + fingerprint_bytes + 1U &&
                                                 generation_id[machine_start + fingerprint_bytes] == '-';
            bool valid_machine_fingerprint = machine_field_available;
            if (machine_field_available) {
                for (std::size_t index{}; index < fingerprint_bytes; ++index) {
                    const auto value = generation_id[machine_start + index];
                    valid_machine_fingerprint = valid_machine_fingerprint &&
                        ((value >= '0' && value <= '9') || (value >= 'a' && value <= 'f'));
                }
            }
            if (!profile_matches || !valid_machine_fingerprint) {
                auto restarted = state;
                restarted.project_revision = current_revision;
                restarted.stage = "build_dfg";
                restarted.cursor.reset();
                restarted.membership_cursor.reset();
                restarted.generation_id.clear();
                const auto yielded = task_queue_->yield_task(
                    task.task_id, task.active_run_id, task.lease_owner,
                    project_session_detail::serialize_program_semantics_build_task(restarted), 0U, 0U);
                if (!yielded) {
                    span.fail(yielded.error(), "restart_for_changed_dfg_source_profile");
                    return std::unexpected(yielded.error());
                }
                span.attribute("recode.program_analysis.dfg_generation.source_profile_changed", true);
                span.result("restarted_for_source_profile_change");
                return task_queue::TaskHandlerResult{"dfg_source_profile_restarted", false, true};
            }
            machine_data_fingerprint = generation_id.substr(machine_start, fingerprint_bytes);
            generation_prefix = profile_generation_prefix + machine_data_fingerprint + "-";
        }
        span.attribute("recode.program_analysis.dfg_generation.profile_fingerprint", *profile_fingerprint);
        span.attribute("recode.program_analysis.dfg_generation.machine_data_fingerprint", machine_data_fingerprint);
        span.attribute("recode.program_analysis.dfg_generation.id", generation_id);
        if (stop.stop_requested()) {
            auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                           "Program semantic task was stopped before its bounded work step");
            span.fail(error, "stop_before_batch");
            return std::unexpected(std::move(error));
        }
        const auto active_before = program_analysis_catalog_->active_dfg_generation();
        if (!active_before) {
            span.fail(active_before.error(), "read_active_generation");
            return std::unexpected(active_before.error());
        }
        project_session_detail::ProgramSemanticsBuildTask next = state;
        if (state.stage == "build_dfg" && state.generation_id.empty() && state.include_psm &&
            active_before->has_value() && active_before->value().source_revision == state.project_revision &&
            active_before->value().generation_id.starts_with(generation_prefix)) {
            // A PSM-only refresh can reuse the exact already-published DFG source epoch after process restart.
            generation_id = active_before->value().generation_id;
            next.generation_id = generation_id;
            next.stage = "restore_dfg_for_psm";
            next.cursor.reset();
            next.membership_cursor.reset();
            const auto yielded =
                task_queue_->yield_task(task.task_id, task.active_run_id, task.lease_owner,
                                        project_session_detail::serialize_program_semantics_build_task(next), 0U,
                                        active_before->value().coverage.graphs_built);
            if (!yielded) {
                span.fail(yielded.error(), "yield_for_psm_dfg_restore");
                return std::unexpected(yielded.error());
            }
            span.attribute("recode.program_analysis.psm.dfg_reused", true);
            span.result("yielded_for_dfg_restore");
            return task_queue::TaskHandlerResult{"dfg_generation_reused", false, true};
        }
        const auto fence = static_cast<std::uint64_t>(task.attempt_count);
        if (state.stage == "build_dfg" || state.stage == "reconcile_graph_revisions") {
            if (const auto begun = program_analysis_catalog_->begin_dfg_generation(
                    generation_id, state.project_revision, fence, task.lease_owner);
                !begun) {
                span.fail(begun.error(), "claim_generation_writer_fence");
                return std::unexpected(begun.error());
            }
            const auto reconciled_orphans =
                global_dfg_graph_page_store_->reconcile_fenced_orphaned_pages(1024U);
            if (!reconciled_orphans) {
                span.fail(reconciled_orphans.error(), "reconcile_fenced_graph_page_orphans");
                return std::unexpected(reconciled_orphans.error());
            }
            span.attribute("recode.program_analysis.dfg_generation.orphan_candidates_examined",
                           static_cast<std::int64_t>(reconciled_orphans->candidates_examined));
            span.attribute("recode.program_analysis.dfg_generation.orphan_packs_removed",
                           static_cast<std::int64_t>(reconciled_orphans->packs_removed));
            span.attribute("recode.program_analysis.dfg_generation.orphan_reachable_kept",
                           static_cast<std::int64_t>(reconciled_orphans->reachable_objects_kept));
            span.attribute("recode.program_analysis.dfg_generation.orphan_active_writers_deferred",
                           static_cast<std::int64_t>(reconciled_orphans->active_writers_deferred));
            span.attribute("recode.program_analysis.dfg_generation.orphan_reference_index_ready",
                           reconciled_orphans->object_reference_index_ready);
            span.attribute("recode.program_analysis.dfg_generation.orphan_reference_index_backfilled_rows",
                           static_cast<std::int64_t>(reconciled_orphans->object_reference_index_rows_backfilled));
            const auto reconciled_body_orphans =
                global_dfg_body_store_->reconcile_fenced_orphaned_body_objects(1024U);
            if (!reconciled_body_orphans) {
                span.fail(reconciled_body_orphans.error(), "reconcile_fenced_body_object_orphans");
                return std::unexpected(reconciled_body_orphans.error());
            }
            span.attribute("recode.program_analysis.dfg_generation.body_orphan_candidates_examined",
                           static_cast<std::int64_t>(reconciled_body_orphans->candidates_examined));
            span.attribute("recode.program_analysis.dfg_generation.body_orphan_packs_removed",
                           static_cast<std::int64_t>(reconciled_body_orphans->packs_removed));
            span.attribute("recode.program_analysis.dfg_generation.body_orphan_reachable_kept",
                           static_cast<std::int64_t>(reconciled_body_orphans->reachable_objects_kept));
            span.attribute("recode.program_analysis.dfg_generation.body_orphan_active_writers_deferred",
                           static_cast<std::int64_t>(reconciled_body_orphans->active_writers_deferred));
            span.attribute("recode.program_analysis.dfg_generation.body_object_reference_index_ready",
                           reconciled_body_orphans->object_reference_index_ready);
            span.attribute("recode.program_analysis.dfg_generation.body_object_reference_index_backfilled_rows",
                           static_cast<std::int64_t>(
                               reconciled_body_orphans->object_reference_index_rows_backfilled));
            if (!reconciled_orphans->object_reference_index_ready ||
                !reconciled_body_orphans->object_reference_index_ready) {
                // Keep retirement's shared-object checks index-only. Re-enter the same durable DFG stage after one
                // keyset batch so backfill work stays bounded and can resume after worker/process interruption.
                next.generation_id = generation_id;
                const auto yielded = task_queue_->yield_task(
                    task.task_id, task.active_run_id, task.lease_owner,
                    project_session_detail::serialize_program_semantics_build_task(next), 0U, 0U);
                if (!yielded) {
                    span.fail(yielded.error(), "yield_for_bounded_object_reference_backfill");
                    return std::unexpected(yielded.error());
                }
                span.attribute("recode.program_analysis.dfg_generation.object_reference_backfill_pending", true);
                span.result("yielded_for_object_reference_index_backfill");
                return task_queue::TaskHandlerResult{"dfg_object_reference_index_backfill", false, true};
            }
        } else if (!active_before->has_value() || active_before->value().generation_id != generation_id ||
                   active_before->value().source_revision != state.project_revision) {
            const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                 "PSM stage no longer references the active sealed DFG generation");
            span.fail(error, "validate_psm_dfg_pin");
            return std::unexpected(error);
        }

        if (state.stage == "build_dfg") {
            constexpr std::size_t function_batch_size = 8U;
            program_analysis::GlobalDfgProjectSourceProvider source_provider{*projection_};
            const core::contracts::ProjectModelFunctionCursorPageRequest page_request{state.cursor,
                                                                                      function_batch_size};
            const auto page = source_provider.function_page(page_request);
            if (!page) {
                span.fail(page.error(), "read_function_inventory_page");
                return std::unexpected(page.error());
            }
            span.attribute("recode.program_analysis.dfg_generation.batch_function_count",
                           static_cast<std::int64_t>(page->functions.size()));
            std::uint64_t reused_graph_count{};
            std::uint64_t rebuilt_graph_count{};
            for (std::size_t index{}; index < page->functions.size(); ++index) {
                if (stop.stop_requested()) {
                    auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                                   "Program semantic task was stopped between function builds");
                    span.fail(error, "stop_between_functions");
                    return std::unexpected(std::move(error));
                }
                if (projection_->checkpoint().value != state.project_revision) {
                    auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                   "Project source changed during the DFG inventory batch");
                    span.fail(error, "source_epoch_changed_during_batch");
                    return std::unexpected(std::move(error));
                }
                const auto& function = page->functions[index];
                const auto function_key = project_session_detail::program_function_key(function.key);
                const auto checkpointed = program_analysis_catalog_->staging_dfg_function(
                    generation_id, fence, task.lease_owner, function_key);
                if (!checkpointed) {
                    span.fail(checkpointed.error(), "read_function_checkpoint");
                    return std::unexpected(checkpointed.error());
                }
                if (checkpointed->has_value())
                    continue;

                program_analysis::DfgGenerationFunction membership;
                membership.function_key = function_key;
                if (function.external) {
                    membership.availability = program_analysis::DfgFunctionAvailability::external;
                    membership.frontier_reason = "external_declaration";
                } else {
                    bool reused_unchanged_graph{};
                    if (active_before->has_value() && active_before->value().generation_id != generation_id &&
                        active_before->value().generation_id.starts_with(generation_prefix) &&
                        generation_id.starts_with(generation_prefix)) {
                        const auto prior = program_analysis_catalog_->dfg_generation_function(
                            active_before->value().generation_id, function_key);
                        if (!prior && prior.error().code != core::DiagnosticCode::resource_unavailable) {
                            span.fail(prior.error(), "read_prior_generation_membership");
                            return std::unexpected(prior.error());
                        }
                        const auto current_body_revision =
                            source_provider.source_body_revision(function, page->row_sequences[index]);
                        if (!current_body_revision &&
                            current_body_revision.error().code != core::DiagnosticCode::resource_unavailable) {
                            span.fail(current_body_revision.error(), "read_current_body_source_revision");
                            return std::unexpected(current_body_revision.error());
                        }
                        if (prior && current_body_revision &&
                            prior->availability == program_analysis::DfgFunctionAvailability::built &&
                            prior->source_body_revision == *current_body_revision) {
                            // Reuse is admitted only when this exact function-local source revision is still in the
                            // canonical body index and the prior sealed generation points at that exact body.
                            const auto prior_body =
                                global_dfg_body_store_->find_function_body_record(function.key, *current_body_revision);
                            if (!prior_body) {
                                span.fail(prior_body.error(), "lookup_prior_canonical_body");
                                return std::unexpected(prior_body.error());
                            }
                            if (prior_body->has_value() && prior_body->value().locator == prior->body_locator &&
                                prior_body->value().body_revision == prior->graph_revision &&
                                prior_body->value().source_body_revision == prior->source_body_revision) {
                                const auto reused_pages = global_dfg_graph_page_store_->reuse_function_pages(
                                    active_before->value().generation_id, generation_id, fence, task.lease_owner,
                                    function_key, prior->graph_revision);
                                if (reused_pages) {
                                    membership = *prior;
                                    reused_unchanged_graph = true;
                                    ++reused_graph_count;
                                } else if (reused_pages.error().code != core::DiagnosticCode::resource_unavailable) {
                                    span.fail(reused_pages.error(), "reuse_prior_graph_pages");
                                    return std::unexpected(reused_pages.error());
                                }
                            }
                        }
                    }
                    if (reused_unchanged_graph) {
                        // Membership is written below after its viewer-page references are fully present.
                    } else {
                        auto graph = build_global_dfg_function(function, page->row_sequences[index], generation_id,
                                                               fence, task.lease_owner);
                        if (!graph) {
                            const auto frontier =
                                project_session_detail::program_analysis_frontier_reason(graph.error());
                            if (!frontier) {
                                span.fail(graph.error(), "build_local_dfg");
                                return std::unexpected(graph.error());
                            }
                            membership.availability = program_analysis::DfgFunctionAvailability::unavailable;
                            membership.frontier_reason = *frontier;
                            telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                                      "dfg_function_frontier", graph.error());
                        } else {
                            const auto body = global_dfg_body_store_->latest_function_body_record(function.key);
                            if (!body || !body->has_value()) {
                                const auto error =
                                    body ? core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "A built Global DFG has no durable body-store reference")
                                         : body.error();
                                span.fail(error, "resolve_built_function_body");
                                return std::unexpected(error);
                            }
                            if (body->value().body_revision != (*graph)->graph_version ||
                                body->value().source_body_revision == 0U) {
                                auto error = core::Error::make(
                                    core::DiagnosticCode::conflict,
                                    "Global DFG body-store reference does not match the staged local graph revision");
                                span.fail(error, "validate_built_body_revision");
                                return std::unexpected(std::move(error));
                            }
                            membership.availability = program_analysis::DfgFunctionAvailability::built;
                            membership.body_locator = body->value().locator;
                            membership.graph_revision = body->value().body_revision;
                            membership.source_body_revision = body->value().source_body_revision;
                            if (const auto pages = global_dfg_graph_page_store_->write_function_pages(
                                    generation_id, fence, task.lease_owner, function_key, **graph);
                                !pages) {
                                span.fail(pages.error(), "persist_graph_section_pages");
                                return std::unexpected(pages.error());
                            }
                            ++rebuilt_graph_count;
                        }
                    }
                }
                if (const auto written = program_analysis_catalog_->write_dfg_function(
                        generation_id, fence, task.lease_owner, membership);
                    !written) {
                    span.fail(written.error(), "checkpoint_function_membership");
                    return std::unexpected(written.error());
                }
            }
            if (projection_->checkpoint().value != state.project_revision) {
                auto error = core::Error::make(core::DiagnosticCode::conflict,
                                               "Project source changed before the DFG batch checkpoint");
                span.fail(error, "source_epoch_changed_before_checkpoint");
                return std::unexpected(std::move(error));
            }
            span.attribute("recode.program_analysis.dfg_generation.reused_graph_count",
                           static_cast<std::int64_t>(reused_graph_count));
            span.attribute("recode.program_analysis.dfg_generation.rebuilt_graph_count",
                           static_cast<std::int64_t>(rebuilt_graph_count));
            const auto coverage = program_analysis_catalog_->staging_dfg_coverage(
                generation_id, fence, task.lease_owner);
            if (!coverage) {
                span.fail(coverage.error(), "count_staged_membership");
                return std::unexpected(coverage.error());
            }
            if (page->has_more) {
                next.cursor = page->next_cursor;
                next.generation_id = generation_id;
                const auto yielded = task_queue_->yield_task(
                    task.task_id, task.active_run_id, task.lease_owner,
                    project_session_detail::serialize_program_semantics_build_task(next), coverage->functions_seen, 0U);
                if (!yielded) {
                    span.fail(yielded.error(), "yield_dfg_function_batch");
                    return std::unexpected(yielded.error());
                }
                span.attribute("recode.program_analysis.dfg_generation.completed_functions",
                               static_cast<std::int64_t>(coverage->functions_seen));
                span.result("yielded_after_dfg_batch");
                return task_queue::TaskHandlerResult{"dfg_generation_batch", false, true};
            }
            next.stage = "reconcile_graph_revisions";
            next.generation_id = generation_id;
            next.cursor.reset();
            next.membership_cursor.reset();
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner,
                project_session_detail::serialize_program_semantics_build_task(next), coverage->functions_seen, 0U);
            if (!yielded) {
                span.fail(yielded.error(), "yield_dfg_reconciliation_stage");
                return std::unexpected(yielded.error());
            }
            span.result("yielded_for_graph_revision_reconciliation");
            return task_queue::TaskHandlerResult{"dfg_generation_reconcile", false, true};
        }

        if (state.stage == "restore_dfg_for_psm") {
            constexpr std::uint32_t restore_page_size = 8U;
            const auto service = global_dfg_service();
            if (!service) {
                span.fail(service.error(), "acquire_global_dfg_for_restore");
                return std::unexpected(service.error());
            }
            const auto page = program_analysis_catalog_->dfg_function_page(
                generation_id,
                state.membership_cursor ? std::optional<std::string_view>{*state.membership_cursor} : std::nullopt,
                restore_page_size);
            if (!page) {
                span.fail(page.error(), "read_dfg_membership_for_restore");
                return std::unexpected(page.error());
            }
            std::string last_key;
            std::uint64_t restored_count{};
            for (const auto& membership : page->functions) {
                if (stop.stop_requested()) {
                    const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                                         "PSM DFG restoration was stopped between graph bodies");
                    span.fail(error, "stop_during_dfg_restore");
                    return std::unexpected(error);
                }
                if (membership.availability == program_analysis::DfgFunctionAvailability::built) {
                    const program_analysis::GlobalDfgFunctionBodyCatalogEntry body{
                        membership.function_key,
                        {membership.body_locator, membership.graph_revision, membership.source_body_revision}};
                    const auto restored = program_analysis::restore_global_dfg_function_body(
                        *global_dfg_body_store_, **service, body);
                    if (!restored) {
                        span.fail(restored.error(), "restore_canonical_dfg_body");
                        return std::unexpected(restored.error());
                    }
                    ++restored_count;
                }
                last_key = membership.function_key;
            }
            if (projection_->checkpoint().value != state.project_revision) {
                const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                     "Project source changed during PSM DFG restoration");
                span.fail(error, "validate_source_after_dfg_restore");
                return std::unexpected(error);
            }
            if (page->has_more) {
                next.membership_cursor = last_key;
                const auto yielded = task_queue_->yield_task(
                    task.task_id, task.active_run_id, task.lease_owner,
                    project_session_detail::serialize_program_semantics_build_task(next),
                    task.progress_completed + restored_count, active_before->value().coverage.graphs_built);
                if (!yielded) {
                    span.fail(yielded.error(), "yield_dfg_restore_page");
                    return std::unexpected(yielded.error());
                }
                span.attribute("recode.program_analysis.psm.dfg_restore_page_count",
                               static_cast<std::int64_t>(restored_count));
                span.result("yielded_after_dfg_restore_page");
                return task_queue::TaskHandlerResult{"psm_dfg_restore_page", false, true};
            }
            next.stage = "build_psm";
            next.membership_cursor.reset();
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner,
                project_session_detail::serialize_program_semantics_build_task(next),
                active_before->value().coverage.graphs_built, active_before->value().coverage.graphs_built);
            if (!yielded) {
                span.fail(yielded.error(), "yield_for_psm_build");
                return std::unexpected(yielded.error());
            }
            span.attribute("recode.program_analysis.psm.dfg_restore_page_count",
                           static_cast<std::int64_t>(restored_count));
            span.result("yielded_for_psm_build");
            return task_queue::TaskHandlerResult{"psm_dfg_restored", false, true};
        }

        if (state.stage == "build_psm") {
            telemetry::Span psm_span{"program_analysis.task.build_psm_snapshot", telemetry::current_operation_id(),
                                     telemetry::SpanKind::internal, "program_analysis"};
            psm_span.attribute("recode.program.id", config_.id.value());
            psm_span.attribute("recode.program_analysis.dfg_generation.id", generation_id);
            const auto already_published = program_analysis_catalog_->active_psm_generation();
            if (!already_published) {
                psm_span.fail(already_published.error(), "read_existing_psm_publication");
                return std::unexpected(already_published.error());
            }
            if (already_published->has_value() && already_published->value().fresh &&
                already_published->value().generation.dfg_generation_id == generation_id) {
                psm_span.attribute("recode.program_analysis.psm.publication_reconciled", true);
                psm_span.result("publication_reconciled");
                span.result("psm_publication_reconciled");
                return task_queue::TaskHandlerResult{"psm_generation_published", false};
            }
            auto process_build_admission =
                program_analysis::ProcessPsmBuildAdmission::try_acquire();
            if (!process_build_admission) {
                constexpr auto retry_delay{std::chrono::seconds{2}};
                psm_span.attribute("recode.program_analysis.psm_build.admission", "deferred_process_slot_busy");
                psm_span.attribute("recode.program_analysis.psm_build.admission_retry_delay_ms",
                                   static_cast<std::int64_t>(retry_delay.count() * 1000));
                psm_span.result("yielded_for_process_admission");
                telemetry::log(
                    telemetry::Severity::info, "program_analysis",
                    "Deferred whole-program PSM build because another project owns the process build slot",
                    std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                               telemetry::Field{"recode.task.id", task.task_id},
                               telemetry::Field{"recode.program_analysis.psm_build.admission_retry_delay_ms",
                                                static_cast<std::int64_t>(retry_delay.count() * 1000)}});
                const auto yielded = task_queue_->yield_task(
                    task.task_id, task.active_run_id, task.lease_owner,
                    project_session_detail::serialize_program_semantics_build_task(state),
                    task.progress_completed, task.progress_total, retry_delay);
                if (!yielded) {
                    psm_span.fail(yielded.error(), "yield_for_process_admission");
                    return std::unexpected(yielded.error());
                }
                span.attribute("recode.program_analysis.psm_build.admission", "deferred_process_slot_busy");
                span.result("yielded_for_process_admission");
                return task_queue::TaskHandlerResult{"psm_build_process_admission_wait", false, true};
            }
            psm_span.attribute("recode.program_analysis.psm_build.admission", "process_slot_acquired");
            psm_span.attribute("recode.program_analysis.psm_build.maximum_active_process_builds",
                               static_cast<std::int64_t>(1));
            program_analysis::ProcessMemorySpanSampler process_memory_sampler{
                psm_span, std::chrono::milliseconds{100},
                program_analysis::runtime_psm_maximum_private_growth_bytes,
                program_analysis::runtime_psm_minimum_available_physical_reserve_bytes};
            process_memory_sampler.set_stage(program_analysis::ProcessPsmMemoryStage::admission);
            const auto yield_for_memory_headroom = [&](std::string_view stage)
                -> core::Result<task_queue::TaskHandlerResult> {
                if (process_memory_sampler.hard_private_growth_limit_exceeded()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::resource_unavailable,
                        "PSM build exceeded the fixed process-private growth limit",
                        "The same build would exceed the configured memory envelope again; reduce its working set or "
                        "adjust the reviewed PSM memory policy before retrying.");
                    psm_span.attribute("recode.program_analysis.psm_build.admission",
                                       "rejected_fixed_private_growth_limit");
                    psm_span.attribute("recode.program_analysis.psm_build.memory_pressure_stage", stage);
                    psm_span.attribute("recode.program_analysis.psm_build.memory_pressure_reason",
                                       "fixed_private_growth_limit_exceeded");
                    psm_span.attribute("recode.program_analysis.psm_build.peak_private_growth_bytes",
                                       static_cast<std::int64_t>(std::min<std::uint64_t>(
                                           process_memory_sampler.peak_private_growth_bytes(),
                                           static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))));
                    psm_span.attribute("recode.program_analysis.psm_build.maximum_private_growth_bytes",
                                       static_cast<std::int64_t>(
                                           program_analysis::runtime_psm_maximum_private_growth_bytes));
                    psm_span.fail(error, "fixed_private_growth_limit_exceeded");
                    telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                              "psm_build_fixed_private_growth_limit", error);
                    return std::unexpected(error);
                }
                constexpr auto retry_delay{std::chrono::seconds{10}};
                psm_span.attribute("recode.program_analysis.psm_build.admission",
                                   "deferred_system_memory_headroom");
                psm_span.attribute("recode.program_analysis.psm_build.memory_pressure_stage", stage);
                psm_span.attribute("recode.program_analysis.psm_build.memory_pressure_reason",
                                   "sampled_host_headroom_or_private_growth_limit");
                psm_span.attribute("recode.program_analysis.psm_build.admission_retry_delay_ms",
                                   static_cast<std::int64_t>(retry_delay.count() * 1000));
                telemetry::log(
                    telemetry::Severity::info, "program_analysis",
                    "Deferred PSM build after a sampled memory budget was exceeded",
                    std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                               telemetry::Field{"recode.task.id", task.task_id},
                               telemetry::Field{"stage", std::string{stage}},
                               telemetry::Field{"minimum_available_physical_bytes",
                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                       process_memory_sampler.minimum_available_physical_bytes(),
                                       static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                               telemetry::Field{"minimum_effective_growth_limit_bytes",
                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                       process_memory_sampler.minimum_effective_growth_limit_bytes(),
                                       static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                               telemetry::Field{"peak_private_growth_bytes",
                                   static_cast<std::int64_t>(std::min<std::uint64_t>(
                                       process_memory_sampler.peak_private_growth_bytes(),
                                       static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max())))},
                               telemetry::Field{"minimum_available_physical_reserve_bytes",
                                   static_cast<std::int64_t>(
                                       program_analysis::runtime_psm_minimum_available_physical_reserve_bytes)},
                               telemetry::Field{"maximum_private_growth_bytes",
                                   static_cast<std::int64_t>(
                                       program_analysis::runtime_psm_maximum_private_growth_bytes)},
                               telemetry::Field{"retry_delay_ms",
                                   static_cast<std::int64_t>(retry_delay.count() * 1000)}});
                process_memory_sampler.finish();
                const auto yielded = task_queue_->yield_task(
                    task.task_id, task.active_run_id, task.lease_owner,
                    project_session_detail::serialize_program_semantics_build_task(state),
                    task.progress_completed, task.progress_total, retry_delay);
                if (!yielded) {
                    psm_span.fail(yielded.error(), "yield_for_system_memory_headroom");
                    return std::unexpected(yielded.error());
                }
                span.attribute("recode.program_analysis.psm_build.admission",
                               "deferred_system_memory_headroom");
                span.result("yielded_for_system_memory_headroom");
                return task_queue::TaskHandlerResult{"psm_build_system_memory_headroom_wait", false, true};
            };
            // Keep every long-running PSM stage on the same cooperative stop path. The sampler runs
            // independently, so these bounded checkpoints observe its latest sample without taking locks.
            const auto psm_build_should_cancel = [&] {
                return stop.stop_requested() || process_memory_sampler.memory_budget_exceeded();
            };
            if (process_memory_sampler.memory_budget_exceeded()) {
                const auto deferred = yield_for_memory_headroom("before_psm_writer_claim");
                if (!deferred)
                    return std::unexpected(deferred.error());
                return *deferred;
            }
            if (const auto claimed = program_analysis_catalog_->begin_psm_build(
                    generation_id, state.project_revision, fence, task.lease_owner);
                !claimed) {
                psm_span.fail(claimed.error(), "claim_psm_writer_fence");
                return std::unexpected(claimed.error());
            }
            psm_span.attribute("recode.program_analysis.psm_build.admission", "admitted");
            const auto service = global_dfg_service();
            if (!service) {
                psm_span.fail(service.error(), "acquire_global_dfg_for_psm");
                return std::unexpected(service.error());
            }
            auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
            if (!semantic_service) {
                const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                     "Class Recovery service factory returned no service");
                psm_span.fail(error, "create_class_recovery_service");
                return std::unexpected(error);
            }
            recode::core::contracts::SemanticSnapshotStoreLimits store_limits;
            store_limits.maximum_snapshot_bytes = 256U * 1024U * 1024U;
            store_limits.maximum_store_bytes = 4ULL * 1024ULL * 1024ULL * 1024ULL;
            recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
                config_.directory / "program-analysis" / "psm-snapshots", store_limits};
            recode::core::contracts::ClassRecoveryBuildPolicy policy;
            policy.is_cancelled = [stop, &process_memory_sampler] {
                if (stop.stop_requested())
                    return true;
                // Check the process envelope at the same cooperative boundaries where Class Recovery checks
                // cancellation. The background sampler catches long stages, while this synchronous sample avoids
                // waiting for its timer when the solver is already at a safe stopping point.
                process_memory_sampler.sample_now();
                return process_memory_sampler.memory_budget_exceeded();
            };
            policy.maximum_functions = program_analysis::runtime_psm_maximum_functions;
            policy.maximum_estimated_graph_projection_bytes =
                program_analysis::runtime_psm_maximum_graph_projection_bytes;
            policy.maximum_occurrences = program_analysis::runtime_psm_maximum_occurrences;
            policy.maximum_work_items = program_analysis::runtime_psm_maximum_work_items;
            policy.on_stage = [&process_memory_sampler](std::string_view stage) {
                using program_analysis::ProcessPsmMemoryStage;
                if (stage == "function_inventory")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::function_inventory);
                else if (stage == "graph_handoff")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::graph_handoff);
                else if (stage == "global_memory_transfers")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::global_memory_transfers);
                else if (stage == "memory_state_type_transfers")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::memory_state_type_transfers);
                else if (stage == "interprocedural_memory_type_transfers")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::interprocedural_memory_type_transfers);
                else if (stage == "derive_use_observations")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::derive_use_observations);
                else if (stage == "graph_projection_release")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::graph_projection_release);
                else if (stage == "snapshot_encoding")
                    process_memory_sampler.set_stage(ProcessPsmMemoryStage::snapshot_encoding);
            };
            program_analysis::annotate_runtime_psm_build_limits(psm_span);
            recode::core::contracts::SemanticProgramSourceManifest source_manifest;
            std::shared_ptr<pe_service::PeImage> primary_image;
            std::shared_ptr<const core::ArchitectureDescription> source_architecture;
            core::BinaryArtifact primary_artifact;
            process_memory_sampler.set_stage(program_analysis::ProcessPsmMemoryStage::source_manifest);
            {
                std::scoped_lock session_lock{mutex_};
                primary_image = image_;
                source_architecture = architecture_;
                primary_artifact = config_.primary_artifact;
            }
            telemetry::Span source_manifest_span{"program_analysis.psm_build.source_manifest",
                                                 telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                                 "program_analysis"};
            if (primary_image && source_architecture && primary_artifact.format == "PE") {
                const auto& parsed_image = primary_image->parsed_image();
                const auto source_bytes = parsed_image.file_bytes();
                const auto source_digest = core::sha256_digest_hex(
                    std::span<const std::uint8_t>{source_bytes});
                const auto source_byte_count = static_cast<std::uint64_t>(source_bytes.size());
                if ((primary_artifact.byte_size != 0U && primary_artifact.byte_size != source_byte_count) ||
                    (!primary_artifact.sha256.empty() && primary_artifact.sha256 != source_digest)) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "The loaded primary image no longer matches the project's pinned artifact identity",
                        "Restore the pinned primary artifact bytes before building the Program Semantic Model.");
                    source_manifest_span.fail(error, "validate_primary_artifact_identity");
                    psm_span.fail(error, "capture_source_manifest");
                    return std::unexpected(error);
                }
                primary_artifact.byte_size = source_byte_count;
                primary_artifact.sha256 = source_digest;

                // The runtime's current PE inventory contains the primary image only. Mark it partial so the PSM
                // can map primary-image evidence without claiming that imported or dynamically loaded modules are
                // known to be absent.
                core::contracts::PeLoadResult primary_module_facts;
                primary_module_facts.artifact = primary_artifact;
                primary_module_facts.architecture = *source_architecture;
                primary_module_facts.details.machine =
                    std::string{pe::machine_name(parsed_image.coff_header().machine)};
                primary_module_facts.details.image_base = parsed_image.optional_header().image_base;
                primary_module_facts.details.image_size = parsed_image.image_size();
                const auto captured_manifest =
                    program_analysis::capture_primary_pe_source_manifest(
                        primary_module_facts, "primary:" + primary_artifact.id.value(),
                        core::Address{source_architecture->code_space, primary_module_facts.details.image_base});
                if (!captured_manifest) {
                    source_manifest_span.fail(captured_manifest.error(), "build_primary_pe_manifest");
                    psm_span.fail(captured_manifest.error(), "capture_source_manifest");
                    return std::unexpected(captured_manifest.error());
                }
                source_manifest = *captured_manifest;
                source_manifest_span.attribute("recode.program_analysis.source_manifest.capture",
                                               "primary_pe_partial_inventory");
                source_manifest_span.attribute("recode.program_analysis.source_manifest.module_count",
                                               static_cast<std::int64_t>(source_manifest.modules.size()));
                source_manifest_span.attribute("recode.program_analysis.source_manifest.inventory_complete",
                                               source_manifest.module_mapping_is_complete);
                source_manifest_span.attribute("recode.program_analysis.source_manifest.image_set_identity_available",
                                               source_manifest.image_set_content_id.has_value());
                source_manifest_span.attribute("recode.program_analysis.source_manifest.architecture_available",
                                               source_manifest.target_architecture_identity.has_value());
                source_manifest_span.result("captured_partial_primary_pe");
                telemetry::log(
                    telemetry::Severity::info, "program_analysis",
                    "Captured a content-qualified primary PE mapping for the Program Semantic Model",
                    std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                               telemetry::Field{"recode.program_analysis.source_manifest.module_count",
                                                static_cast<std::int64_t>(source_manifest.modules.size())},
                               telemetry::Field{"recode.program_analysis.source_manifest.inventory_complete", false},
                               telemetry::Field{"recode.program_analysis.source_manifest.image_set_identity_available",
                                                source_manifest.image_set_content_id.has_value()}});
            } else {
                if (source_architecture && !source_architecture->language_id.empty())
                    source_manifest.target_architecture_identity = source_architecture->language_id;
                source_manifest_span.attribute("recode.program_analysis.source_manifest.capture",
                                               source_architecture ? "architecture_only" : "unavailable");
                source_manifest_span.attribute("recode.program_analysis.source_manifest.module_count",
                                               static_cast<std::int64_t>(0));
                source_manifest_span.attribute("recode.program_analysis.source_manifest.inventory_complete", false);
                source_manifest_span.attribute("recode.program_analysis.source_manifest.image_set_identity_available",
                                               false);
                source_manifest_span.attribute("recode.program_analysis.source_manifest.architecture_available",
                                               source_manifest.target_architecture_identity.has_value());
                source_manifest_span.result(source_architecture ? "captured_architecture_only" : "unavailable");
            }
            const auto before_snapshot_publication =
                [&](const recode::core::contracts::ProgramSemanticModel& model) -> core::Result<void> {
                process_memory_sampler.set_stage(program_analysis::ProcessPsmMemoryStage::query_index);
                telemetry::Span index_span{"program_analysis.task.materialize_psm_query_index",
                                           telemetry::current_operation_id(), telemetry::SpanKind::internal,
                                           "program_analysis"};
                const auto psm_id_material = generation_id + ":" + model.model_id + ":psm-query-index-v6";
                const auto psm_generation_id = "psm-" + core::sha256_digest_hex(psm_id_material);
                if (psm_build_should_cancel()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::cancelled,
                        "PSM query-index materialization was cancelled by task stop or memory admission");
                    index_span.fail(error, "cancel_before_index_materialization");
                    return std::unexpected(error);
                }
                const auto begun = program_analysis_catalog_->begin_psm_query_index(
                    psm_generation_id, generation_id, state.project_revision, model.model_id, fence, task.lease_owner);
                if (!begun) {
                    index_span.fail(begun.error(), "begin_index_generation");
                    return std::unexpected(begun.error());
                }
                if (*begun) {
                    index_span.attribute("recode.program_analysis.psm_query_index.reused", true);
                    index_span.result("reused");
                    return {};
                }

                const auto function_key_for_index = [&](std::uint32_t function_index)
                    -> core::Result<std::string> {
                    if (function_index >= model.functions.size())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "PSM object-group membership references an absent function manifest"));
                    return project_session_detail::program_function_key(model.functions[function_index].function);
                };
                // Store function keys once per generation; field rows keep only compact dense function ordinals.
                constexpr std::size_t function_identity_batch_size{128U};
                std::vector<program_analysis::PsmFunctionIdentityIndexRow> function_identity_batch;
                function_identity_batch.reserve(function_identity_batch_size);
                const auto flush_function_identities = [&]() -> core::Result<void> {
                    if (function_identity_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_function_identity_page(
                        psm_generation_id, fence, task.lease_owner, function_identity_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    function_identity_batch.clear();
                    return {};
                };
                for (std::size_t function_index{}; function_index < model.functions.size(); ++function_index) {
                    if ((function_index & 0xffU) == 0U && psm_build_should_cancel())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::cancelled,
                            "PSM function-identity index materialization was cancelled by task stop "
                            "or memory admission"));
                    const auto function_key = function_key_for_index(static_cast<std::uint32_t>(function_index));
                    if (!function_key)
                        return std::unexpected(function_key.error());
                    function_identity_batch.push_back(program_analysis::PsmFunctionIdentityIndexRow{
                        static_cast<std::uint32_t>(function_index), *function_key});
                    if (function_identity_batch.size() == function_identity_batch_size) {
                        if (const auto flushed = flush_function_identities(); !flushed)
                            return std::unexpected(flushed.error());
                    }
                }
                if (const auto flushed = flush_function_identities(); !flushed)
                    return std::unexpected(flushed.error());
                constexpr std::size_t index_batch_size{128U};
                std::vector<program_analysis::PsmNodeViewIndexRow> node_view_batch;
                node_view_batch.reserve(index_batch_size);
                std::uint64_t node_view_count{};
                const auto flush_node_views = [&]() -> core::Result<void> {
                    if (node_view_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_node_view_index_page(
                        psm_generation_id, fence, task.lease_owner, node_view_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    if (*written > std::numeric_limits<std::uint64_t>::max() - node_view_count)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "PSM unique node-view posting count exceeds its durable format"));
                    node_view_count += *written;
                    node_view_batch.clear();
                    return {};
                };
                const auto node_view_kind_name = [](core::contracts::SemanticNodeKind kind) -> std::string_view {
                    using Kind = core::contracts::SemanticNodeKind;
                    switch (kind) {
                    case Kind::value: return "value";
                    case Kind::operation: return "operation";
                    case Kind::global_memory: return "global_memory";
                    case Kind::implicit_entry_port: return "implicit_entry_port";
                    }
                    return "unknown";
                };
                std::vector<program_analysis::PsmFunctionGroupIndexRow> group_batch;
                group_batch.reserve(index_batch_size);
                const auto flush_groups = [&]() -> core::Result<void> {
                    if (group_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_group_index_page(
                        psm_generation_id, fence, task.lease_owner, group_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    group_batch.clear();
                    return {};
                };
                for (std::size_t group_index{}; group_index < model.object_groups.size(); ++group_index) {
                    if ((group_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                            "PSM query-index materialization was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_group_projection");
                        return std::unexpected(error);
                    }
                    const auto group = model.object_groups.view(group_index);
                    const auto make_row = [&](std::string function_key, std::uint32_t root_count) {
                        return program_analysis::PsmFunctionGroupIndexRow{
                            std::move(function_key), group.id, root_count,
                            static_cast<std::uint32_t>(group.root_occurrences.size()),
                            static_cast<std::uint32_t>(group.field_indexes.size()),
                            static_cast<std::uint32_t>(group.related_object_groups.size()), group.incomplete,
                            group.stack_activation_ambiguous, group.observed_layout_shape, group.abstract_region};
                    };
                    std::map<std::string, std::uint32_t, std::less<>> roots_by_function;
                    std::uint64_t node_view_cancellation_poll_count{};
                    const auto add_node_view = [&](std::uint32_t occurrence_index,
                                                   std::string_view occurrence_role) -> core::Result<void> {
                        if ((node_view_cancellation_poll_count++ & 0xffU) == 0U &&
                            psm_build_should_cancel())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::cancelled,
                                "PSM node-view projection was cancelled by task stop or memory admission"));
                        if (occurrence_index >= model.occurrences.size())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "PSM object-group " + std::string{occurrence_role} +
                                    " references an absent occurrence"));
                        const auto node = model.occurrences[occurrence_index];
                        auto function_key = function_key_for_index(node.function_index);
                        if (!function_key)
                            return std::unexpected(function_key.error());
                        const auto kind_name = node_view_kind_name(node.kind);
                        if (kind_name == "unknown")
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "PSM object-group occurrence has an unsupported node kind"));
                        roots_by_function.try_emplace(*function_key, 0U);
                        node_view_batch.push_back({*function_key, std::string{kind_name}, node.local_id, group.id});
                        if (node_view_batch.size() == index_batch_size) {
                            if (const auto flushed = flush_node_views(); !flushed)
                                return std::unexpected(flushed.error());
                        }
                        return {};
                    };
                    for (const auto occurrence_index : group.root_occurrences) {
                        if ((node_view_cancellation_poll_count++ & 0xffU) == 0U &&
                            psm_build_should_cancel()) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::cancelled,
                                "PSM node-view root projection was cancelled by task stop or memory admission");
                            index_span.fail(error, "cancel_during_node_view_root_projection");
                            return std::unexpected(error);
                        }
                        if (occurrence_index >= model.occurrences.size()) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "PSM object-group root references an absent occurrence");
                            index_span.fail(error, "validate_group_root_occurrence");
                            return std::unexpected(error);
                        }
                        const auto node = model.occurrences[occurrence_index];
                        auto function_key = function_key_for_index(node.function_index);
                        if (!function_key) {
                            index_span.fail(function_key.error(), "resolve_group_root_function");
                            return std::unexpected(function_key.error());
                        }
                        auto& root_count = roots_by_function[*function_key];
                        if (root_count == std::numeric_limits<std::uint32_t>::max()) {
                            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                 "PSM per-function root count exceeds the index format");
                            index_span.fail(error, "bound_group_root_count");
                            return std::unexpected(error);
                        }
                        ++root_count;
                        if (const auto indexed = add_node_view(occurrence_index, "root"); !indexed) {
                            index_span.fail(indexed.error(), "index_group_root_view");
                            return std::unexpected(indexed.error());
                        }
                    }
                    // A field access node is also a useful object-view entry point even when it is not itself a
                    // candidate root. Index the access operation and its logical contents separately; the
                    // composite DFG identity keeps operation and value IDs from colliding.
                    std::size_t group_field_ordinal{};
                    for (const auto field_index : group.field_indexes) {
                        if ((group_field_ordinal++ & 0xffU) == 0U && psm_build_should_cancel()) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::cancelled,
                                "PSM node-view projection was cancelled by task stop or memory admission");
                            index_span.fail(error, "cancel_during_node_view_field_projection");
                            return std::unexpected(error);
                        }
                        if (field_index >= model.fields.size()) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "PSM object-group field list references an absent observation");
                            index_span.fail(error, "validate_group_field_occurrence");
                            return std::unexpected(error);
                        }
                        const auto field = model.fields.view(field_index);
                        if (field.owner_group != group.id) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "PSM object-group field list contains an observation owned by another group");
                            index_span.fail(error, "validate_group_field_owner");
                            return std::unexpected(error);
                        }
                        if (const auto indexed = add_node_view(field.operation_occurrence, "field operation");
                            !indexed) {
                            index_span.fail(indexed.error(), "index_group_field_operation_view");
                            return std::unexpected(indexed.error());
                        }
                        if (field.content_occurrence) {
                            if (const auto indexed = add_node_view(*field.content_occurrence, "field content");
                                !indexed) {
                                index_span.fail(indexed.error(), "index_group_field_content_view");
                                return std::unexpected(indexed.error());
                            }
                        }
                    }
                    if (roots_by_function.empty()) {
                        group_batch.push_back(make_row({}, 0U));
                        if (group_batch.size() == index_batch_size) {
                            if (const auto flushed = flush_groups(); !flushed) {
                                index_span.fail(flushed.error(), "write_unrooted_group_page");
                                return std::unexpected(flushed.error());
                            }
                        }
                    } else {
                        std::uint64_t group_membership_poll_count{};
                        for (const auto& [function_key, root_count] : roots_by_function) {
                            if ((group_membership_poll_count++ & 0xffU) == 0U &&
                                psm_build_should_cancel()) {
                                const auto error = core::Error::make(
                                    core::DiagnosticCode::cancelled,
                                    "PSM group-membership projection was cancelled by task stop or memory admission");
                                index_span.fail(error, "cancel_during_group_membership_projection");
                                return std::unexpected(error);
                            }
                            group_batch.push_back(make_row(function_key, root_count));
                            if (group_batch.size() == index_batch_size) {
                                if (const auto flushed = flush_groups(); !flushed) {
                                    index_span.fail(flushed.error(), "write_group_membership_page");
                                    return std::unexpected(flushed.error());
                                }
                            }
                        }
                    }
                }
                if (const auto flushed = flush_groups(); !flushed) {
                    index_span.fail(flushed.error(), "flush_group_memberships");
                    return std::unexpected(flushed.error());
                }
                if (const auto flushed = flush_node_views(); !flushed) {
                    index_span.fail(flushed.error(), "flush_node_view_pages");
                    return std::unexpected(flushed.error());
                }

                std::vector<program_analysis::PsmGroupRelationIndexRow> relation_batch;
                relation_batch.reserve(index_batch_size);
                std::uint64_t relation_count{};
                const auto flush_relations = [&]() -> core::Result<void> {
                    if (relation_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_group_relation_index_page(
                        psm_generation_id, fence, task.lease_owner, relation_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    relation_batch.clear();
                    return {};
                };
                for (std::size_t group_index{}; group_index < model.object_groups.size(); ++group_index) {
                    if ((group_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                            "PSM relation-index materialization was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_group_relations");
                        return std::unexpected(error);
                    }
                    const auto group = model.object_groups.view(group_index);
                    std::vector<std::uint32_t> related_groups{
                        group.related_object_groups.begin(), group.related_object_groups.end()};
                    std::ranges::sort(related_groups);
                    related_groups.erase(std::unique(related_groups.begin(), related_groups.end()),
                                         related_groups.end());
                    for (const auto related_group_id : related_groups) {
                        if (related_group_id >= model.object_groups.size() || related_group_id == group.id) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "PSM object-group relationship references an absent or identical group");
                            index_span.fail(error, "validate_related_object_group");
                            return std::unexpected(error);
                        }
                        if (relation_count == std::numeric_limits<std::uint64_t>::max()) {
                            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                                 "PSM relation count exceeds its durable index format");
                            index_span.fail(error, "bound_group_relation_count");
                            return std::unexpected(error);
                        }
                        ++relation_count;
                        relation_batch.push_back({group.id, related_group_id});
                        if (relation_batch.size() == index_batch_size) {
                            if (const auto flushed = flush_relations(); !flushed) {
                                index_span.fail(flushed.error(), "write_group_relation_page");
                                return std::unexpected(flushed.error());
                            }
                        }
                    }
                }
                if (const auto flushed = flush_relations(); !flushed) {
                    index_span.fail(flushed.error(), "flush_group_relations");
                    return std::unexpected(flushed.error());
                }

                using Json = nlohmann::json;
                // JavaScript numbers are exact only through 2^53-1; keep larger Low-P-code identities as decimal text.
                const auto local_id_json = [](std::uint64_t local_id) -> Json {
                    constexpr std::uint64_t max_exact_json_integer{9'007'199'254'740'991ULL};
                    // Parentheses select nlohmann::json's scalar constructor; braces would create a one-item array.
                    return local_id <= max_exact_json_integer ? Json(local_id) : Json{std::to_string(local_id)};
                };
                const auto evidence_name = [](core::contracts::SemanticEvidenceStrength strength) {
                    switch (strength) {
                    case core::contracts::SemanticEvidenceStrength::must: return "must";
                    case core::contracts::SemanticEvidenceStrength::may: return "may";
                    case core::contracts::SemanticEvidenceStrength::hypothesis: return "hypothesis";
                    case core::contracts::SemanticEvidenceStrength::unknown: return "unknown";
                    }
                    return "unknown";
                };
                const auto predicate_name = [](core::contracts::GlobalDfgPredicateOperator predicate) {
                    using Predicate = core::contracts::GlobalDfgPredicateOperator;
                    switch (predicate) {
                    case Predicate::equal: return "equal";
                    case Predicate::not_equal: return "not_equal";
                    case Predicate::signed_less: return "signed_less";
                    case Predicate::signed_less_equal: return "signed_less_equal";
                    case Predicate::signed_greater: return "signed_greater";
                    case Predicate::signed_greater_equal: return "signed_greater_equal";
                    case Predicate::unsigned_less: return "unsigned_less";
                    case Predicate::unsigned_less_equal: return "unsigned_less_equal";
                    case Predicate::unsigned_greater: return "unsigned_greater";
                    case Predicate::unsigned_greater_equal: return "unsigned_greater_equal";
                    case Predicate::nonzero: return "nonzero";
                    case Predicate::zero: return "zero";
                    }
                    return "unknown";
                };
                const auto node_kind_name = [](core::contracts::SemanticNodeKind kind) {
                    switch (kind) {
                    case core::contracts::SemanticNodeKind::value: return "value";
                    case core::contracts::SemanticNodeKind::operation: return "operation";
                    case core::contracts::SemanticNodeKind::global_memory: return "global_memory";
                    case core::contracts::SemanticNodeKind::implicit_entry_port: return "implicit_entry_port";
                    }
                    return "unknown";
                };
                const auto occurrence_reference = [&](std::uint32_t occurrence_index) -> core::Result<Json> {
                    if (occurrence_index >= model.occurrences.size())
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "PSM context predicate references an absent value occurrence"));
                    const auto occurrence = model.occurrences[occurrence_index];
                    auto function_key = function_key_for_index(occurrence.function_index);
                    if (!function_key)
                        return std::unexpected(function_key.error());
                    return Json{{"functionKey", *function_key}, {"nodeKind", node_kind_name(occurrence.kind)},
                                {"localId", local_id_json(occurrence.local_id)},
                                {"stableAnchor", occurrence.stable_anchor}};
                };
                const auto predicate_json = [&](const core::contracts::SemanticGuardPredicate& predicate)
                    -> core::Result<Json> {
                    auto left = occurrence_reference(predicate.left_occurrence);
                    auto branch = occurrence_reference(predicate.branch_condition_occurrence);
                    if (!left || !branch)
                        return std::unexpected(!left ? left.error() : branch.error());
                    Json right = nullptr;
                    if (predicate.right_occurrence) {
                        auto resolved = occurrence_reference(*predicate.right_occurrence);
                        if (!resolved)
                            return std::unexpected(resolved.error());
                        right = std::move(*resolved);
                    }
                    Json comparison = nullptr;
                    if (predicate.comparison_operation_occurrence) {
                        auto resolved = occurrence_reference(*predicate.comparison_operation_occurrence);
                        if (!resolved)
                            return std::unexpected(resolved.error());
                        comparison = std::move(*resolved);
                    }
                    return Json{{"left", std::move(*left)}, {"right", std::move(right)},
                        {"branchCondition", std::move(*branch)}, {"comparisonOperation", std::move(comparison)},
                        {"alternativeGroup", predicate.alternative_group}, {"controllingEdge", predicate.controlling_edge},
                        {"operator", predicate_name(predicate.predicate)}, {"evidence", evidence_name(predicate.strength)},
                        {"leftWidthBits", predicate.left_width_bits}, {"rightWidthBits", predicate.right_width_bits},
                        {"leftMask", predicate.left_operand_mask
                             ? Json{std::to_string(*predicate.left_operand_mask)} : Json{nullptr}},
                        {"rightMask", predicate.right_operand_mask
                             ? Json{std::to_string(*predicate.right_operand_mask)} : Json{nullptr}}};
                };
                constexpr std::size_t context_batch_size{128U};
                std::vector<program_analysis::PsmContextIndexRow> context_batch;
                context_batch.reserve(context_batch_size);
                const auto flush_contexts = [&]() -> core::Result<void> {
                    if (context_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_context_index_page(
                        psm_generation_id, fence, task.lease_owner, context_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    context_batch.clear();
                    return {};
                };
                for (std::size_t context_index{}; context_index < model.contexts.size(); ++context_index) {
                    if ((context_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                            "PSM context-index materialization was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_context_projection");
                        return std::unexpected(error);
                    }
                    if (context_index > std::numeric_limits<std::uint32_t>::max()) {
                        const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                             "PSM context IDs exceed the durable index format");
                        index_span.fail(error, "bound_context_id");
                        return std::unexpected(error);
                    }
                    const auto context = model.contexts.view(context_index);
                    Json context_json{{"contextId", context.id}, {"predicate", context.predicate},
                        {"evidence", evidence_name(context.strength)}, {"functionKey", nullptr}, {"subject", nullptr},
                        {"alternativeContexts", context.alternative_contexts},
                        {"conjunctiveContexts", context.conjunctive_contexts},
                        {"typedPredicates", Json::array()}, {"guardAlternatives", Json::array()}};
                    if (context.function_index != std::numeric_limits<std::uint32_t>::max()) {
                        auto function_key = function_key_for_index(context.function_index);
                        if (!function_key) {
                            index_span.fail(function_key.error(), "resolve_context_function");
                            return std::unexpected(function_key.error());
                        }
                        context_json["functionKey"] = *function_key;
                    }
                    if (context.subject_occurrence) {
                        auto subject = occurrence_reference(*context.subject_occurrence);
                        if (!subject) {
                            index_span.fail(subject.error(), "resolve_context_subject");
                            return std::unexpected(subject.error());
                        }
                        context_json["subject"] = std::move(*subject);
                    }
                    for (const auto& typed_predicate : context.typed_predicates) {
                        auto encoded = predicate_json(typed_predicate);
                        if (!encoded) {
                            index_span.fail(encoded.error(), "encode_typed_context_predicate");
                            return std::unexpected(encoded.error());
                        }
                        context_json["typedPredicates"].push_back(std::move(*encoded));
                    }
                    try {
                        for (std::size_t alternative_index{}; alternative_index < context.guard_routes.size();
                             ++alternative_index) {
                            const auto alternative = context.guard_alternative(alternative_index);
                            Json predicates = Json::array();
                            for (const auto& guard_predicate : alternative.predicates) {
                                auto encoded = predicate_json(guard_predicate);
                                if (!encoded) {
                                    index_span.fail(encoded.error(), "encode_guard_route_predicate");
                                    return std::unexpected(encoded.error());
                                }
                                predicates.push_back(std::move(*encoded));
                            }
                            context_json["guardAlternatives"].push_back(
                                Json{{"complete", alternative.complete}, {"predicates", std::move(predicates)}});
                        }
                    } catch (const std::exception& exception) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                            std::string{"PSM context guard-route storage is corrupt: "} + exception.what());
                        index_span.fail(error, "read_guard_route");
                        return std::unexpected(error);
                    }
                    context_batch.push_back({context.id, context_json.dump()});
                    if (context_batch.size() == context_batch_size) {
                        if (const auto flushed = flush_contexts(); !flushed) {
                            index_span.fail(flushed.error(), "write_context_index_page");
                            return std::unexpected(flushed.error());
                        }
                    }
                }
                if (const auto flushed = flush_contexts(); !flushed) {
                    index_span.fail(flushed.error(), "flush_context_index");
                    return std::unexpected(flushed.error());
                }

                const auto relation_kind_name = [](core::contracts::SemanticRelationKind kind) {
                    using Kind = core::contracts::SemanticRelationKind;
                    switch (kind) {
                    case Kind::exact_bits: return "exact_bits";
                    case Kind::computed_dependency: return "computed_dependency";
                    case Kind::same_object: return "same_object";
                    case Kind::may_alias: return "may_alias";
                    case Kind::subobject: return "subobject";
                    case Kind::points_to: return "points_to";
                    case Kind::same_type: return "same_type";
                    case Kind::compatible_type: return "compatible_type";
                    case Kind::semantic_tag: return "semantic_tag";
                    case Kind::call_argument: return "call_argument";
                    case Kind::call_return: return "call_return";
                    case Kind::phi_alternative: return "phi_alternative";
                    case Kind::memory_value: return "memory_value";
                    case Kind::address_expression: return "address_expression";
                    case Kind::semantic_quantity: return "semantic_quantity";
                    case Kind::external_callback_capture: return "external_callback_capture";
                    case Kind::external_callback_event: return "external_callback_event";
                    case Kind::type_assignability: return "type_assignability";
                    }
                    return "unknown";
                };
                const auto semantic_transformation_name = [](core::contracts::SemanticTransformationKind kind) {
                    using Kind = core::contracts::SemanticTransformationKind;
                    switch (kind) {
                    case Kind::unspecified: return "unspecified";
                    case Kind::exact_identity: return "exact_identity";
                    case Kind::extraction: return "extraction";
                    case Kind::composition: return "composition";
                    case Kind::inversion: return "inversion";
                    case Kind::sign_extension: return "sign_extension";
                    case Kind::zero_extension: return "zero_extension";
                    case Kind::constant_fill: return "constant_fill";
                    case Kind::mask: return "mask";
                    case Kind::computed: return "computed";
                    case Kind::memory_load: return "memory_load";
                    case Kind::memory_store: return "memory_store";
                    case Kind::call_argument: return "call_argument";
                    case Kind::call_return: return "call_return";
                    case Kind::phi_alternative: return "phi_alternative";
                    case Kind::address_calculation: return "address_calculation";
                    case Kind::unresolved: return "unresolved";
                    }
                    return "unknown";
                };
                constexpr std::size_t semantic_relation_batch_size{16U};
                std::vector<program_analysis::PsmSemanticRelationIndexRow> semantic_relation_batch;
                semantic_relation_batch.reserve(semantic_relation_batch_size);
                constexpr std::size_t semantic_proof_batch_size{64U};
                std::vector<program_analysis::PsmSemanticProofIndexRow> semantic_proof_batch;
                semantic_proof_batch.reserve(semantic_proof_batch_size);
                std::uint64_t semantic_relation_count{};
                std::uint64_t semantic_relation_proof_count{};
                const auto flush_semantic_relations = [&]() -> core::Result<void> {
                    if (semantic_relation_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_semantic_relation_index_page(
                        psm_generation_id, fence, task.lease_owner, semantic_relation_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    semantic_relation_batch.clear();
                    return {};
                };
                const auto flush_semantic_proofs = [&]() -> core::Result<void> {
                    if (semantic_proof_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_semantic_proof_index_page(
                        psm_generation_id, fence, task.lease_owner, semantic_proof_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    semantic_proof_batch.clear();
                    return {};
                };
                if (model.relations.size() > std::numeric_limits<std::uint32_t>::max()) {
                    const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                        "PSM semantic relation identities exceed the durable relation-index format");
                    index_span.fail(error, "bound_semantic_relation_index");
                    return std::unexpected(error);
                }
                for (std::size_t relation_index{}; relation_index < model.relations.size(); ++relation_index) {
                    if ((relation_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                            "PSM semantic-relation projection was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_semantic_relation_projection");
                        return std::unexpected(error);
                    }
                    core::contracts::SemanticRelationFactView relation;
                    try {
                        relation = model.relations.view(relation_index);
                    } catch (const std::exception& exception) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                            std::string{"PSM relation table is corrupt: "} + exception.what());
                        index_span.fail(error, "read_semantic_relation_fact");
                        return std::unexpected(error);
                    }
                    auto source_reference = occurrence_reference(relation.source_occurrence);
                    auto destination_reference = occurrence_reference(relation.destination_occurrence);
                    if (!source_reference || !destination_reference) {
                        const auto error = !source_reference ? source_reference.error() : destination_reference.error();
                        index_span.fail(error, "resolve_semantic_relation_endpoint");
                        return std::unexpected(error);
                    }
                    const auto source_occurrence = model.occurrences[relation.source_occurrence];
                    const auto destination_occurrence = model.occurrences[relation.destination_occurrence];
                    auto source_function_key = function_key_for_index(source_occurrence.function_index);
                    auto destination_function_key = function_key_for_index(destination_occurrence.function_index);
                    if (!source_function_key || !destination_function_key) {
                        const auto error = !source_function_key ? source_function_key.error()
                                                                : destination_function_key.error();
                        index_span.fail(error, "resolve_semantic_relation_function");
                        return std::unexpected(error);
                    }
                    Json source_bits = nullptr;
                    if (relation.source_bits)
                        source_bits = Json{{"beginBit", relation.source_bits->begin_bit},
                                           {"endBit", relation.source_bits->end_bit}};
                    Json destination_bits = nullptr;
                    if (relation.destination_bits)
                        destination_bits = Json{{"beginBit", relation.destination_bits->begin_bit},
                                               {"endBit", relation.destination_bits->end_bit}};
                    Json boundary = nullptr;
                    if (relation.boundary_occurrence) {
                        auto resolved = occurrence_reference(*relation.boundary_occurrence);
                        if (!resolved) {
                            index_span.fail(resolved.error(), "resolve_semantic_relation_boundary");
                            return std::unexpected(resolved.error());
                        }
                        boundary = std::move(*resolved);
                    }
                    std::uint64_t proof_index{};
                    std::uint64_t proof_cancellation_poll_count{};
                    const auto append_semantic_proof = [&](Json proof) -> core::Result<void> {
                        if ((proof_cancellation_poll_count++ & 0xffU) == 0U &&
                            psm_build_should_cancel())
                            return std::unexpected(core::Error::make(
                                core::DiagnosticCode::cancelled,
                                "PSM semantic-proof projection was cancelled by task stop or memory admission"));
                        if (proof_index > std::numeric_limits<std::uint32_t>::max() ||
                            semantic_relation_proof_count >= static_cast<std::uint64_t>(
                                std::numeric_limits<std::int64_t>::max()))
                            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                "PSM semantic proof identities exceed the durable proof-index format"));
                        auto proof_json = proof.dump();
                        if (proof_json.size() > program_analysis::maximum_psm_semantic_proof_payload_bytes)
                            return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                "A PSM semantic proof item exceeds the bounded proof-page contract"));
                        semantic_proof_batch.push_back({static_cast<std::uint32_t>(relation_index),
                            static_cast<std::uint32_t>(proof_index++), std::move(proof_json)});
                        ++semantic_relation_proof_count;
                        if (semantic_proof_batch.size() == semantic_proof_batch_size)
                            return flush_semantic_proofs();
                        return {};
                    };
                    for (const auto occurrence_index : relation.support_occurrences) {
                        auto resolved = occurrence_reference(occurrence_index);
                        if (!resolved) {
                            index_span.fail(resolved.error(), "resolve_semantic_relation_support");
                            return std::unexpected(resolved.error());
                        }
                        if (auto appended = append_semantic_proof(Json{{"kind", "support_occurrence"},
                                {"occurrence", std::move(*resolved)}}); !appended) {
                            index_span.fail(appended.error(), "write_semantic_relation_support_proof");
                            return std::unexpected(appended.error());
                        }
                    }
                    for (std::size_t bundle_index{}; bundle_index < relation.support_bundle_rows.size(); ++bundle_index) {
                        const auto& bundle = relation.support_bundle_rows[bundle_index];
                        if (auto appended = append_semantic_proof(Json{{"kind", "bundle"},
                                {"bundleIndex", bundle_index}, {"ruleId", static_cast<std::uint32_t>(bundle.rule_id)},
                                {"ruleVersion", bundle.rule_version}, {"premiseComposition",
                                    static_cast<std::uint32_t>(bundle.premise_composition)}}); !appended) {
                            index_span.fail(appended.error(), "write_semantic_relation_bundle_proof");
                            return std::unexpected(appended.error());
                        }
                        std::uint32_t ordinal{};
                        for (const auto occurrence_index : relation.support_bundle(bundle_index)) {
                            auto resolved = occurrence_reference(occurrence_index);
                            if (!resolved) {
                                index_span.fail(resolved.error(), "resolve_semantic_relation_bundle_provenance");
                                return std::unexpected(resolved.error());
                            }
                            if (auto appended = append_semantic_proof(Json{{"kind", "bundle_provenance"},
                                    {"bundleIndex", bundle_index}, {"ordinal", ordinal++},
                                    {"occurrence", std::move(*resolved)}}); !appended) {
                                index_span.fail(appended.error(), "write_semantic_relation_bundle_provenance");
                                return std::unexpected(appended.error());
                            }
                        }
                        ordinal = 0U;
                        for (const auto occurrence_index : relation.support_bundle_premises(bundle_index)) {
                            auto resolved = occurrence_reference(occurrence_index);
                            if (!resolved) {
                                index_span.fail(resolved.error(), "resolve_semantic_relation_bundle_premise");
                                return std::unexpected(resolved.error());
                            }
                            if (auto appended = append_semantic_proof(Json{{"kind", "bundle_premise"},
                                    {"bundleIndex", bundle_index}, {"ordinal", ordinal++},
                                    {"occurrence", std::move(*resolved)}}); !appended) {
                                index_span.fail(appended.error(), "write_semantic_relation_bundle_premise");
                                return std::unexpected(appended.error());
                            }
                        }
                    }
                    Json payload{{"relationIndex", relation_index},
                        {"kind", relation_kind_name(relation.kind)},
                        {"kindId", static_cast<std::uint32_t>(relation.kind)},
                        {"source", std::move(*source_reference)},
                        {"destination", std::move(*destination_reference)},
                        {"sourceBits", std::move(source_bits)},
                        {"destinationBits", std::move(destination_bits)},
                        {"boundary", std::move(boundary)},
                        {"contextId", relation.context_id == std::numeric_limits<std::uint32_t>::max()
                            ? Json{nullptr} : Json{relation.context_id}},
                        {"proofItemCount", proof_index},
                        {"supportOccurrenceCount", relation.support_occurrences.size()},
                        {"supportBundleCount", relation.support_bundle_rows.size()},
                        {"supportBundlesComplete", relation.support_bundles_complete},
                        {"certainty", evidence_name(relation.strength)},
                        {"guard", relation.guard},
                        {"transformation", semantic_transformation_name(relation.transformation)},
                        {"transformationId", static_cast<std::uint32_t>(relation.transformation)},
                        {"byteDisplacement", relation.byte_displacement
                            ? Json{*relation.byte_displacement} : Json{nullptr}},
                        {"environmentContractId", relation.environment_contract_id}};
                    auto payload_json = payload.dump();
                    if (payload_json.size() > program_analysis::maximum_psm_semantic_relation_payload_bytes) {
                        const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                            "A PSM semantic relation summary exceeds the bounded query-index row size");
                        index_span.fail(error, "bound_semantic_relation_summary");
                        return std::unexpected(error);
                    }
                    semantic_relation_batch.push_back({static_cast<std::uint32_t>(relation_index),
                        std::move(*source_function_key), node_kind_name(source_occurrence.kind),
                        source_occurrence.local_id, std::move(*destination_function_key),
                        node_kind_name(destination_occurrence.kind), destination_occurrence.local_id,
                        static_cast<std::uint8_t>(relation.kind), std::move(payload_json)});
                    ++semantic_relation_count;
                    if (semantic_relation_batch.size() == semantic_relation_batch_size) {
                        if (const auto flushed = flush_semantic_relations(); !flushed) {
                            index_span.fail(flushed.error(), "write_semantic_relation_page");
                            return std::unexpected(flushed.error());
                        }
                    }
                }
                if (const auto flushed = flush_semantic_relations(); !flushed) {
                    index_span.fail(flushed.error(), "flush_semantic_relation_pages");
                    return std::unexpected(flushed.error());
                }
                if (const auto flushed = flush_semantic_proofs(); !flushed) {
                    index_span.fail(flushed.error(), "flush_semantic_proof_pages");
                    return std::unexpected(flushed.error());
                }
                index_span.attribute("recode.program_analysis.psm_query_index.semantic_relation_count",
                                     static_cast<std::int64_t>(semantic_relation_count));
                index_span.attribute("recode.program_analysis.psm_query_index.semantic_proof_count",
                                     static_cast<std::int64_t>(semantic_relation_proof_count));

                constexpr std::size_t frontier_batch_size{128U};
                std::vector<program_analysis::PsmFrontierIndexRow> frontier_batch;
                frontier_batch.reserve(frontier_batch_size);
                std::uint64_t frontier_count{};
                const auto flush_frontiers = [&]() -> core::Result<void> {
                    if (frontier_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_frontier_index_page(
                        psm_generation_id, fence, task.lease_owner, frontier_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    frontier_batch.clear();
                    return {};
                };
                if (model.frontiers.size() > std::numeric_limits<std::uint32_t>::max()) {
                    const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                        "PSM frontier count exceeds the durable query-index identity range");
                    index_span.fail(error, "bound_frontier_index");
                    return std::unexpected(error);
                }
                for (std::size_t frontier_index{}; frontier_index < model.frontiers.size(); ++frontier_index) {
                    if ((frontier_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                            "PSM frontier-index materialization was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_frontier_projection");
                        return std::unexpected(error);
                    }
                    core::contracts::SemanticFrontier frontier;
                    try {
                        frontier = model.frontiers.get(frontier_index);
                    } catch (const std::exception& exception) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                            std::string{"PSM frontier table is corrupt: "} + exception.what());
                        index_span.fail(error, "read_frontier_fact");
                        return std::unexpected(error);
                    }
                    if (frontier.reason.empty() || frontier.reason.size() > 1024U ||
                        frontier.explanation.size() > 16U * 1024U ||
                        (frontier.object_group && *frontier.object_group >= model.object_groups.size()) ||
                        (frontier.context_id != std::numeric_limits<std::uint32_t>::max() &&
                         frontier.context_id >= model.contexts.size())) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                            "PSM frontier has invalid text or references an absent group/context");
                        index_span.fail(error, "validate_frontier_fact");
                        return std::unexpected(error);
                    }
                    std::optional<std::string> function_key;
                    Json occurrence = nullptr;
                    if (frontier.occurrence) {
                        auto resolved = occurrence_reference(*frontier.occurrence);
                        if (!resolved) {
                            index_span.fail(resolved.error(), "resolve_frontier_occurrence");
                            return std::unexpected(resolved.error());
                        }
                        occurrence = *resolved;
                        const auto source_occurrence = model.occurrences[*frontier.occurrence];
                        auto owner_function = function_key_for_index(source_occurrence.function_index);
                        if (!owner_function) {
                            index_span.fail(owner_function.error(), "resolve_frontier_function");
                            return std::unexpected(owner_function.error());
                        }
                        function_key = std::move(*owner_function);
                    }
                    Json bit_range = nullptr;
                    if (frontier.bit_range)
                        bit_range = Json{{"beginBit", frontier.bit_range->begin_bit},
                                         {"endBit", frontier.bit_range->end_bit}};
                    Json payload{{"frontierIndex", frontier_index}, {"reason", frontier.reason},
                        {"explanation", frontier.explanation}, {"occurrence", std::move(occurrence)},
                        {"objectGroup", frontier.object_group ? Json{*frontier.object_group} : Json{nullptr}},
                        {"contextId", frontier.context_id == std::numeric_limits<std::uint32_t>::max()
                            ? Json{nullptr} : Json{frontier.context_id}}, {"bitRange", std::move(bit_range)}};
                    const auto payload_json = payload.dump();
                    if (payload_json.size() > 64U * 1024U) {
                        const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                            "A PSM frontier description exceeds the bounded query-index row size");
                        index_span.fail(error, "bound_frontier_payload");
                        return std::unexpected(error);
                    }
                    frontier_batch.push_back({static_cast<std::uint32_t>(frontier_index), std::move(function_key),
                        frontier.object_group, frontier.reason, payload_json});
                    ++frontier_count;
                    if (frontier_batch.size() == frontier_batch_size) {
                        if (const auto flushed = flush_frontiers(); !flushed) {
                            index_span.fail(flushed.error(), "write_frontier_index_page");
                            return std::unexpected(flushed.error());
                        }
                    }
                }
                if (const auto flushed = flush_frontiers(); !flushed) {
                    index_span.fail(flushed.error(), "flush_frontier_index");
                    return std::unexpected(flushed.error());
                }

                std::vector<program_analysis::PsmFieldIndexRow> field_batch;
                field_batch.reserve(index_batch_size);
                std::uint64_t field_anchor_count{};
                const auto flush_fields = [&]() -> core::Result<void> {
                    if (field_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_field_index_page(
                        psm_generation_id, fence, task.lease_owner, field_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    field_batch.clear();
                    return {};
                };
                for (std::size_t field_index{}; field_index < model.fields.size(); ++field_index) {
                    if ((field_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                            "PSM field-index materialization was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_field_projection");
                        return std::unexpected(error);
                    }
                    const auto field = model.fields.get(field_index);
                    if (field.operation_occurrence >= model.occurrences.size()) {
                        const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                             "PSM field observation references an absent operation");
                        index_span.fail(error, "validate_field_operation_anchor");
                        return std::unexpected(error);
                    }
                    const auto operation = model.occurrences[field.operation_occurrence];
                    if (operation.kind != core::contracts::SemanticNodeKind::operation ||
                        operation.function_index >= model.functions.size()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::event_corrupt,
                            "PSM field observation operation has an invalid function-local identity");
                        index_span.fail(error, "validate_field_operation_identity");
                        return std::unexpected(error);
                    }
                    const auto mapping_json = [&] {
                        Json mappings = Json::array();
                        for (const auto& mapping : field.bit_mappings)
                            mappings.push_back(Json{{"valueBeginBit", mapping.value_bits.begin_bit},
                                {"valueEndBit", mapping.value_bits.end_bit},
                                {"memoryBeginBit", mapping.memory_bits.begin_bit},
                                {"memoryEndBit", mapping.memory_bits.end_bit}});
                        return mappings.dump();
                    }();
                    const auto terms_json = [&] {
                        Json terms = Json::array();
                        for (const auto& term : field.address_terms)
                            terms.push_back(Json{{"indexOccurrence", term.index_occurrence},
                                                 {"strideBytes", term.stride_bytes}});
                        return terms.dump();
                    }();
                    std::string content_anchor;
                    std::optional<std::uint32_t> content_function_index;
                    std::optional<std::uint8_t> content_node_kind;
                    std::uint64_t content_local_id{};
                    if (field.content_occurrence) {
                        if (*field.content_occurrence >= model.occurrences.size()) {
                            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                                 "PSM field observation references an absent content value");
                            index_span.fail(error, "validate_field_content_anchor");
                            return std::unexpected(error);
                        }
                        const auto& content = model.occurrences[*field.content_occurrence];
                        if (content.function_index >= model.functions.size()) {
                            const auto error = core::Error::make(
                                core::DiagnosticCode::event_corrupt,
                                "PSM field observation content has an invalid function-local identity");
                            index_span.fail(error, "validate_field_content_identity");
                            return std::unexpected(error);
                        }
                        content_anchor = content.stable_anchor;
                        content_function_index = content.function_index;
                        content_node_kind = std::to_underlying(content.kind);
                        content_local_id = content.local_id;
                    }
                    field_batch.push_back(program_analysis::PsmFieldIndexRow{
                        field.owner_group, static_cast<std::uint32_t>(field_index), field.byte_offset,
                        field.access_width_bytes,
                        field.logical_bits ? std::optional<std::uint32_t>{field.logical_bits->begin_bit} : std::nullopt,
                        field.logical_bits ? std::optional<std::uint32_t>{field.logical_bits->end_bit} : std::nullopt,
                        mapping_json, field.array_stride_bytes, terms_json, std::string{operation.stable_anchor},
                        std::move(content_anchor), operation.function_index, operation.local_id,
                        content_function_index, content_node_kind, content_local_id,
                        {}, {},
                        std::string{field.guard},
                        std::to_underlying(field.strength), field.context_id, field.is_write});
                    field_anchor_count += 1U + static_cast<std::uint64_t>(!field_batch.back().content_anchor.empty());
                    if (field_batch.size() == index_batch_size) {
                        if (const auto flushed = flush_fields(); !flushed) {
                            index_span.fail(flushed.error(), "write_field_evidence_page");
                            return std::unexpected(flushed.error());
                        }
                    }
                }
                if (const auto flushed = flush_fields(); !flushed) {
                    index_span.fail(flushed.error(), "flush_field_evidence");
                    return std::unexpected(flushed.error());
                }

                constexpr std::size_t dispatch_batch_size{64U};
                std::vector<program_analysis::PsmDispatchIndexRow> dispatch_batch;
                dispatch_batch.reserve(dispatch_batch_size);
                std::uint64_t dispatch_count{};
                const auto flow_kind_name = [](core::contracts::SemanticIndirectCallFlowKind kind) {
                    using Kind = core::contracts::SemanticIndirectCallFlowKind;
                    switch (kind) {
                    case Kind::ssa_dependency: return "ssa_dependency";
                    case Kind::memory_store_to_load: return "memory_store_to_load";
                    case Kind::target_to_call: return "target_to_call";
                    }
                    return "unknown";
                };
                const auto relocation_kind_name = [](std::optional<core::contracts::GlobalDfgRelocationKind> kind) {
                    using Kind = core::contracts::GlobalDfgRelocationKind;
                    if (!kind)
                        return "none";
                    switch (*kind) {
                    case Kind::absolute: return "absolute";
                    case Kind::relative_to_place: return "relative_to_place";
                    case Kind::image_relative: return "image_relative";
                    case Kind::unknown: return "unknown";
                    }
                    return "unknown";
                };
                const auto machine_read_resolution_name =
                    [](core::contracts::SemanticMachineDataReadResolution resolution) {
                        using Resolution = core::contracts::SemanticMachineDataReadResolution;
                        switch (resolution) {
                        case Resolution::unresolved: return "unresolved";
                        case Resolution::read_only_bytes: return "read_only_bytes";
                        case Resolution::absolute_relocation: return "absolute_relocation";
                        case Resolution::relative_to_place_relocation: return "relative_to_place_relocation";
                        }
                        return "unknown";
                    };
                const auto flush_dispatches = [&]() -> core::Result<void> {
                    if (dispatch_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_dispatch_index_page(
                        psm_generation_id, fence, task.lease_owner, dispatch_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    dispatch_batch.clear();
                    return {};
                };
                if (model.indirect_call_targets.size() > std::numeric_limits<std::uint32_t>::max()) {
                    const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                        "PSM indirect-call fact count exceeds the durable query-index range");
                    index_span.fail(error, "bound_dispatch_index_count");
                    return std::unexpected(error);
                }
                for (std::size_t target_index{}; target_index < model.indirect_call_targets.size(); ++target_index) {
                    if ((target_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                            "PSM dispatch-index materialization was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_dispatch_projection");
                        return std::unexpected(error);
                    }
                    const auto target = model.indirect_call_targets.view(target_index);
                    auto callsite = occurrence_reference(target.call_occurrence);
                    if (!callsite) {
                        index_span.fail(callsite.error(), "resolve_dispatch_callsite");
                        return std::unexpected(callsite.error());
                    }
                    const auto call_occurrence = model.occurrences[target.call_occurrence];
                    auto function_key = function_key_for_index(call_occurrence.function_index);
                    if (!function_key) {
                        index_span.fail(function_key.error(), "resolve_dispatch_function");
                        return std::unexpected(function_key.error());
                    }
                    const auto callsite_anchor = callsite->at("stableAnchor").get<std::string>();
                    Json image_reads = Json::array();
                    for (const auto read_index : target.image_read_indexes) {
                        if (read_index >= model.machine_data_reads.size()) {
                            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                "PSM dispatch fact references an absent machine-data read");
                            index_span.fail(error, "validate_dispatch_image_read");
                            return std::unexpected(error);
                        }
                        const auto read = model.machine_data_reads.view(read_index);
                        auto load = occurrence_reference(read.load_occurrence);
                        if (!load) {
                            index_span.fail(load.error(), "resolve_dispatch_image_load");
                            return std::unexpected(load.error());
                        }
                        image_reads.push_back(Json{{"load", std::move(*load)},
                            {"address", Json{{"space", read.address_space}, {"offset", local_id_json(read.address_offset)}}},
                            {"widthBytes", read.width_bytes}, {"mappedBytes", read.mapped_byte_count},
                            {"readOnly", read.read_only}, {"executable", read.executable},
                            {"relocationKind", relocation_kind_name(read.relocation_kind)},
                            {"resolution", machine_read_resolution_name(read.resolution)},
                            {"imageContentId", read.has_image_content ? Json{read.image_content_id} : Json{nullptr}}});
                    }
                    Json value_flow = Json::array();
                    for (const auto& edge : target.value_flow_edges) {
                        auto source = occurrence_reference(edge.source_occurrence);
                        auto destination = occurrence_reference(edge.destination_occurrence);
                        if (!source || !destination) {
                            const auto error = !source ? source.error() : destination.error();
                            index_span.fail(error, "resolve_dispatch_value_flow_edge");
                            return std::unexpected(error);
                        }
                        value_flow.push_back(Json{{"source", std::move(*source)},
                            {"destination", std::move(*destination)}, {"kind", flow_kind_name(edge.kind)},
                            {"certainty", evidence_name(edge.strength)}});
                    }
                    Json candidate_functions = Json::array();
                    for (const auto function_index : target.candidate_function_indexes) {
                        auto candidate_key = function_key_for_index(function_index);
                        if (!candidate_key) {
                            index_span.fail(candidate_key.error(), "resolve_dispatch_candidate_function");
                            return std::unexpected(candidate_key.error());
                        }
                        const auto candidate_manifest = model.functions.get(function_index);
                        candidate_functions.push_back(Json{{"functionKey", std::move(*candidate_key)},
                            {"entry", Json{{"space", candidate_manifest.function.entry.space.name()},
                                           {"offset", local_id_json(candidate_manifest.function.entry.offset)}}}});
                    }
                    Json candidate_entries = Json::array();
                    for (std::size_t candidate_index{}; candidate_index < target.candidate_entries.size();
                         ++candidate_index) {
                        const auto entry = target.candidate_entry_at(candidate_index);
                        candidate_entries.push_back(Json{{"space", entry.space.name()},
                                                          {"offset", local_id_json(entry.offset)}});
                    }
                    Json payload{{"callsite", std::move(*callsite)}, {"candidateFunctions", std::move(candidate_functions)},
                        {"candidateEntries", std::move(candidate_entries)}, {"imageReads", std::move(image_reads)},
                        {"valueFlow", std::move(value_flow)}, {"residualUnknown", target.residual_unknown},
                        {"expressionResolutionComplete", target.expression_resolution_complete}};
                    const auto payload_json = payload.dump();
                    if (payload_json.size() > 64U * 1024U) {
                        const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                            "One PSM dispatch proof exceeds the bounded SQLite index row size");
                        index_span.fail(error, "bound_dispatch_payload");
                        return std::unexpected(error);
                    }
                    dispatch_batch.push_back({std::move(*function_key), callsite_anchor,
                                              call_occurrence.local_id, payload_json});
                    ++dispatch_count;
                    if (dispatch_batch.size() == dispatch_batch_size) {
                        if (const auto flushed = flush_dispatches(); !flushed) {
                            index_span.fail(flushed.error(), "write_dispatch_index_page");
                            return std::unexpected(flushed.error());
                        }
                    }
                }
                if (const auto flushed = flush_dispatches(); !flushed) {
                    index_span.fail(flushed.error(), "flush_dispatch_index");
                    return std::unexpected(flushed.error());
                }
                std::vector<program_analysis::PsmTagAssignmentIndexRow> tag_assignment_batch;
                tag_assignment_batch.reserve(index_batch_size);
                const auto flush_tag_assignments = [&]() -> core::Result<void> {
                    if (tag_assignment_batch.empty())
                        return {};
                    const auto written = program_analysis_catalog_->write_psm_tag_assignment_index_page(
                        psm_generation_id, fence, task.lease_owner, tag_assignment_batch);
                    if (!written)
                        return std::unexpected(written.error());
                    tag_assignment_batch.clear();
                    return {};
                };
                for (std::size_t assignment_index{}; assignment_index < model.tag_assignments.size();
                     ++assignment_index) {
                    if ((assignment_index & 0xffU) == 0U && psm_build_should_cancel()) {
                        const auto error = core::Error::make(
                            core::DiagnosticCode::cancelled,
                            "PSM tag-index materialization was cancelled by task stop or memory admission");
                        index_span.fail(error, "cancel_during_tag_projection");
                        return std::unexpected(error);
                    }
                    const auto assignment = model.tag_assignments.view(assignment_index);
                    tag_assignment_batch.push_back({static_cast<std::uint64_t>(assignment_index),
                        std::string{assignment.tag}, assignment.semantic_domain, assignment.context_id,
                        static_cast<std::uint8_t>(assignment.strength)});
                    if (tag_assignment_batch.size() == index_batch_size) {
                        if (const auto flushed = flush_tag_assignments(); !flushed) {
                            index_span.fail(flushed.error(), "write_tag_assignment_index_page");
                            return std::unexpected(flushed.error());
                        }
                    }
                }
                if (const auto flushed = flush_tag_assignments(); !flushed) {
                    index_span.fail(flushed.error(), "flush_tag_assignment_index");
                    return std::unexpected(flushed.error());
                }
                if (psm_build_should_cancel()) {
                    const auto error = core::Error::make(
                        core::DiagnosticCode::cancelled,
                        "PSM query index was cancelled before sealing by task stop or memory admission");
                    index_span.fail(error, "cancel_before_query_index_seal");
                    return std::unexpected(error);
                }
                const auto completed = program_analysis_catalog_->complete_psm_query_index(
                    psm_generation_id, fence, task.lease_owner, model.object_groups.size(), model.fields.size(),
                    field_anchor_count, relation_count, model.contexts.size(), frontier_count, dispatch_count,
                    node_view_count, semantic_relation_count, semantic_relation_proof_count,
                    model.tag_assignments.size(), model.functions.size());
                if (!completed) {
                    index_span.fail(completed.error(), "seal_query_index");
                    return std::unexpected(completed.error());
                }
                index_span.attribute("recode.program_analysis.psm_query_index.group_count",
                                     static_cast<std::int64_t>(model.object_groups.size()));
                index_span.attribute("recode.program_analysis.psm_query_index.field_count",
                                     static_cast<std::int64_t>(model.fields.size()));
                index_span.attribute("recode.program_analysis.psm_query_index.node_view_count",
                                     static_cast<std::int64_t>(node_view_count));
                index_span.attribute("recode.program_analysis.psm_query_index.relation_count",
                                     static_cast<std::int64_t>(relation_count));
                index_span.attribute("recode.program_analysis.psm_query_index.semantic_proof_count",
                                     static_cast<std::int64_t>(semantic_relation_proof_count));
                index_span.attribute("recode.program_analysis.psm_query_index.context_count",
                                     static_cast<std::int64_t>(model.contexts.size()));
                index_span.attribute("recode.program_analysis.psm_query_index.dispatch_count",
                                     static_cast<std::int64_t>(dispatch_count));
                index_span.attribute("recode.program_analysis.psm_query_index.semantic_relation_count",
                                     static_cast<std::int64_t>(semantic_relation_count));
                index_span.attribute("recode.program_analysis.psm_query_index.tag_assignment_count",
                                     static_cast<std::int64_t>(model.tag_assignments.size()));
                index_span.result("complete");
                // Snapshot encoding continues after this callback, so attribute that work to the outer build phase.
                process_memory_sampler.set_stage(program_analysis::ProcessPsmMemoryStage::semantic_build_and_snapshot);
                return {};
            };
            process_memory_sampler.set_stage(program_analysis::ProcessPsmMemoryStage::semantic_build_and_snapshot);
            const auto published_snapshot = semantic_service->build_and_publish_snapshot(
                **service, config_.id.value(), snapshot_store, policy, source_manifest, before_snapshot_publication);
            process_memory_sampler.set_stage(program_analysis::ProcessPsmMemoryStage::bundle_publication);
            if (!published_snapshot) {
                if (process_memory_sampler.memory_budget_exceeded()) {
                    if (stop.stop_requested()) {
                        psm_span.fail(published_snapshot.error(), "stop_during_psm_build");
                        return std::unexpected(published_snapshot.error());
                    }
                    const auto deferred = yield_for_memory_headroom("during_psm_build");
                    if (!deferred)
                        return std::unexpected(deferred.error());
                    return *deferred;
                }
                psm_span.fail(published_snapshot.error(), "build_and_store_psm_snapshot");
                telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis", "psm_build_failed",
                                          published_snapshot.error());
                return std::unexpected(published_snapshot.error());
            }
            if (process_memory_sampler.memory_budget_exceeded()) {
                if (stop.stop_requested()) {
                    const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                        "PSM build was stopped before publishing its immutable snapshot");
                    psm_span.fail(error, "stop_before_psm_snapshot_publication");
                    return std::unexpected(error);
                }
                const auto deferred = yield_for_memory_headroom("before_psm_generation_publication");
                if (!deferred)
                    return std::unexpected(deferred.error());
                return *deferred;
            }
            if (projection_->checkpoint().value != state.project_revision) {
                const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                     "Project source changed before PSM snapshot publication");
                psm_span.fail(error, "validate_psm_source_revision");
                return std::unexpected(error);
            }
            // Sample at the last practical point before the catalog swaps the active PSM generation.
            // The periodic sampler is cooperative; this narrows the publication race without claiming
            // allocator-level enforcement or excluding unrelated process allocations.
            process_memory_sampler.sample_now();
            if (process_memory_sampler.memory_budget_exceeded()) {
                if (stop.stop_requested()) {
                    const auto error = core::Error::make(core::DiagnosticCode::cancelled,
                        "PSM build was stopped before its final publication check");
                    psm_span.fail(error, "stop_before_psm_final_publication_check");
                    return std::unexpected(error);
                }
                const auto deferred = yield_for_memory_headroom("before_active_bundle_swap");
                if (!deferred)
                    return std::unexpected(deferred.error());
                return *deferred;
            }
            const auto psm_id_material = generation_id + ":" + published_snapshot->model_id + ":psm-query-index-v6";
            program_analysis::PsmGeneration generation{
                "psm-" + core::sha256_digest_hex(psm_id_material), generation_id, state.project_revision,
                published_snapshot->locator, published_snapshot->model_id, published_snapshot->encoded_byte_count,
                published_snapshot->function_count, published_snapshot->occurrence_count,
                published_snapshot->complete && !active_before->value().partial};
            const auto activated = program_analysis_catalog_->publish_psm_generation(
                generation, fence, task.lease_owner);
            if (!activated) {
                psm_span.fail(activated.error(), "activate_psm_snapshot");
                return std::unexpected(activated.error());
            }
            psm_span.attribute("recode.program_analysis.psm_generation.id", generation.generation_id);
            psm_span.attribute("recode.program_analysis.psm_generation.encoded_bytes",
                               static_cast<std::int64_t>(generation.encoded_byte_count));
            psm_span.attribute("recode.program_analysis.psm_generation.function_count",
                               static_cast<std::int64_t>(generation.function_count));
            psm_span.attribute("recode.program_analysis.psm_generation.occurrence_count",
                               static_cast<std::int64_t>(generation.occurrence_count));
            psm_span.attribute("recode.program_analysis.psm_generation.complete", generation.complete);
            psm_span.result("published");
            span.result("psm_published");
            return task_queue::TaskHandlerResult{"psm_generation_published", false};
        }

        constexpr std::size_t reconciliation_page_size = 128U;
        const auto page = program_analysis_catalog_->staging_dfg_function_page(
            generation_id, fence, task.lease_owner,
            state.membership_cursor ? std::optional<std::string_view>{*state.membership_cursor} : std::nullopt,
            reconciliation_page_size);
        if (!page) {
            span.fail(page.error(), "read_staging_reconciliation_page");
            return std::unexpected(page.error());
        }
        std::string last_key;
        for (const auto& membership : page->functions) {
            if (stop.stop_requested()) {
                auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                               "Program semantic task was stopped during revision reconciliation");
                span.fail(error, "stop_during_graph_reconciliation");
                return std::unexpected(std::move(error));
            }
            if (membership.availability == program_analysis::DfgFunctionAvailability::built) {
                const auto body = global_dfg_body_store_->latest_function_body_record_by_stable_key(
                    membership.function_key);
                if (!body || !body->has_value()) {
                    const auto error = body ? core::Error::make(
                                                 core::DiagnosticCode::resource_unavailable,
                                                 "Staged function has no latest durable Global DFG body")
                                           : body.error();
                    span.fail(error, "resolve_final_function_body");
                    return std::unexpected(error);
                }
                if (body->value().source_body_revision != membership.source_body_revision) {
                    auto error = core::Error::make(
                        core::DiagnosticCode::conflict,
                        "Function source-body revision changed while sealing the DFG generation");
                    span.fail(error, "validate_final_source_body_revision");
                    return std::unexpected(std::move(error));
                }
                if (body->value().body_revision != membership.graph_revision ||
                    body->value().locator != membership.body_locator) {
                    if (const auto refreshed = program_analysis_catalog_->refresh_staging_dfg_function(
                            generation_id, fence, task.lease_owner, membership.function_key,
                            membership.source_body_revision, body->value().locator, body->value().body_revision);
                        !refreshed) {
                        span.fail(refreshed.error(), "refresh_final_function_revision");
                        return std::unexpected(refreshed.error());
                    }
                }
            }
            last_key = membership.function_key;
        }
        if (projection_->checkpoint().value != state.project_revision) {
            auto error = core::Error::make(core::DiagnosticCode::conflict,
                                           "Project source changed before DFG generation publication");
            span.fail(error, "source_epoch_changed_before_publish");
            return std::unexpected(std::move(error));
        }
        if (page->has_more) {
            next.membership_cursor = last_key;
            const auto coverage = program_analysis_catalog_->staging_dfg_coverage(
                generation_id, fence, task.lease_owner);
            if (!coverage) {
                span.fail(coverage.error(), "count_reconciled_membership");
                return std::unexpected(coverage.error());
            }
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner,
                project_session_detail::serialize_program_semantics_build_task(next), coverage->functions_seen, 0U);
            if (!yielded) {
                span.fail(yielded.error(), "yield_graph_revision_reconciliation");
                return std::unexpected(yielded.error());
            }
            span.attribute("recode.program_analysis.dfg_generation.reconciled_page_count",
                           static_cast<std::int64_t>(page->functions.size()));
            span.result("yielded_after_reconciliation_page");
            return task_queue::TaskHandlerResult{"dfg_generation_reconcile", false, true};
        }
        const auto coverage = program_analysis_catalog_->staging_dfg_coverage(
            generation_id, fence, task.lease_owner);
        if (!coverage) {
            span.fail(coverage.error(), "count_final_membership");
            return std::unexpected(coverage.error());
        }
        const auto published = program_analysis_catalog_->publish_dfg_generation(
            generation_id, fence, task.lease_owner, state.project_revision, *coverage);
        if (!published) {
            span.fail(published.error(), "publish_dfg_generation");
            return std::unexpected(published.error());
        }
        span.attribute("recode.program_analysis.dfg_generation.function_count",
                       static_cast<std::int64_t>(coverage->functions_seen));
        span.attribute("recode.program_analysis.dfg_generation.built_count",
                       static_cast<std::int64_t>(coverage->graphs_built));
        span.attribute("recode.program_analysis.dfg_generation.unavailable_count",
                       static_cast<std::int64_t>(coverage->unavailable_functions));
        span.result(published->partial ? "published_partial" : "published");
        if (state.include_psm) {
            next.stage = "restore_dfg_for_psm";
            next.generation_id = generation_id;
            next.cursor.reset();
            next.membership_cursor.reset();
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner,
                project_session_detail::serialize_program_semantics_build_task(next),
                0U, coverage->graphs_built);
            if (!yielded) {
                span.fail(yielded.error(), "yield_for_psm_dfg_restore");
                return std::unexpected(yielded.error());
            }
            return task_queue::TaskHandlerResult{"dfg_generation_published", false, true};
        }
        return task_queue::TaskHandlerResult{"dfg_generation_published", false};
    }

    /// Executes one keyset-bounded cleanup unit and persists both catalog and queue progress for restart recovery.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult> execute_program_analysis_gc_task(
        const task_queue::TaskRecord& task, std::stop_token stop) {
        telemetry::Span span{"program_analysis.task.gc_step", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        span.attribute("recode.program.id", config_.id.value());
        span.attribute("recode.task.id", task.task_id);
        span.attribute("recode.task.run_id", task.active_run_id);
        const auto parsed = project_session_detail::parse_program_analysis_gc_task(task.payload_json);
        if (!parsed || task.task_kind != "reclaim_program_analysis" || !task.persistent || task.task_id <= 0 ||
            task.active_run_id <= 0 || task.attempt_count == 0U || task.lease_owner.empty() ||
            task.parameters_json != R"({"schemaVersion":1,"scope":"retired_analysis_artifacts"})") {
            auto error = core::Error::make(core::DiagnosticCode::unsupported,
                                           "Program-analysis cleanup task claim is invalid");
            span.fail(error, "validate_gc_task_claim");
            return std::unexpected(std::move(error));
        }
        if (!program_analysis_catalog_) {
            auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                           "Program-analysis cleanup catalog is unavailable");
            span.fail(error, "resolve_gc_catalog");
            return std::unexpected(std::move(error));
        }
        if (stop.stop_requested()) {
            auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                           "Program-analysis cleanup stopped before its bounded work unit");
            span.fail(error, "stop_before_gc_batch");
            return std::unexpected(std::move(error));
        }
        auto state = *parsed;
        span.attribute("recode.program_analysis.gc.after_retirement_id",
                       static_cast<std::int64_t>(state.after_retirement_id));
        span.attribute("recode.program_analysis.gc.after_publication_order",
                       static_cast<std::int64_t>(state.after_publication_order));
        span.attribute("recode.program_analysis.gc.snapshot_cursor_present",
                       !state.after_snapshot_locator.empty());
        const auto yield = [&](std::chrono::milliseconds delay, std::string_view result_key)
            -> core::Result<task_queue::TaskHandlerResult> {
            const auto yielded = task_queue_->yield_task(
                task.task_id, task.active_run_id, task.lease_owner,
                project_session_detail::serialize_program_analysis_gc_task(state),
                state.after_retirement_id + state.after_publication_order, 0U, delay);
            if (!yielded)
                return std::unexpected(yielded.error());
            span.attribute("recode.program_analysis.gc.retry_delay_ms", delay.count());
            span.result(result_key);
            return task_queue::TaskHandlerResult{std::string{result_key}, true, true};
        };
        const auto erase_dfg_object = [&](std::string_view object_namespace, std::string_view object_id,
                                          std::uint64_t byte_length) -> core::Result<bool> {
            const storage_objects::ObjectReference reference{
                storage_objects::ObjectId{std::string{object_id}}, std::string{object_namespace}, 1U, byte_length};
            return object_store_->erase_reclaimed_analysis_object(reference);
        };
        const auto record_dfg_step = [&](std::uint64_t retirement_id,
                                         const program_analysis::AnalysisBundleSnapshotGcStep& snapshot_step)
            -> core::Result<task_queue::TaskHandlerResult> {
            if (!snapshot_step.phase_complete) {
                span.attribute("recode.program_analysis.gc.snapshot_state", snapshot_step.state);
                span.attribute("recode.program_analysis.gc.snapshot_fence_pending", true);
                return yield(std::chrono::milliseconds{0}, "snapshot_gc_fenced");
            }
            constexpr std::uint32_t maximum_psm_batches_per_claim = 8U;
            std::optional<program_analysis::AnalysisBundlePsmIndexGcStep> psm_index_step;
            std::uint64_t psm_rows_removed{};
            std::uint32_t psm_batches{};
            for (std::uint32_t batch_index{}; batch_index < maximum_psm_batches_per_claim; ++batch_index) {
                ++psm_batches;
                const auto step = program_analysis_catalog_->reclaim_retired_psm_index_step(retirement_id);
                if (!step) {
                    if (step.error().code == core::DiagnosticCode::conflict ||
                        step.error().code == core::DiagnosticCode::io_failure ||
                        step.error().code == core::DiagnosticCode::resource_unavailable) {
                        span.attribute("recode.program_analysis.gc.deferred_or_retryable", true);
                        telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                                  "psm_index_gc_retry", step.error());
                        return yield(std::chrono::seconds{10}, "psm_index_gc_retry_wait");
                    }
                    span.fail(step.error(), "reclaim_retired_psm_index_step");
                    return std::unexpected(step.error());
                }
                psm_rows_removed += step->rows_removed;
                psm_index_step = *step;
                if (step->phase_complete)
                    break;
            }
            if (!psm_index_step)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "PSM index cleanup batch loop made no progress"));
            span.attribute("recode.program_analysis.gc.psm_index_state", psm_index_step->state);
            span.attribute("recode.program_analysis.gc.psm_index_rows_removed", static_cast<std::int64_t>(psm_rows_removed));
            span.attribute("recode.program_analysis.gc.psm_index_batches", static_cast<std::int64_t>(psm_batches));
            if (!psm_index_step->phase_complete)
                return yield(std::chrono::milliseconds{0}, "psm_index_batch_group_complete");

            const auto dfg_step = program_analysis_catalog_->reclaim_retired_dfg_artifact_step(
                retirement_id, erase_dfg_object);
            if (!dfg_step) {
                if (dfg_step.error().code == core::DiagnosticCode::conflict ||
                    dfg_step.error().code == core::DiagnosticCode::io_failure ||
                    dfg_step.error().code == core::DiagnosticCode::resource_unavailable) {
                    span.attribute("recode.program_analysis.gc.deferred_or_retryable", true);
                    telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                              "dfg_artifact_gc_retry", dfg_step.error());
                    return yield(std::chrono::seconds{10}, "dfg_artifact_gc_retry_wait");
                }
                span.fail(dfg_step.error(), "reclaim_retired_dfg_artifact_step");
                return std::unexpected(dfg_step.error());
            }
            span.attribute("recode.program_analysis.gc.snapshot_state", snapshot_step.state);
            span.attribute("recode.program_analysis.gc.snapshot_removed", snapshot_step.snapshot_removed);
            span.attribute("recode.program_analysis.gc.snapshot_shared", snapshot_step.snapshot_shared);
            span.attribute("recode.program_analysis.gc.dfg_state", dfg_step->state);
            span.attribute("recode.program_analysis.gc.dfg_object_removed", dfg_step->object_removed);
            span.attribute("recode.program_analysis.gc.dfg_object_shared", dfg_step->object_shared);
            if (dfg_step->phase_complete) {
                state.after_retirement_id = retirement_id;
                return yield(std::chrono::milliseconds{0}, "retirement_gc_complete");
            }
            return yield(std::chrono::milliseconds{0}, "dfg_artifact_page_complete");
        };

        // Finish interrupted PSM snapshot phases before selecting new bundles; a journal row is the recovery source.
        const auto pending = program_analysis_catalog_->pending_analysis_bundle_retirements(
            state.after_retirement_id, 1U);
        if (!pending) {
            span.fail(pending.error(), "read_pending_gc_retirement");
            return std::unexpected(pending.error());
        }
        span.attribute("recode.program_analysis.gc.pending_retirement_count",
                       static_cast<std::int64_t>(pending->retirements.size()));
        if (!pending->retirements.empty()) {
            const auto& retirement = pending->retirements.front();
            if (stop.stop_requested()) {
                auto error = core::Error::make(core::DiagnosticCode::cancelled,
                                               "Program-analysis cleanup stopped before snapshot erasure");
                span.fail(error, "stop_before_snapshot_erasure");
                return std::unexpected(std::move(error));
            }
            recode::core::contracts::SemanticSnapshotStoreLimits store_limits;
            store_limits.maximum_snapshot_bytes = 256U * 1024U * 1024U;
            store_limits.maximum_store_bytes = 4ULL * 1024ULL * 1024ULL * 1024ULL;
            recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
                config_.directory / "program-analysis" / "psm-snapshots", store_limits};
            const auto reclaimed = program_analysis_catalog_->reclaim_retired_psm_snapshot(
                retirement.retirement_id,
                [&](std::string_view locator) { return snapshot_store.erase_snapshot(locator); });
            if (!reclaimed) {
                if (reclaimed.error().code == core::DiagnosticCode::conflict ||
                    reclaimed.error().code == core::DiagnosticCode::io_failure ||
                    reclaimed.error().code == core::DiagnosticCode::resource_unavailable) {
                    span.attribute("recode.program_analysis.gc.deferred_or_retryable", true);
                    telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                              "psm_snapshot_gc_retry", reclaimed.error());
                    return yield(std::chrono::seconds{10}, "snapshot_gc_retry_wait");
                }
                span.fail(reclaimed.error(), "reclaim_retired_psm_snapshot");
                return std::unexpected(reclaimed.error());
            }
            return record_dfg_step(retirement.retirement_id, *reclaimed);
        }
        if (pending->has_more && pending->next_retirement_id) {
            state.after_retirement_id = *pending->next_retirement_id;
            return yield(std::chrono::milliseconds{0}, "retirement_scan_page_complete");
        }

        const auto candidates = program_analysis_catalog_->analysis_bundle_gc_candidate_page(
            state.after_publication_order, 2U, 1U);
        if (!candidates) {
            span.fail(candidates.error(), "read_gc_candidates");
            return std::unexpected(candidates.error());
        }
        span.attribute("recode.program_analysis.gc.scanned_bundle_count",
                       static_cast<std::int64_t>(candidates->scanned_bundle_count));
        span.attribute("recode.program_analysis.gc.candidate_count",
                       static_cast<std::int64_t>(candidates->candidates.size()));
        if (!candidates->candidates.empty()) {
            const auto& candidate = candidates->candidates.front();
            const auto retired = program_analysis_catalog_->retire_analysis_bundle_candidate(candidate, 2U);
            if (!retired) {
                if (retired.error().code == core::DiagnosticCode::conflict) {
                    state.after_publication_order = candidate.publication_order;
                    telemetry::log_diagnostic(telemetry::Severity::info, "program_analysis",
                                              "analysis_bundle_gc_candidate_changed", retired.error());
                    return yield(std::chrono::milliseconds{0}, "candidate_revalidated_changed");
                }
                span.fail(retired.error(), "retire_gc_candidate");
                return std::unexpected(retired.error());
            }
            recode::core::contracts::SemanticSnapshotStoreLimits store_limits;
            store_limits.maximum_snapshot_bytes = 256U * 1024U * 1024U;
            store_limits.maximum_store_bytes = 4ULL * 1024ULL * 1024ULL * 1024ULL;
            recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
                config_.directory / "program-analysis" / "psm-snapshots", store_limits};
            const auto reclaimed = program_analysis_catalog_->reclaim_retired_psm_snapshot(
                retired->retirement_id,
                [&](std::string_view locator) { return snapshot_store.erase_snapshot(locator); });
            if (!reclaimed) {
                if (reclaimed.error().code == core::DiagnosticCode::conflict ||
                    reclaimed.error().code == core::DiagnosticCode::io_failure ||
                    reclaimed.error().code == core::DiagnosticCode::resource_unavailable) {
                    span.attribute("recode.program_analysis.gc.deferred_or_retryable", true);
                    telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                              "psm_snapshot_gc_retry", reclaimed.error());
                    return yield(std::chrono::seconds{10}, "snapshot_gc_retry_wait");
                }
                span.fail(reclaimed.error(), "reclaim_newly_retired_psm_snapshot");
                return std::unexpected(reclaimed.error());
            }
            state.after_publication_order = candidate.publication_order;
            span.attribute("recode.program_analysis.gc.retirement_id",
                           static_cast<std::int64_t>(retired->retirement_id));
            return record_dfg_step(retired->retirement_id, *reclaimed);
        }
        if (candidates->has_more && candidates->next_publication_order) {
            state.after_publication_order = *candidates->next_publication_order;
            return yield(std::chrono::milliseconds{0}, "candidate_scan_page_complete");
        }
        if (candidates->deferred_by_staging || candidates->deferred_by_reader_grace) {
            const auto retry_delay = candidates->deferred_by_reader_grace ? std::chrono::minutes{15}
                                                                          : std::chrono::seconds{2};
            span.attribute("recode.program_analysis.gc.deferred_by_staging", candidates->deferred_by_staging);
            span.attribute("recode.program_analysis.gc.deferred_by_reader_grace",
                           candidates->deferred_by_reader_grace);
            return yield(retry_delay, "protected_candidate_retry_wait");
        }

        // Snapshot-store publication and catalog publication are separate durable operations. A process can exit
        // between them, so sweep the quota ledger in one locator-sized background work unit after retired bundles.
        recode::core::contracts::SemanticSnapshotStoreLimits store_limits;
        store_limits.maximum_snapshot_bytes = 256U * 1024U * 1024U;
        store_limits.maximum_store_bytes = 4ULL * 1024ULL * 1024ULL * 1024ULL;
        recode::services::class_recovery::FileSemanticSnapshotStore snapshot_store{
            config_.directory / "program-analysis" / "psm-snapshots", store_limits};
        const auto snapshot_page = snapshot_store.snapshot_generation_page(state.after_snapshot_locator, 1U);
        if (!snapshot_page) {
            if (snapshot_page.error().code == core::DiagnosticCode::conflict ||
                snapshot_page.error().code == core::DiagnosticCode::io_failure ||
                snapshot_page.error().code == core::DiagnosticCode::resource_unavailable) {
                span.attribute("recode.program_analysis.gc.deferred_or_retryable", true);
                telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                          "psm_snapshot_orphan_page_retry", snapshot_page.error());
                return yield(std::chrono::seconds{10}, "psm_snapshot_orphan_page_retry_wait");
            }
            span.fail(snapshot_page.error(), "read_psm_snapshot_orphan_page");
            return std::unexpected(snapshot_page.error());
        }
        if (!snapshot_page->entries.empty()) {
            const auto& [locator, indexed_generation] = snapshot_page->entries.front();
            if (indexed_generation.state != recode::services::class_recovery::SnapshotQuotaGenerationState::committed) {
                auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                               "Snapshot orphan sweep received an unsettled quota generation");
                span.fail(error, "validate_snapshot_generation_state");
                return std::unexpected(std::move(error));
            }
            const auto reclaimed = program_analysis_catalog_->reclaim_unreferenced_psm_snapshot(
                locator, [&](std::string_view candidate) { return snapshot_store.erase_snapshot(candidate); });
            if (!reclaimed) {
                if (reclaimed.error().code == core::DiagnosticCode::conflict ||
                    reclaimed.error().code == core::DiagnosticCode::io_failure ||
                    reclaimed.error().code == core::DiagnosticCode::resource_unavailable) {
                    span.attribute("recode.program_analysis.gc.deferred_or_retryable", true);
                    telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                              "psm_snapshot_orphan_reclaim_retry", reclaimed.error());
                    return yield(std::chrono::seconds{10}, "psm_snapshot_orphan_reclaim_retry_wait");
                }
                span.fail(reclaimed.error(), "reclaim_unreferenced_psm_snapshot");
                return std::unexpected(reclaimed.error());
            }
            state.after_snapshot_locator = locator;
            span.attribute("recode.program_analysis.gc.snapshot_reachable", reclaimed->snapshot_shared);
            span.attribute("recode.program_analysis.gc.snapshot_removed", reclaimed->snapshot_removed);
            return yield(std::chrono::milliseconds{0}, "psm_snapshot_orphan_page_complete");
        }
        if (snapshot_page->has_more) {
            auto error = core::Error::make(core::DiagnosticCode::projection_failure,
                                           "Empty PSM snapshot locator page unexpectedly has a continuation");
            span.fail(error, "validate_snapshot_page");
            return std::unexpected(std::move(error));
        }
        span.result("analysis_gc_pass_complete");
        return task_queue::TaskHandlerResult{"analysis_gc_pass_complete", false};
    }

    /// Runs one revision-pinned decompilation and keeps configured tasks leased through function-file publication.
    /// @param task Durable row whose function identity and generation were claimed by the queue.
    /// @param stop Cooperative dispatcher shutdown signal checked before and after the synchronous native call.
    /// @return Compact task result, including whether artifact/file publication already recorded terminal queue state.
    [[nodiscard]] core::Result<task_queue::TaskHandlerResult>
    execute_durable_task(const task_queue::TaskRecord& task, std::stop_token stop) {
        if (task.task_kind == "build_program_semantics") {
            auto result = execute_program_semantics_dfg_task(task, stop);
            if (result && !result->yielded &&
                (result->result_key == "dfg_generation_published" ||
                 result->result_key == "psm_generation_published")) {
                const auto scheduled = enqueue_program_analysis_gc_if_needed();
                if (!scheduled)
                    telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                              "schedule_post_publication_analysis_cleanup", scheduled.error());
            }
            return result;
        }
        if (task.task_kind == "reclaim_program_analysis")
            return execute_program_analysis_gc_task(task, stop);
        if (task.task_kind == "source_refresh") {
            if (task.parameters_json == project_session_detail::serialize_decompile_all_parameters())
                return execute_decompile_all_task(task, stop);
            if (project_session_detail::source_refresh_impact_parameters_match(task.parameters_json,
                                                                                task.input_fingerprint))
                return execute_source_refresh_impact_task(task, stop);
            return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported,
                                                     "Source-refresh coordinator has an unknown scope"));
        }
        if (task.task_kind == "regenerate_source_file")
            return execute_source_file_regeneration_task(task, stop);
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

        // GZF migrations can preserve one-byte x86 seed functions even when the first instruction's remaining
        // bytes belong to the exact function that begins immediately afterward. Decode only that first instruction
        // and, when the adjacent body is a small contiguous executable range in the same region, let this native
        // request see the combined range. The canonical snapshot and its artifact fingerprint remain unchanged.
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
                            const auto adjacent = query_snapshot->function_at(*next_entry);
                            const auto adjacent_region = request.providers.memory->region_at(*next_entry);
                            if (adjacent && adjacent->key.entry == *next_entry && !adjacent->external &&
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
            const auto current_fingerprint =
                decompilation_index::DecompilationSnapshotBuilder::input_fingerprint(selected->value());
            const auto completed = dependency_index_->complete_no_code_task(
                static_cast<std::uint64_t>(task.task_id), static_cast<std::uint64_t>(task.active_run_id),
                task.function_identity, task.input_fingerprint, current_fingerprint,
                static_cast<std::uint64_t>(query_snapshot->current_revision().value), task.lease_owner,
                "no_code:instruction_exceeds_function_body");
            if (!completed)
                return std::unexpected(completed.error());
            const auto outcome = *completed == decompilation_index::ArtifactPublicationStatus::published
                                     ? std::string_view{"no_code"}
                                     : std::string_view{"superseded"};
            span.attribute("recode.task.decompilation_outcome", outcome);
            span.result(outcome);
            return task_queue::TaskHandlerResult{std::string(outcome), true};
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

    /// Captures every runtime dependency that can change a local Global DFG's interpretation.
    /// The exact resolved ABI register map is hashed alongside artifact, language, compiler, and codec identities so
    /// changing processor-register storage cannot silently reuse graphs that were built under older call effects.
    [[nodiscard]] core::Result<project_session_detail::GlobalDfgRuntimeSourceProfile>
    capture_global_dfg_runtime_source_profile(const std::shared_ptr<sleigh_service::SleighService>& decoder) const {
        telemetry::Span span{"program_analysis.source_profile.capture", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        project_session_detail::GlobalDfgRuntimeSourceProfile profile;
        profile.identity.artifact_format = config_.primary_artifact.format;
        profile.identity.architecture_hint = config_.primary_artifact.architecture_hint;
        profile.identity.artifact_sha256 = config_.primary_artifact.sha256;
        {
            std::scoped_lock session_lock{mutex_};
            if (state_.status == ProjectStatus::closed || state_.status == ProjectStatus::closing) {
                const auto error = core::Error::make(core::DiagnosticCode::project_closed,
                                                     "Project closed while capturing Global DFG source identity");
                span.fail(error, "project_closed");
                return std::unexpected(error);
            }
            profile.language_id = architecture_ ? architecture_->language_id : config_.primary_artifact.architecture_hint;
            profile.artifact_format = config_.primary_artifact.format;
            profile.compiler_spec_id = architecture_ ? architecture_->compiler_spec_id : config_.compiler_spec_hint;
        }
        profile.identity.language_id = profile.language_id;
        profile.identity.compiler_spec_id = profile.compiler_spec_id;

        const bool windows_x64 = profile.artifact_format == "PE" && profile.language_id.starts_with("x86:LE:64:") &&
                                 (profile.compiler_spec_id.empty() || profile.compiler_spec_id == "windows");
        if (windows_x64 && decoder) {
            const auto resolved = core::make_microsoft_x64_abi_profile(
                [decoder](std::string_view name) { return decoder->register_storage(name); });
            if (!resolved) {
                span.fail(resolved.error(), "resolve_windows_x64_effect_profile");
                return std::unexpected(resolved.error());
            }
            profile.default_calling_convention_profile = *resolved;
        }

        const auto effect_identity =
            program_analysis::make_global_dfg_effect_profile_fingerprint(profile.default_calling_convention_profile);
        if (!effect_identity) {
            span.fail(effect_identity.error(), "fingerprint_effect_profile");
            return std::unexpected(effect_identity.error());
        }
        profile.identity.effect_profile_fingerprint = *effect_identity;
        span.attribute("recode.program_analysis.source_profile.language_id", profile.language_id);
        span.attribute("recode.program_analysis.source_profile.compiler_spec_id", profile.compiler_spec_id);
        span.attribute("recode.program_analysis.source_profile.effect_profile_fingerprint", *effect_identity);
        span.attribute("recode.program_analysis.source_profile.abi_profile_resolved",
                       profile.default_calling_convention_profile.has_value());
        span.result("captured");
        return profile;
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
            if (unique_paths.insert(path->second).second)
                paths.push_back(path->second);
            if (!id_value.empty() && unique_ids.insert(id_value).second)
                identities.emplace_back(id_value);
            fields.push_back({index, path->second, id_value, std::move(decoded)});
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
        const core::NamespaceId& namespace_id, std::string current_path, std::string new_path,
        std::optional<core::Revision> expected = std::nullopt,
        std::optional<core::SourceFileIdentity> source_file_seed = std::nullopt) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
        if (namespace_id.empty() || namespace_id.value().size() > 256U || current_path.empty() || new_path.empty() ||
            current_path.size() > 4096U || new_path.size() > 4096U || current_path == new_path ||
            core::namespace_path_prefixes(current_path).empty() || core::namespace_path_prefixes(new_path).empty() ||
            core::namespace_path_is_within(new_path, current_path))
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

        const auto correlation = core::CorrelationId{core::make_identifier("namespace-rename", next_operation_++)};
        const auto current_namespace_path = current_path;
        const auto event = core::events::namespace_renamed(config_.id, namespace_id, std::move(current_path),
                                                           std::move(new_path), correlation);
        const auto affected_namespace_ids =
            projection_->namespace_ids_in_current_subtree_checked(current_namespace_path, 4096U);
        if (!affected_namespace_ids)
            return std::unexpected(affected_namespace_ids.error());
        std::vector<decompilation_index::DependencyKey> namespace_dependencies;
        namespace_dependencies.reserve(affected_namespace_ids->size());
        for (const auto& affected_namespace_id : *affected_namespace_ids)
            namespace_dependencies.push_back(
                {decompilation_index::DependencyEntityKind::namespace_id, affected_namespace_id.value(), {}});
        std::vector<core::SourceFileIdentity> source_file_seeds;
        if (source_file_seed)
            source_file_seeds.push_back(std::move(*source_file_seed));
        const auto committed = commit(std::span{&event, 1U}, expected.value_or(state_.revision),
                                      std::move(namespace_dependencies), {}, {}, std::move(source_file_seeds),
                                      project_session_detail::DurableTaskOptions{
                                          .force_native_decompilation = true});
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
                                  bool refresh_includers = true) {
        std::scoped_lock lock(mutex_);
        if (state_.status == ProjectStatus::closed)
            return std::unexpected(core::Error::make(core::DiagnosticCode::project_closed, "Project is closed"));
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
            memory_read_handle_.load(std::memory_order_acquire));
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
            return commit_chunked(drafts, expected);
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
        if (loaded) {
            decoder_read_handle_.store(decoder_, std::memory_order_release);
            // Initial PE mapping events are sourced from this exact parsed image. Later memory edits revoke this
            // assertion through mark_machine_data_provider_dirty until the next successful source reload.
            global_dfg_relocation_inventory_current_.store(true, std::memory_order_release);
        }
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
                 legacy::AnalysisProgressHandler progress_handler = {}) {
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
        active_analysis_operation_ = operation;
        analysis_running_ = true;
        core::Result<AnalysisSummary> result = std::unexpected(
            core::Error::make(core::DiagnosticCode::unknown, "Analysis coordinator did not return a result"));
        try {
            result = project_analysis::AnalysisCoordinator::run(
                config_, state_, next_operation_, *log_, scheduler_, architecture_, projection_, image_, decoder_,
                std::move(selected_options), operation_id, span, unlock_commit_lane, relock_commit_lane,
                commit_callback, std::move(trigger_batch), include_legacy_profile, 0U, operation,
                std::move(progress_handler), object_store_);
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
                   std::shared_ptr<decompilation_index::SqliteDependencyIndex> dependency_index,
                   std::shared_ptr<program_analysis::ObjectStoreGlobalDfgFunctionBodyStore> global_dfg_body_store,
                   std::shared_ptr<program_analysis::ProgramAnalysisCatalog> program_analysis_catalog,
                   std::shared_ptr<program_analysis::ObjectStoreDfgGraphPageStore> global_dfg_graph_page_store)
        : config_(std::move(config)), workers_(std::move(workers)), bus_(std::move(bus)), log_(std::move(log)),
          object_store_(std::move(object_store)), projection_store_(std::move(projection_store)),
          projection_(std::move(projection)), task_queue_(std::move(task_queue)),
          dependency_index_(std::move(dependency_index)), global_dfg_body_store_(std::move(global_dfg_body_store)),
          program_analysis_catalog_(std::move(program_analysis_catalog)),
          global_dfg_graph_page_store_(std::move(global_dfg_graph_page_store)),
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
                if (const auto session = weak_session.lock()) {
                    session->accept_program_analysis_source_event(event);
                    session->accept_automatic_analysis_event(event);
                }
            });
        // Reopen must resume maintenance only for a previously requested or already published analysis. This is an
        // indexed task/catalog lookup, not a project-wide inventory walk.
        const auto persisted_task = runtime_program_semantics_task();
        if (!persisted_task)
            return std::unexpected(persisted_task.error());
        const auto persisted_psm_task = runtime_program_semantics_task(true);
        if (!persisted_psm_task)
            return std::unexpected(persisted_psm_task.error());
        const auto active_generation = program_analysis_catalog_->active_dfg_generation();
        if (!active_generation)
            return std::unexpected(active_generation.error());
        const auto active_psm = program_analysis_catalog_->active_psm_generation();
        if (!active_psm)
            return std::unexpected(active_psm.error());
        if (persisted_task->has_value() || active_generation->has_value() || persisted_psm_task->has_value() ||
            active_psm->has_value())
            program_analysis_requested_.store(true, std::memory_order_release);
        if (persisted_psm_task->has_value() || active_psm->has_value())
            program_analysis_psm_requested_.store(true, std::memory_order_release);
        const auto current_revision = projection_->checkpoint().value;
        const bool stale_task = (persisted_task->has_value() &&
                                 persisted_task->value().requested_revision != current_revision) ||
                                (persisted_psm_task->has_value() &&
                                 persisted_psm_task->value().requested_revision != current_revision);
        const bool stale_generation = active_generation->has_value() &&
                                     active_generation->value().source_revision != current_revision;
        const bool stale_psm = active_psm->has_value() &&
                               (!active_psm->value().fresh ||
                                active_psm->value().generation.source_revision != current_revision);
        if (stale_task || stale_generation || stale_psm) {
            {
                std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
                program_analysis_refresh_pending_ = true;
            }
            schedule_program_analysis_source_refresh();
        }
        span.attribute("recode.analysis.automatic_scheduler.enabled", automatic_analysis_enabled_);
        span.result(automatic_analysis_enabled_ ? "enabled" : "deferred_until_explicit_analysis");
        return {};
    }

    /// Retains one project-revision refresh request after an explicit or previously published DFG request.
    /// The callback is intentionally constant-time; it never queries the project or walks a graph on the commit lane.
    void accept_program_analysis_source_event(const core::events::EventEnvelope& event) {
        if (!program_analysis_requested_.load(std::memory_order_acquire))
            return;
        {
            std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
            if (program_analysis_source_stopping_ || event.global_sequence <= program_analysis_latest_event_sequence_)
                return;
            program_analysis_latest_event_sequence_ = event.global_sequence;
            program_analysis_refresh_pending_ = true;
        }
        schedule_program_analysis_source_refresh();
    }

    /// Submits one bounded background coalescer for the latest desired project revision.
    void schedule_program_analysis_source_refresh() {
        {
            std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
            if (program_analysis_source_stopping_ || program_analysis_refresh_worker_scheduled_ ||
                !program_analysis_refresh_pending_)
                return;
            program_analysis_refresh_worker_scheduled_ = true;
        }
        const std::weak_ptr<ProjectSession> weak_session = weak_from_this();
        const auto submitted = workers_->submit(
            config_.id, workers::WorkPriority::background,
            [weak_session](workers::CancellationToken cancellation) {
                if (const auto session = weak_session.lock())
                    session->run_program_analysis_source_refresh(cancellation);
            },
            telemetry::capture_context(), false, true);
        if (submitted)
            return;

        {
            std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
            program_analysis_refresh_worker_scheduled_ = false;
        }
        telemetry::log(telemetry::Severity::warning, "program_analysis",
                       "DFG source refresh was retained after worker queue backpressure",
                       std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                  telemetry::Field{"recode.error.code",
                                                   static_cast<std::int64_t>(submitted.error().code)}});
    }

    /// Debounces committed revisions, then replaces the stable durable task input with the newest revision.
    void run_program_analysis_source_refresh(workers::CancellationToken cancellation) {
        telemetry::Span span{"program_analysis.source_refresh_coalescer", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "program_analysis"};
        span.attribute("recode.program.id", config_.id.value());
        constexpr auto debounce{std::chrono::milliseconds{75}};
        std::uint64_t coalesced_events{};
        for (;;) {
            std::this_thread::sleep_for(debounce);
            if (cancellation.stop_requested()) {
                std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
                program_analysis_refresh_worker_scheduled_ = false;
                span.result("cancelled");
                return;
            }

            std::uint64_t through_sequence{};
            {
                std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
                if (program_analysis_source_stopping_) {
                    program_analysis_refresh_pending_ = false;
                    program_analysis_refresh_worker_scheduled_ = false;
                    span.result("session_stopping");
                    return;
                }
                if (!program_analysis_refresh_pending_) {
                    program_analysis_refresh_worker_scheduled_ = false;
                    span.attribute("recode.program_analysis.source_refresh.coalesced_events",
                                   static_cast<std::int64_t>(coalesced_events));
                    span.result("no_pending_revision");
                    return;
                }
                program_analysis_refresh_pending_ = false;
                through_sequence = program_analysis_latest_event_sequence_;
            }

            if (program_analysis_requested_.load(std::memory_order_acquire)) {
                const bool include_psm = program_analysis_psm_requested_.load(std::memory_order_acquire);
                const auto queued = start_program_semantics_build(include_psm);
                if (!queued) {
                    telemetry::log_diagnostic(telemetry::Severity::warning, "program_analysis",
                                              include_psm ? "psm_source_refresh_enqueue_failed"
                                                          : "dfg_source_refresh_enqueue_failed",
                                              queued.error());
                    span.fail(queued.error(), "enqueue_latest_revision");
                    std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
                    program_analysis_refresh_worker_scheduled_ = false;
                    return;
                }
                ++coalesced_events;
                span.attribute("recode.program_analysis.source_refresh.latest_event_sequence",
                               static_cast<std::int64_t>(through_sequence));
                span.attribute("recode.program_analysis.source_refresh.task_id", queued->task_id);
            }

            std::scoped_lock refresh_lock(program_analysis_refresh_mutex_);
            if (!program_analysis_refresh_pending_) {
                program_analysis_refresh_worker_scheduled_ = false;
                span.attribute("recode.program_analysis.source_refresh.coalesced_events",
                               static_cast<std::int64_t>(coalesced_events));
                span.result("latest_revision_enqueued");
                return;
            }
        }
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

    /// Submits at most one mailbox drain without blocking the project commit lane.
    void schedule_pending_automatic_analysis() {
        std::uint64_t submission_sequence{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            // Only one job owns draining; arrivals during that job stay in the mailbox for its next wave.
            if (automatic_analysis_stopping_ || automatic_analysis_worker_scheduled_ ||
                (automatic_analysis_pending_events_.empty() && !automatic_analysis_full_refresh_required_))
                return;
            automatic_analysis_worker_scheduled_ = true;
            submission_sequence = automatic_analysis_last_seen_sequence_;
        }

        // The bounded deferred lane absorbs ordinary queue saturation without blocking the event callback; if both
        // lanes reject work, a later event or manual analysis completion retries the retained mailbox.
        const std::weak_ptr<ProjectSession> weak_session = weak_from_this();
        auto submitted = workers_->submit(
            config_.id, workers::WorkPriority::background,
            [weak_session](workers::CancellationToken cancellation) {
                if (const auto session = weak_session.lock())
                    session->run_automatic_analysis_waves(cancellation);
            },
            telemetry::capture_context(), false, true);
        if (!submitted) {
            bool retry_after_concurrent_delivery{};
            {
                std::scoped_lock lock(automatic_analysis_mutex_);
                automatic_analysis_worker_scheduled_ = false;
                retry_after_concurrent_delivery =
                    !automatic_analysis_stopping_ &&
                    automatic_analysis_last_seen_sequence_ > submission_sequence &&
                    (!automatic_analysis_pending_events_.empty() || automatic_analysis_full_refresh_required_);
            }
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis was deferred by worker queue backpressure",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.error.code",
                                                       static_cast<std::int64_t>(submitted.error().code)}});
            // A new commit that arrived while the bounded queue rejected this submission is a fresh retry signal.
            if (retry_after_concurrent_delivery)
                schedule_pending_automatic_analysis();
        }
    }

    /// Drains bounded delta waves until no registered analyzer matches a newly committed event.
    /// @param cancellation Worker-pool cancellation token checked between complete analysis waves.
    void run_automatic_analysis_waves(workers::CancellationToken cancellation) {
        const auto operation_id = telemetry::make_operation_id();
        telemetry::Span span{"project.analysis.post_commit_delta", operation_id, telemetry::SpanKind::internal,
                             "analysis"};
        span.attribute("recode.program.id", config_.id.value());
        std::size_t completed_waves{};

        while (completed_waves < maximum_automatic_analysis_waves) {
            if (cancellation.stop_requested()) {
                // Do not consume a pending delta after pool shutdown; close owns final cleanup of this session.
                std::scoped_lock lock(automatic_analysis_mutex_);
                automatic_analysis_worker_scheduled_ = false;
                span.result("cancelled_between_waves");
                return;
            }

            core::events::EventBatch batch;
            bool full_refresh{};
            std::uint64_t drained_through_trigger_sequence{};
            {
                std::scoped_lock lock(automatic_analysis_mutex_);
                if (automatic_analysis_stopping_) {
                    automatic_analysis_worker_scheduled_ = false;
                    span.result("session_closing");
                    return;
                }
                if (automatic_analysis_pending_events_.empty() && !automatic_analysis_full_refresh_required_) {
                    automatic_analysis_worker_scheduled_ = false;
                    span.attribute("recode.analysis.wave_count", static_cast<std::int64_t>(completed_waves));
                    span.result("quiescent");
                    return;
                }
                full_refresh = std::exchange(automatic_analysis_full_refresh_required_, false);
                if (full_refresh) {
                    // The full-history refresh subsumes every queued envelope and avoids an unbounded retained batch.
                    automatic_analysis_pending_events_.clear();
                    automatic_analysis_pending_payload_bytes_ = 0U;
                } else {
                    batch.events.swap(automatic_analysis_pending_events_);
                    automatic_analysis_pending_payload_bytes_ = 0U;
                }
                drained_through_trigger_sequence = automatic_analysis_last_trigger_sequence_;
            }

            span.attribute("recode.analysis.wave.event_count", static_cast<std::int64_t>(batch.events.size()));
            auto trigger_batch = full_refresh ? std::optional<core::events::EventBatch>{}
                                              : std::optional<core::events::EventBatch>{batch};
            auto result = analyze_impl(std::nullopt, std::move(trigger_batch), false);
            if (!result) {
                bool retry_after_newer_triggers{};
                {
                    std::scoped_lock lock(automatic_analysis_mutex_);
                    if (full_refresh) {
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
                            // Put the failed earlier wave before newer arrivals to retain causal event order.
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
                    // Retry once when a newer causative commit arrived during this failed wave; otherwise leave the
                    // failed trigger retained for the next external/manual retry instead of spinning on one error.
                    retry_after_newer_triggers =
                        automatic_analysis_last_trigger_sequence_ > drained_through_trigger_sequence;
                    automatic_analysis_worker_scheduled_ = false;
                }
                span.fail(result.error(), "delta_wave");
                telemetry::log(telemetry::Severity::warning, "analysis",
                               "Automatic analysis wave failed and its trigger batch was retained",
                               std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                          telemetry::Field{"recode.error.code",
                                                           static_cast<std::int64_t>(result.error().code)},
                                          telemetry::Field{"recode.analysis.wave_index",
                                                           static_cast<std::int64_t>(completed_waves)}});
                if (retry_after_newer_triggers)
                    schedule_pending_automatic_analysis();
                return;
            }
            ++completed_waves;
        }

        bool pending_work{};
        {
            std::scoped_lock lock(automatic_analysis_mutex_);
            automatic_analysis_worker_scheduled_ = false;
            pending_work = !automatic_analysis_pending_events_.empty() || automatic_analysis_full_refresh_required_;
        }
        span.attribute("recode.analysis.wave_count", static_cast<std::int64_t>(completed_waves));
        span.attribute("recode.analysis.pending_after_wave_limit", pending_work);
        if (pending_work)
            telemetry::log(telemetry::Severity::warning, "analysis",
                           "Automatic analysis reached its bounded wave limit with triggers retained",
                           std::array{telemetry::Field{"recode.program.id", config_.id.value()},
                                      telemetry::Field{"recode.analysis.wave_limit",
                                                       static_cast<std::int64_t>(maximum_automatic_analysis_waves)}});
        span.result(pending_work ? "wave_limit" : "quiescent");
        // Continue a finite causal chain in another worker task so one drain never monopolizes a worker indefinitely.
        if (pending_work)
            schedule_pending_automatic_analysis();
    }

    /// Durably queues bounded function refresh pages behind a gate before the matching event-log append.
    /// @param current_revision Event-log revision checked by the coordinator before invoking this hook.
    /// @param drafts Mutation events whose dependency keys are being invalidated.
    /// @param refresh_keys Exact entity keys whose indexed function users need refresh work.
    /// @param direct_refresh_functions Functions changed directly, even when no reverse dependency edge exists.
    /// @param gate_batch_id Shared gate identity later released at append failure or projection visibility.
    /// @return Success after every affected page is durable, or an error that aborts the event append.
    [[nodiscard]] core::Result<void> prepare_mutation_refresh(
        core::Revision current_revision, std::span<const core::events::EventDraft> drafts,
        const std::vector<decompilation_index::DependencyKey>& refresh_keys,
        const std::vector<std::string>& direct_refresh_functions,
        const std::shared_ptr<std::optional<std::int64_t>>& gate_batch_id,
        project_session_detail::DurableTaskOptions task_options, std::int32_t priority,
        bool defer_until_initial_backfill,
        const std::function<void(std::span<const std::string>)>& on_functions_queued = {},
        bool restart_existing_tasks = false, std::uint64_t source_overlay_revision = 0U,
        const std::vector<core::SourceFileIdentity>& include_file_seeds = {},
        const std::vector<core::SourceFileIdentity>& source_file_regeneration_seeds = {}) {
        telemetry::Span span{"project.mutation_refresh.enqueue", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "task_queue"};
        span.attribute("recode.project.id", config_.id.value());
        span.attribute("recode.mutation.refresh.dependency_key_count",
                       static_cast<std::int64_t>(refresh_keys.size()));
        span.attribute("recode.mutation.refresh.include_file_seed_count",
                       static_cast<std::int64_t>(include_file_seeds.size()));
        span.attribute("recode.mutation.refresh.source_file_regeneration_seed_count",
                       static_cast<std::int64_t>(source_file_regeneration_seeds.size()));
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
        constexpr std::size_t maximum_seed_count{256U};
        constexpr std::size_t maximum_direct_function_seed_count{500U};
        if (refresh_keys.size() > maximum_seed_count || include_file_seeds.size() > maximum_seed_count ||
            source_file_regeneration_seeds.size() > maximum_seed_count ||
            direct_refresh_functions.size() > maximum_direct_function_seed_count)
            return abort_preappend(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "One source-refresh mutation exceeds its bounded seed limits"));
        project_session_detail::SourceRefreshImpactTask impact;
        impact.options = task_options;
        impact.priority = priority;
        impact.restart_existing_tasks = restart_existing_tasks;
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
                                   std::string_view description) -> core::Result<void> {
            output = input;
            std::ranges::sort(output);
            output.erase(std::unique(output.begin(), output.end()), output.end());
            if (output.size() > maximum_seed_count ||
                std::ranges::any_of(output, [](const auto& identity) {
                return identity.id.empty() || identity.id.size() > 4096U;
                }))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         std::string{description} + " has an invalid or oversized seed set"));
            return {};
        };
        if (const auto normalized = normalize_files(include_file_seeds, impact.include_file_seeds,
                                                    "Include-impact seeds"); !normalized)
            return abort_preappend(normalized.error());
        if (const auto normalized = normalize_files(source_file_regeneration_seeds, impact.source_file_seeds,
                                                    "Source-file regeneration seeds"); !normalized)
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
            const auto restart = task_options.force_native_decompilation;
            const auto restart_payload = project_session_detail::serialize_task_options(task_options);
            std::vector<task_queue::TaskRequest> requests;
            requests.reserve(impact.direct_function_seeds.size());
            for (const auto& function_identity : impact.direct_function_seeds) {
                const auto name = names.find(function_identity);
                requests.push_back(project_session_detail::make_decompile_function_task_request(
                    function_identity, target_revision, task_options, priority, **gate_batch_id, restart,
                    restart ? restart_payload : std::string{},
                    name == names.end() ? std::string{} : name->second));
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
    [[nodiscard]] core::Result<void> enqueue_mutation_refresh(
        const std::vector<decompilation_index::DependencyKey>& refresh_keys,
        const std::vector<std::string>& direct_refresh_functions,
        bool force_native_decompilation, std::int32_t priority,
        const std::function<void(std::span<const std::string>)>& on_functions_queued = {},
        bool restart_existing_tasks = false, std::uint64_t source_overlay_revision = 0U,
        const std::vector<core::SourceFileIdentity>& include_file_seeds = {},
        const std::vector<core::SourceFileIdentity>& source_file_regeneration_seeds = {}) {
        if (refresh_keys.empty() && direct_refresh_functions.empty() && include_file_seeds.empty() &&
            source_file_regeneration_seeds.empty())
            return {};
        const auto query = projection_->pinned_snapshot();
        if (!query)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::resource_unavailable,
                "A pinned project query is unavailable for queued function refresh",
                "Restore project read access and retry the source operation."));
        auto gate_batch_id = std::make_shared<std::optional<std::int64_t>>();
        const auto prepared = prepare_mutation_refresh(
            query->current_revision(), {}, refresh_keys, direct_refresh_functions, gate_batch_id,
            project_session_detail::DurableTaskOptions{force_native_decompilation}, priority,
            false, on_functions_queued, restart_existing_tasks, source_overlay_revision, include_file_seeds,
            source_file_regeneration_seeds);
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
        for (const auto& symbol : incoming)
            cause_by_base.try_emplace(CollisionGroupKey{symbol.namespace_name, symbol.source_name_base},
                                      &drafts[symbol.draft_index]);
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
            if (cause == cause_by_base.end())
                return std::unexpected(core::Error::make(
                    core::DiagnosticCode::projection_failure,
                    "A global-symbol collision repair has no source commit to correlate with"));
            auto correction = core::events::symbol_state_changed(config_.id, symbol, cause->second->correlation);
            const auto idempotency_seed = cause->second->idempotency_key + "\x1f" + symbol.id.value() + "\x1f" +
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
    [[nodiscard]] core::Result<core::contracts::AppendResult> commit(std::span<const core::events::EventDraft> drafts,
                                                                     std::optional<core::Revision> expected,
                                                                     std::vector<decompilation_index::DependencyKey> refresh_keys = {},
                                                                     std::vector<std::string> direct_refresh_functions = {},
                                                                     std::vector<core::SourceFileIdentity> include_file_seeds = {},
                                                                     std::vector<core::SourceFileIdentity>
                                                                         source_file_regeneration_seeds = {},
                                                                     project_session_detail::DurableTaskOptions
                                                                         task_options = {}) {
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
             source_file_regeneration_seeds = std::move(source_file_regeneration_seeds), task_options](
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
                        first_page ? include_file_seeds : std::vector<core::SourceFileIdentity>{}, source_page);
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
        // Invalidate before projection visibility and again after success. A concurrent DFG reader that races through
        // the commit boundary can therefore never cache a pre-commit provider under the post-commit epoch.
        mark_machine_data_provider_dirty(drafts);
        auto committed = coordinator_.commit(config_.id, drafts, expected, std::move(hooks));
        if (committed) {
            state_.revision = committed->committed_revision;
            mark_machine_data_provider_dirty(drafts);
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
                   std::vector<std::string> direct_refresh_functions = {}) {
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
        mark_machine_data_provider_dirty(drafts);
        auto committed = coordinator_.commit_chunked(config_.id, drafts, expected, std::move(hooks));
        // A later frame can fail after earlier frames became visible; read the actual projection checkpoint so the
        // lifecycle state keeps the successfully published prefix instead of reporting its pre-operation revision.
        state_.revision = projection_->checkpoint();
        if (std::ranges::any_of(drafts, [](const auto& draft) { return draft.event_type == "MemoryStateChanged"; }))
            mark_machine_data_provider_dirty(drafts);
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

    /// Advances the image-catalog epoch when a committed batch can change mapped memory bytes or permissions.
    /// @param drafts Event records in the committed or potentially partially committed batch.
    void mark_machine_data_provider_dirty(std::span<const core::events::EventDraft> drafts) noexcept {
        if (std::ranges::any_of(drafts, [](const auto& draft) { return draft.event_type == "MemoryStateChanged"; })) {
            global_dfg_relocation_inventory_current_.store(false, std::memory_order_release);
            global_dfg_machine_data_source_epoch_.fetch_add(1U, std::memory_order_release);
        }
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
        const auto committed = commit(std::span{&draft, 1U}, expected);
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
    /// Set after a DFG build is explicitly requested or a durable DFG generation/task is found on reopen.
    std::atomic_bool program_analysis_requested_{false};
    /// Set after a PSM build is explicitly requested or a durable PSM generation/task is found on reopen.
    std::atomic_bool program_analysis_psm_requested_{false};
    /// Protects the latest-revision DFG refresh mailbox and its bounded background worker lifecycle.
    mutable std::mutex program_analysis_refresh_mutex_;
    /// Latest committed event sequence observed after the DFG product was requested.
    std::uint64_t program_analysis_latest_event_sequence_{};
    /// True when a new project revision still needs to replace the stable DFG task input.
    bool program_analysis_refresh_pending_{};
    /// Prevents one worker-pool submission per commit while a refresh is pending or running.
    bool program_analysis_refresh_worker_scheduled_{};
    /// Prevents copied EventBus callbacks and delayed refresh workers from starting new task work during close.
    bool program_analysis_source_stopping_{};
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
    /// Indicates that a worker currently owns or is queued to drain the trigger mailbox.
    bool automatic_analysis_worker_scheduled_{};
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
    /// ObjectStore-backed canonical Low P-code bodies with an indexed reference table in projection.sqlite.
    std::shared_ptr<program_analysis::ObjectStoreGlobalDfgFunctionBodyStore> global_dfg_body_store_;
    /// Indexed staged and published Global DFG generation membership stored in projection.sqlite.
    std::shared_ptr<program_analysis::ProgramAnalysisCatalog> program_analysis_catalog_;
    /// Immutable bounded per-section Global DFG pages backed by ObjectStore and projection.sqlite.
    std::shared_ptr<program_analysis::ObjectStoreDfgGraphPageStore> global_dfg_graph_page_store_;
    /// Lazily constructed project-local Global DFG instance, created only after the native decoder is available.
    mutable std::shared_ptr<core::contracts::IGlobalDataFlowService> global_dfg_service_;
    /// Prevents reuse when resolved ABI/call-effect semantics change within an otherwise unchanged project.
    mutable std::string global_dfg_service_effect_profile_fingerprint_;
    /// Protects service creation separately from bounded local graph builds.
    mutable std::mutex global_dfg_service_mutex_;
    /// Changes only when mapped-memory events are committed, avoiding image-catalog refresh on ordinary code edits.
    std::atomic_uint64_t global_dfg_machine_data_source_epoch_{};
    /// True only while project memory still matches the PE relocation inventory from the loaded source image.
    std::atomic_bool global_dfg_relocation_inventory_current_{};
    /// Source epoch represented by the machine-data provider currently installed in Global DFG.
    mutable std::uint64_t global_dfg_machine_data_provider_epoch_{};
    /// Serializes runtime local graph publication so stale-build cleanup cannot remove a concurrent newer graph.
    std::mutex global_dfg_build_mutex_;
    /// Per-project enum spelling index, bounded to 32 MiB and invalidated only by type-family events.
    decompilation_index::EnumValueNameIndexCache enum_value_name_index_cache_;
    /// Protects replacement of the optional source-layer callback used by file-publishing queue tasks.
    mutable std::mutex generated_source_task_publisher_mutex_;
    /// Source-layer callback retained only by the active project composition root for one-file refreshes.
    GeneratedSourceFileTaskPublisher generated_source_file_task_publisher_;
    /// Source-layer callback that registers generated function paths before concurrent task publication begins.
    GeneratedSourceFunctionLayoutPreparer generated_source_function_layout_preparer_;
    /// Backend source callback that invalidates bounded dependent pages before their queued source tasks can run.
    GeneratedSourceFunctionInvalidator generated_source_function_invalidator_;
    /// Source-layer callback that materializes project-wide headers before any decompilation task can run.
    GeneratedProjectHeadersPublisher generated_project_headers_publisher_;
    /// Runtime-owned lane that claims durable work only after startup recovery reaches the project-visible boundary.
    std::unique_ptr<task_queue::DurableTaskDispatcher> task_dispatcher_;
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
