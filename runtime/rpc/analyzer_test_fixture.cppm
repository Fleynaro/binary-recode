// Module purpose: Owns sample Player and analyzer-integration data types that are useful only to deterministic
// fixture-driven ready launches and runtime RPC integration tests. Ordinary user projects never invoke this module;
// keeping the descriptors here prevents test schemas from appearing in a fresh project for an arbitrary executable.
export module recode.runtime.rpc.analyzer_test_fixture;

import recode.core;
import recode.runtime.api.project;
import std;

export namespace recode::runtime::rpc::test_fixture {

namespace core = recode::core;
using recode::runtime::api::ProjectFacade;

/// Adds the explicitly selected analyzer integration fixture types and their generic generated files to one project.
/// @param facade Open project facade whose primitive aliases have already been initialized.
/// @return Empty value on success or a diagnostic suitable for the calling RPC error response.
/// @remarks Existing user-owned type order and file paths are retained; only missing fixture identities are appended.
/// @post The Player and analyzer integration headers are bound to their deterministic test descriptors.
/// @throws Any exception emitted by the facade or allocator propagates to the surrounding RPC error boundary.
[[nodiscard]] std::expected<void, std::string> seed_analyzer_integration_fixture(ProjectFacade& facade) {
    /// Builds a stable detached descriptor; file ownership is stored in generic source-file membership.
    /// @param id Stable type identity used by project events and later edits.
    /// @param name C++ spelling rendered in the owning generated header.
    /// @param kind Semantic kind used by type editors and generated declarations.
    /// @param size Fixed allocation size in bytes for the fixture's MSVC x64 layout.
    /// @return A detached descriptor ready for fixture-specific layout fields.
    const auto make_type = [](std::string id, std::string name, core::DataTypeKind kind, std::uint32_t size) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = kind;
        type.size = size;
        type.alignment = size == 0 ? 1 : std::min<std::uint32_t>(size, 8);
        return type;
    };
    /// Creates one fixture field with deterministic identity and exact source-layout metadata.
    /// @param id Stable field identity used by projected mutations.
    /// @param name C++ field spelling preserved in the generated structure.
    /// @param type_id Stable identity of the field's referenced data type.
    /// @param offset Byte offset of the field within its containing structure.
    /// @param length Storage width in bytes before bit-field slicing is applied.
    /// @param ordinal Declaration order retained by generated headers and editors.
    /// @param comment Fixture documentation attached to the generated field.
    /// @return A detached field descriptor with no bit-field range unless supplied separately.
    const auto make_field = [](std::string id, std::string name, std::string type_id, std::uint32_t offset,
                               std::uint32_t length, std::uint32_t ordinal, std::string comment) {
        return core::DataTypeField{std::move(id), std::move(name), std::move(type_id), offset, length, 0, 0,
                                   ordinal, std::move(comment)};
    };
    std::vector<core::DataTypeDescriptor> types;
    auto player_kind =
        make_type("type.player_kind", "PlayerKind", core::DataTypeKind::enumeration, 4);
    player_kind.enum_values = {{"type.player_kind.enum.local", "Local", 0, 0, "Local player"},
                               {"type.player_kind.enum.remote", "Remote", 1, 1, "Remote player"}};
    types.push_back(std::move(player_kind));
    auto player = make_type("type.player", "Player", core::DataTypeKind::structure, 16);
    player.fields = {{"type.player.field.id", "id", "type.uint32", 0, 4, 0, 0, 0, "Stable player ID"},
                     {"type.player.field.kind", "kind", "type.player_kind", 4, 4, 0, 0, 1, "Player category"},
                     {"type.player.field.health", "health", "type.uint64", 8, 8, 0, 0, 2, "Health points"}};
    types.push_back(std::move(player));
    auto player_id =
        make_type("type.player_id", "PlayerId", core::DataTypeKind::typedef_type, 4);
    player_id.element_type = "type.uint32";
    types.push_back(std::move(player_id));
    auto callback = make_type("type.player_callback", "PlayerCallback", core::DataTypeKind::function_definition, 8);
    callback.function_signature = core::DataTypeFunctionSignature{
        "type.void", {{"type.player_callback.parameter.player", "player", "type.player_id", 0, "", ""}},
        "cdecl",     false,
        false,       false,
        false,       ""};
    types.push_back(std::move(callback));
    // Every analyzer-specific structure shares one deterministic generated header owner.
    /// Adds one complete data-only structure with the compiled fixture's MSVC x64 storage contract.
    /// @param id Stable type identity used by project events and later edits.
    /// @param name C++ structure spelling rendered in the fixture header.
    /// @param size Total allocation size in bytes, including required padding.
    /// @param alignment Required MSVC x64 alignment in bytes.
    /// @param fields Flattened fields in declaration order with their compiled offsets.
    /// @param comment Explanation rendered with the generated structure.
    /// @return Nothing; appends one descriptor to the local fixture batch.
    const auto add_integration_structure = [&](std::string id, std::string name, std::uint32_t size,
                                               std::uint32_t alignment, std::vector<core::DataTypeField> fields,
                                               std::string comment) {
        auto type = make_type(std::move(id), std::move(name), core::DataTypeKind::structure, size);
        type.alignment = alignment;
        type.fields = std::move(fields);
        type.comment = std::move(comment);
        types.push_back(std::move(type));
    };
    /// Adds one named pointer identity used by fixture functions and type-editor choices.
    /// @param id Stable pointer type identity.
    /// @param name C++ pointer spelling rendered in the fixture header.
    /// @param target_type_id Stable identity of the pointee type.
    /// @return Nothing; appends the pointer descriptor to the local fixture batch.
    const auto add_integration_pointer = [&](std::string id, std::string name, std::string target_type_id) {
        auto type = make_type(std::move(id), std::move(name), core::DataTypeKind::pointer, 8);
        type.element_type = std::move(target_type_id);
        types.push_back(std::move(type));
    };

    // These data-only views flatten the fixture's C++ inheritance while preserving the exact field offsets.
    // Function bodies and virtual methods remain binary behavior rather than members in the generated headers.
    add_integration_structure(
        "type.integration.engine_config", "EngineConfig", 32, 8,
        {make_field("type.integration.engine_config.world_id", "world_id", "type.uint4", 0, 4, 0,
                    "Stable world identifier"),
         make_field("type.integration.engine_config.display_name", "display_name", "type.integration.char_pointer",
                    8, 8, 1, "Pointer to the display name bytes"),
         make_field("type.integration.engine_config.difficulty_levels", "difficulty_levels",
                    "type.integration.int_pointer", 16, 8, 2, "Pointer to signed difficulty values"),
         make_field("type.integration.engine_config.difficulty_count", "difficulty_count", "type.uint4", 24, 4, 3,
                    "Number of difficulty values")},
        "MSVC x64 layout of the analyzer integration fixture's EngineConfig.");
    add_integration_structure("type.integration.calculator", "Calculator", 1, 1, {},
                              "Empty instance layout of demangle_fixture::Calculator; its methods add no storage.");
    add_integration_structure(
        "type.integration.entity", "Entity", 24, 8,
        {make_field("type.integration.entity.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                    "Pointer to the virtual method table"),
         make_field("type.integration.entity.id", "id", "type.int4", 8, 4, 1, "Stable entity identifier"),
         make_field("type.integration.entity.name", "name", "type.integration.char_pointer", 16, 8, 2,
                    "Pointer to the entity name bytes")},
        "MSVC x64 layout of engine::Entity, including its virtual method table pointer.");
    add_integration_structure(
        "type.integration.vehicle", "Vehicle", 32, 8,
        {make_field("type.integration.vehicle.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                    "Inherited pointer to the virtual method table"),
         make_field("type.integration.vehicle.id", "id", "type.int4", 8, 4, 1, "Inherited entity identifier"),
         make_field("type.integration.vehicle.name", "name", "type.integration.char_pointer", 16, 8, 2,
                    "Inherited pointer to the entity name bytes"),
         make_field("type.integration.vehicle.fuel", "fuel", "type.int4", 24, 4, 3, "Remaining fuel")},
        "Flattened MSVC x64 layout of engine::Vehicle with engine::Entity fields at their inherited offsets.");
    add_integration_structure(
        "type.integration.ped", "Ped", 32, 8,
        {make_field("type.integration.ped.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                    "Inherited pointer to the virtual method table"),
         make_field("type.integration.ped.id", "id", "type.int4", 8, 4, 1, "Inherited entity identifier"),
         make_field("type.integration.ped.name", "name", "type.integration.char_pointer", 16, 8, 2,
                    "Inherited pointer to the entity name bytes"),
         make_field("type.integration.ped.health", "health", "type.int4", 24, 4, 3, "Current health")},
        "Flattened MSVC x64 layout of engine::Ped with engine::Entity fields at their inherited offsets.");
    add_integration_structure(
        "type.integration.player", "EnginePlayer", 32, 8,
        {make_field("type.integration.player.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                    "Inherited pointer to the virtual method table"),
         make_field("type.integration.player.id", "id", "type.int4", 8, 4, 1, "Inherited entity identifier"),
         make_field("type.integration.player.name", "name", "type.integration.char_pointer", 16, 8, 2,
                    "Inherited pointer to the entity name bytes"),
         make_field("type.integration.player.health", "health", "type.int4", 24, 4, 3, "Inherited health"),
         make_field("type.integration.player.selected_weapon", "selected_weapon", "type.uint4", 28, 4, 4,
                    "Selected weapon handle")},
        "Flattened MSVC x64 layout of engine::Player; EnginePlayer avoids colliding with the sample Player type.");
    add_integration_structure(
        "type.integration.asset", "Asset", 16, 8,
        {make_field("type.integration.asset.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                    "Pointer to the virtual method table"),
         make_field("type.integration.asset.id", "id", "type.uint4", 8, 4, 1, "Resource identifier")},
        "MSVC x64 layout of engine::Asset, including its virtual method table pointer.");
    add_integration_structure(
        "type.integration.texture_asset", "TextureAsset", 24, 8,
        {make_field("type.integration.texture_asset.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                    "Inherited pointer to the virtual method table"),
         make_field("type.integration.texture_asset.id", "id", "type.uint4", 8, 4, 1,
                    "Inherited resource identifier"),
         make_field("type.integration.texture_asset.width", "width", "type.uint4", 16, 4, 2,
                    "Texture width in pixels"),
         make_field("type.integration.texture_asset.height", "height", "type.uint4", 20, 4, 3,
                    "Texture height in pixels")},
        "Flattened MSVC x64 layout of engine::TextureAsset with engine::Asset fields at their inherited offsets.");
    add_integration_structure(
        "type.integration.script_asset", "ScriptAsset", 24, 8,
        {make_field("type.integration.script_asset.vfptr", "vfptr", "type.integration.vtable_pointer", 0, 8, 0,
                    "Inherited pointer to the virtual method table"),
         make_field("type.integration.script_asset.id", "id", "type.uint4", 8, 4, 1,
                    "Inherited resource identifier"),
         make_field("type.integration.script_asset.bytes", "bytes", "type.uint4", 16, 4, 2, "Script byte count")},
        "Flattened MSVC x64 layout of engine::ScriptAsset with engine::Asset fields at their inherited offsets.");

    /// Mirrors the compiled integration fixture so a fresh real-ready project can exercise bitfield assignment.
    auto packet_control_flags =
        make_type("type.packet_control_flags", "PacketControlFlags", core::DataTypeKind::structure, 4);
    packet_control_flags.fields = {
        {"type.packet_control_flags.field.enabled", "enabled", "type.uint4", 0, 4, 0, 1, 0, "Control enabled"},
        {"type.packet_control_flags.field.mode", "mode", "type.uint4", 0, 4, 1, 3, 1, "Packet mode"},
        {"type.packet_control_flags.field.retry_count", "retry_count", "type.uint4", 0, 4, 4, 4, 2, "Retry count"},
        {"type.packet_control_flags.field.payload_class", "payload_class", "type.uint4", 0, 4, 8, 8, 3,
         "Payload class"},
    };
    types.push_back(std::move(packet_control_flags));

    add_integration_pointer("type.integration.char_pointer", "CharPointer", "type.int1");
    add_integration_pointer("type.integration.int_pointer", "IntPointer", "type.int4");
    add_integration_pointer("type.integration.vtable_pointer", "VTablePointer", "type.void");
    add_integration_pointer("type.integration.entity_pointer", "EntityPointer", "type.integration.entity");
    add_integration_pointer("type.integration.vehicle_pointer", "VehiclePointer", "type.integration.vehicle");
    add_integration_pointer("type.integration.ped_pointer", "PedPointer", "type.integration.ped");
    add_integration_pointer("type.integration.player_pointer", "EnginePlayerPointer", "type.integration.player");
    add_integration_pointer("type.integration.asset_pointer", "AssetPointer", "type.integration.asset");
    add_integration_pointer("type.integration.texture_asset_pointer", "TextureAssetPointer",
                            "type.integration.texture_asset");
    add_integration_pointer("type.integration.script_asset_pointer", "ScriptAssetPointer",
                            "type.integration.script_asset");
    // Read existing types and generated-file memberships from the same immutable revision. Automatic analysis may
    // commit while fixture seeding is in progress; a fresh query for each file could otherwise straddle revisions.
    const auto fixture_query = facade.query()->pinned_snapshot();
    const auto existing_types = fixture_query->data_types();
    for (const auto& type : types) {
        // Existing stable IDs may contain user edits, so fixture seeding only fills identities that are still absent.
        if (std::ranges::any_of(existing_types, [&](const auto& existing) { return existing.id == type.id; }))
            continue;
        const auto result = facade.upsert_data_type(type);
        if (!result)
            return std::unexpected("Unable to seed analyzer integration type: " + result.error().message);
    }

    /// Creates or repairs one generic fixture header without replacing existing membership order.
    /// @param id Stable generated-file identity used by projection events.
    /// @param relative_path Project-relative path rendered in the source tree.
    /// @param type_ids Fixture type identities that must belong to this file.
    /// @return Empty value when membership is complete or a diagnostic when persistence fails.
    /// @post Existing type membership remains in its original order and only missing IDs are appended.
    const auto ensure_fixture_file = [&facade, &fixture_query](std::string id, std::string relative_path,
                                                               std::vector<std::string> type_ids)
        -> std::expected<void, std::string> {
        auto current = fixture_query->generated_source_file(id);
        if (!current)
            return std::unexpected("Unable to read analyzer integration generated file: " + current.error().message);
        const bool create_file = !current->has_value();
        core::GeneratedSourceFile file = create_file ? core::GeneratedSourceFile{} : **current;
        if (create_file) {
            file.id = std::move(id);
            file.relative_path = std::move(relative_path);
            file.kind = core::GeneratedSourceFileKind::header;
        }
        for (const auto& type_id : type_ids) {
            // Appending preserves user ordering while making repeated explicit fixture opens idempotent.
            const core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::data_type, type_id,
                                                         core::GeneratedSourceEntityRole::declaration};
            if (std::ranges::find(file.members, member) == file.members.end())
                file.members.push_back(member);
        }
        // Avoid publishing an unchanged project event while still repairing incomplete fixture membership.
        if (create_file || file.members != current->value().members) {
            const auto result = facade.upsert_generated_source_file(std::move(file));
            if (!result)
                return std::unexpected("Unable to assign analyzer integration types to their generated file: " +
                                       result.error().message);
        }
        return {};
    };

    const auto player_file = ensure_fixture_file(
        "generated-source:types/player.h", "types/player.h",
        {"type.player_kind", "type.player", "type.player_id", "type.player_callback"});
    if (!player_file)
        return player_file;
    std::vector<std::string> integration_type_ids;
    for (const auto& type : types) {
        if (type.id != "type.player_kind" && type.id != "type.player" && type.id != "type.player_id" &&
            type.id != "type.player_callback")
            integration_type_ids.push_back(type.id);
    }
    return ensure_fixture_file("generated-source:types/test_analyzers_integration.h",
                               "types/test_analyzers_integration.h", std::move(integration_type_ids));
}

} // namespace recode::runtime::rpc::test_fixture
