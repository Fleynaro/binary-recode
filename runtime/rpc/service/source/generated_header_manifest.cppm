// Module purpose: Owns deterministic generated-source inventories and their small durable reuse manifests.
// It hashes bounded project snapshots and filesystem metadata without coupling to the source RPC coordinator.
export module recode.runtime.rpc.service.source.generated_header_manifest;

import recode.core;
import recode.runtime.rpc.json;
import recode.runtime.rpc.service.source.generated_source_repository;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::object;

class GeneratedHeaderManifest final {
public:    /// Bumped whenever generated header rendering changes in a way that requires existing headers to be rewritten.
    static constexpr std::int64_t current_generated_header_renderer_version{24};

    /// Hashes the type model and lightweight metadata for every generated header without reading file contents.
    /// @param generated_root Root directory containing the generated headers.
    /// @param project_id Stable project identity for which the header set is being checked.
    /// @param source_version Project/source revision represented by the generated tree.
    /// @param files Ordered generic generated-source records and their ordered entity-role memberships.
    /// @param types Ordered canonical type descriptors whose revisions determine rendered content.
    /// @return Fingerprint only when every expected header exists, is readonly, and has readable metadata.
    [[nodiscard]] static std::optional<std::uint64_t>
    generated_header_tree_fingerprint(const std::filesystem::path& generated_root, std::string_view project_id,
                                      std::uint64_t source_version,
                                      std::span<const core::GeneratedSourceFile> files,
                                      std::span<const core::DataTypeDescriptor> types) {
        std::uint64_t fingerprint{14695981039346656037ULL};
        const auto mix_byte = [&fingerprint](unsigned char value) {
            fingerprint ^= value;
            fingerprint *= 1099511628211ULL;
        };
        const auto mix_text = [&mix_byte](std::string_view value) {
            for (const unsigned char character : value)
                mix_byte(character);
            mix_byte(0U);
        };
        const auto mix_number = [&mix_byte](std::uint64_t value) {
            for (unsigned int shift = 0U; shift < 64U; shift += 8U)
                mix_byte(static_cast<unsigned char>((value >> shift) & 0xFFU));
        };

        mix_text(project_id);
        mix_text(generated_root.generic_string());
        mix_number(source_version);
        mix_number(static_cast<std::uint64_t>(types.size()));
        std::unordered_set<std::string_view> renderable_type_ids;
        renderable_type_ids.reserve(types.size());
        for (const auto& type : types) {
            mix_text(type.id);
            mix_number(type.revision);
        // Pointer and array wrappers have no standalone generated declaration. The writer skips files
            // that contains only these rows, so the completeness check must apply the same eligibility rule.
            if (type.kind != core::DataTypeKind::pointer && type.kind != core::DataTypeKind::array)
                renderable_type_ids.insert(type.id);
        }
        mix_number(static_cast<std::uint64_t>(files.size()));
        for (const auto& file : files) {
            mix_text(file.id);
            mix_text(file.relative_path);
            mix_number(file.revision);
            mix_number(static_cast<std::uint64_t>(file.kind));
            mix_number(static_cast<std::uint64_t>(file.order_mode));
            mix_text(file.sort_key);
            mix_number(file.group_by_namespace ? 1U : 0U);
            mix_number(static_cast<std::uint64_t>(file.namespace_order.size()));
            for (const auto& name_space : file.namespace_order)
                mix_text(name_space);
            mix_number(static_cast<std::uint64_t>(file.members.size()));
            bool has_renderable_type{};
            for (const auto& member : file.members) {
                mix_number(static_cast<std::uint64_t>(member.entity_kind));
                mix_text(member.entity_id);
                mix_number(static_cast<std::uint64_t>(member.role));
                if (member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                    member.role == core::GeneratedSourceEntityRole::declaration &&
                    renderable_type_ids.contains(member.entity_id))
                    has_renderable_type = true;
            }
            if (!has_renderable_type)
                continue;

            std::error_code error;
            const std::filesystem::directory_entry entry{generated_root / file.relative_path, error};
            if (error)
                return std::nullopt;
            const auto file_status = entry.status(error);
            if (error || !std::filesystem::is_regular_file(file_status))
                return std::nullopt;
            constexpr auto writable_permissions = std::filesystem::perms::owner_write |
                                                  std::filesystem::perms::group_write |
                                                  std::filesystem::perms::others_write;
            const auto permissions = file_status.permissions();
            if ((permissions & writable_permissions) != std::filesystem::perms::none)
                return std::nullopt;
            const auto file_size = entry.file_size(error);
            if (error)
                return std::nullopt;
            const auto modified_time = entry.last_write_time(error);
            if (error)
                return std::nullopt;
            mix_number(static_cast<std::uint64_t>(file_size));
            mix_number(static_cast<std::uint64_t>(modified_time.time_since_epoch().count()));
            mix_number(static_cast<std::uint64_t>(permissions));
        }
        return fingerprint;
    }

    /// Describes the generated header files on disk without loading their contents into memory.
    struct GeneratedHeaderInventorySignature final {
        /// Stable rolling hash of generated-source header paths and filesystem metadata.
        std::uint64_t fingerprint{};
        /// Number of generated headers plus the shared global header.
        std::size_t file_count{};
    };

    /// Builds a bounded-memory inventory signature for previously published generated headers.
    /// @param generated_root Project `recode/` directory containing `types/` and `globals/default.h`.
    /// @return Signature when the existing inventory is complete and readonly; otherwise no reusable inventory.
    [[nodiscard]] static std::optional<GeneratedHeaderInventorySignature>
    generated_header_inventory_signature(const std::filesystem::path& generated_root) {
        GeneratedHeaderInventorySignature result;
        result.fingerprint = 14695981039346656037ULL;
        const auto mix_byte = [&result](unsigned char value) {
            result.fingerprint ^= value;
            result.fingerprint *= 1099511628211ULL;
        };
        const auto mix_text = [&mix_byte](std::string_view value) {
            for (const unsigned char character : value)
                mix_byte(character);
            mix_byte(0U);
        };
        const auto mix_number = [&mix_byte](std::uint64_t value) {
            for (unsigned int shift = 0U; shift < 64U; shift += 8U)
                mix_byte(static_cast<unsigned char>((value >> shift) & 0xFFU));
        };
        mix_text(generated_root.generic_string());

        constexpr auto writable_permissions = std::filesystem::perms::owner_write |
                                              std::filesystem::perms::group_write |
                                              std::filesystem::perms::others_write;
        const auto add_file = [&](const std::filesystem::path& path) -> bool {
            std::error_code error;
            const auto status = std::filesystem::symlink_status(path, error);
            if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_regular_file(status) ||
                (status.permissions() & writable_permissions) != std::filesystem::perms::none)
                return false;
            const auto file_size = std::filesystem::file_size(path, error);
            if (error)
                return false;
            const auto modified_time = std::filesystem::last_write_time(path, error);
            if (error)
                return false;
            const auto relative_path = path.lexically_relative(generated_root);
            if (relative_path.empty())
                return false;
            mix_text(relative_path.generic_string());
            mix_number(static_cast<std::uint64_t>(file_size));
            mix_number(static_cast<std::uint64_t>(modified_time.time_since_epoch().count()));
            mix_number(static_cast<std::uint64_t>(status.permissions()));
            ++result.file_count;
            return true;
        };

        const auto types_root = generated_root / "types";
        std::error_code directory_error;
        const bool types_exist = std::filesystem::exists(types_root, directory_error);
        if (directory_error)
            return std::nullopt;
        if (types_exist) {
            if (!std::filesystem::is_directory(types_root, directory_error) || directory_error)
                return std::nullopt;
            std::filesystem::recursive_directory_iterator iterator{
                types_root, std::filesystem::directory_options::skip_permission_denied, directory_error};
            if (directory_error)
                return std::nullopt;
            const std::filesystem::recursive_directory_iterator end;
            while (iterator != end) {
                const auto path = iterator->path();
                std::error_code status_error;
                const auto status = iterator->symlink_status(status_error);
                if (status_error)
                    return std::nullopt;
                if (std::filesystem::is_symlink(status)) {
                    if (std::filesystem::is_directory(status))
                        iterator.disable_recursion_pending();
                } else if (std::filesystem::is_regular_file(status) && path.extension() == ".h" && !add_file(path)) {
                    return std::nullopt;
                }
                iterator.increment(directory_error);
                if (directory_error)
                    return std::nullopt;
            }
        }
        if (!add_file(generated_root / GeneratedSourceRepository::global_header_relative_path()))
            return std::nullopt;
        return result;
    }

    /// Reuses a durable header inventory only when the renderer version, source revision, and files still match.
    /// @param project_root Absolute root of the project being opened.
    /// @param project_id Stable identity of the project owning the generated sources.
    /// @param source_version Canonical/source-overlay revision represented by the headers.
    /// @return Persisted model fingerprint when the file inventory is complete and unchanged.
    [[nodiscard]] static std::optional<std::uint64_t>
    reusable_generated_header_fingerprint(const std::filesystem::path& project_root, std::string_view project_id,
                                     std::uint64_t source_version, std::uint32_t target_pointer_size,
                                     std::uint32_t target_wchar_size) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-source-headers.json";
        std::error_code error;
        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 4U * 1024U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_renderer_version = marker.find("rendererVersion");
            const auto* stored_pointer_size = marker.find("targetPointerSize");
            const auto* stored_wchar_size = marker.find("targetWcharSize");
            const auto* stored_type_fingerprint = marker.find("generatedHeaderFingerprint");
            const auto* stored_inventory_fingerprint = marker.find("inventoryFingerprint");
            const auto* stored_file_count = marker.find("fileCount");
            if (schema == nullptr || !schema->is_integer() || schema->integer() != 3 || stored_project == nullptr ||
                !stored_project->is_string() || stored_project->string() != project_id || stored_root == nullptr ||
                !stored_root->is_string() || stored_root->string() != project_root.generic_string() ||
                stored_source_version == nullptr || !stored_source_version->is_string() ||
                stored_source_version->string() != std::to_string(source_version) ||
                stored_renderer_version == nullptr || !stored_renderer_version->is_integer() ||
                stored_renderer_version->integer() != current_generated_header_renderer_version ||
                stored_pointer_size == nullptr || !stored_pointer_size->is_integer() ||
                stored_pointer_size->integer() != target_pointer_size || stored_wchar_size == nullptr ||
                !stored_wchar_size->is_integer() || stored_wchar_size->integer() != target_wchar_size ||
                stored_type_fingerprint == nullptr || !stored_type_fingerprint->is_string() ||
                stored_inventory_fingerprint == nullptr || !stored_inventory_fingerprint->is_string() ||
                stored_file_count == nullptr || !stored_file_count->is_integer() || stored_file_count->integer() < 1)
                return std::nullopt;
            std::uint64_t expected_inventory_fingerprint{};
            std::uint64_t type_fingerprint{};
            const auto [inventory_end, inventory_error] = std::from_chars(
                stored_inventory_fingerprint->string().data(),
                stored_inventory_fingerprint->string().data() + stored_inventory_fingerprint->string().size(),
                expected_inventory_fingerprint);
            const auto [type_end, type_error] = std::from_chars(
                stored_type_fingerprint->string().data(),
                stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size(), type_fingerprint);
            if (inventory_error != std::errc{} ||
                inventory_end !=
                    stored_inventory_fingerprint->string().data() + stored_inventory_fingerprint->string().size() ||
                type_error != std::errc{} ||
                type_end != stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size())
                return std::nullopt;
            const auto inventory = generated_header_inventory_signature(project_root / "recode");
            if (!inventory || inventory->fingerprint != expected_inventory_fingerprint ||
                inventory->file_count != static_cast<std::size_t>(stored_file_count->integer()))
                return std::nullopt;
            return type_fingerprint;
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Persists the current generated-header inventory after a successful full publication.
    /// @return Success when the small private manifest was written, false when the optional cache could not be stored.
    [[nodiscard]] static bool persist_generated_header_manifest(const std::filesystem::path& project_root,
                                                           std::string_view project_id, std::uint64_t source_version,
                                                           std::uint64_t generated_header_fingerprint,
                                                           const GeneratedHeaderInventorySignature& inventory,
                                                           std::uint32_t target_pointer_size,
                                                           std::uint32_t target_wchar_size) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-source-headers.json";
        const auto marker = object({{"schemaVersion", std::int64_t{3}},
                                    {"projectId", std::string{project_id}},
                                    {"projectRoot", project_root.generic_string()},
                                    {"sourceVersion", std::to_string(source_version)},
                                    {"rendererVersion", current_generated_header_renderer_version},
                                    {"targetPointerSize", static_cast<std::int64_t>(target_pointer_size)},
                                    {"targetWcharSize", static_cast<std::int64_t>(target_wchar_size)},
                                    {"generatedHeaderFingerprint", std::to_string(generated_header_fingerprint)},
                                    {"inventoryFingerprint", std::to_string(inventory.fingerprint)},
                                    {"fileCount", static_cast<std::int64_t>(inventory.file_count)}});
        try {
            std::error_code write_error;
            GeneratedSourceRepository::write_generated(marker_path, marker.stringify(), write_error);
            return !write_error;
        } catch (...) {
            return false;
        }
    }

    /// Returns a deterministic identity for all currently materialized global header shards.
    /// The directory is intentionally small because default shards are capped at 1000 declarations each.
    [[nodiscard]] static std::optional<std::pair<std::uint64_t, std::size_t>>
    generated_global_header_inventory_signature(const std::filesystem::path& generated_root) {
        const auto globals_root = generated_root / "globals";
        std::error_code error;
        if (!std::filesystem::is_directory(globals_root, error) || error)
            return std::nullopt;
        std::vector<std::tuple<std::string, std::uintmax_t, std::int64_t>> generated_global_files;
        for (std::filesystem::recursive_directory_iterator iterator{globals_root, error}, end;
             !error && iterator != end; iterator.increment(error)) {
            if (!iterator->is_regular_file(error) || error)
                continue;
            const auto relative_path =
                std::filesystem::relative(iterator->path(), globals_root, error).generic_string();
            if (error)
                return std::nullopt;
            const auto is_header = iterator->path().extension() == ".h";
            const auto is_definition = iterator->path().extension() == ".cpp" &&
                                       relative_path.starts_with("definitions/");
            if (!is_header && !is_definition)
                continue;
            const auto status = iterator->symlink_status(error);
            if (error || std::filesystem::is_symlink(status))
                return std::nullopt;
            const auto size = iterator->file_size(error);
            if (error)
                return std::nullopt;
            const auto modified = iterator->last_write_time(error);
            if (error)
                return std::nullopt;
            generated_global_files.emplace_back(
                std::filesystem::relative(iterator->path(), generated_root, error).generic_string(), size,
                modified.time_since_epoch().count());
            if (error)
                return std::nullopt;
        }
        if (error || generated_global_files.empty())
            return std::nullopt;
        std::ranges::sort(generated_global_files);
        std::uint64_t fingerprint{14695981039346656037ULL};
        const auto append = [&](std::string_view value) {
            for (const auto byte : value) {
                fingerprint ^= static_cast<unsigned char>(byte);
                fingerprint *= 1099511628211ULL;
            }
            fingerprint ^= 0xffU;
            fingerprint *= 1099511628211ULL;
        };
        for (const auto& [path, size, modified] : generated_global_files) {
            append(path);
            append(std::to_string(size));
            append(std::to_string(modified));
        }
        return std::pair{fingerprint, generated_global_files.size()};
    }

    /// Reuses the global header shards only when their project revision and on-disk identity match the manifest.
    /// Generator schema advances independently of project source revisions so semantic rendering changes republish it.
    /// @param project_root Absolute root of the project owning the generated sources.
    /// @param project_id Stable project identity.
    /// @param source_version Canonical/source-overlay revision represented by the header.
    /// @return The generated declaration count when the header is current; otherwise no value.
    [[nodiscard]] static std::optional<std::size_t>
    reusable_global_header_manifest(const std::filesystem::path& project_root, std::string_view project_id,
                                    std::uint64_t source_version) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-global-header.json";
        const auto header_path =
            project_root / "recode" / GeneratedSourceRepository::global_header_relative_path();
        std::error_code error;
        const auto header_status = std::filesystem::symlink_status(header_path, error);
        if (error || std::filesystem::is_symlink(header_status) || !std::filesystem::is_regular_file(header_status))
            return std::nullopt;
        const auto header_size = std::filesystem::file_size(header_path, error);
        if (error)
            return std::nullopt;
        const auto header_modified = std::filesystem::last_write_time(header_path, error);
        if (error)
            return std::nullopt;
        const auto inventory = generated_global_header_inventory_signature(project_root / "recode");
        if (!inventory)
            return std::nullopt;

        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 64U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_header_size = marker.find("headerSize");
            const auto* stored_header_modified = marker.find("headerModified");
            const auto* stored_global_count = marker.find("globalCount");
            const auto* stored_inventory_fingerprint = marker.find("inventoryFingerprint");
            const auto* stored_file_count = marker.find("fileCount");
            if (schema == nullptr || !schema->is_integer() ||
                schema->integer() != generated_global_header_manifest_schema_version || stored_project == nullptr ||
                !stored_project->is_string() || stored_project->string() != project_id || stored_root == nullptr ||
                !stored_root->is_string() || stored_root->string() != project_root.generic_string() ||
                stored_source_version == nullptr || !stored_source_version->is_string() ||
                stored_source_version->string() != std::to_string(source_version) || stored_header_size == nullptr ||
                !stored_header_size->is_string() || stored_header_size->string() != std::to_string(header_size) ||
                stored_header_modified == nullptr || !stored_header_modified->is_string() ||
                stored_header_modified->string() != std::to_string(header_modified.time_since_epoch().count()) ||
                stored_global_count == nullptr || !stored_global_count->is_integer() ||
                stored_global_count->integer() < 0 || stored_inventory_fingerprint == nullptr ||
                !stored_inventory_fingerprint->is_string() ||
                stored_inventory_fingerprint->string() != std::to_string(inventory->first) ||
                stored_file_count == nullptr || !stored_file_count->is_integer() ||
                stored_file_count->integer() != static_cast<std::int64_t>(inventory->second))
                return std::nullopt;
            const auto global_count = static_cast<std::size_t>(stored_global_count->integer());
            if (global_count != 0U) {
                const auto definition_path =
                    project_root / "recode" / core::generated_global_definition_relative_path(
                                                    GeneratedSourceRepository::global_header_relative_path()
                                                        .generic_string());
                error.clear();
                const auto definition_status = std::filesystem::symlink_status(definition_path, error);
                if (error || std::filesystem::is_symlink(definition_status) ||
                    !std::filesystem::is_regular_file(definition_status))
                    return std::nullopt;
            }
            return global_count;
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Reuses generated-source manifests whose per-file publications are covered by the durable source-file index.
    /// The shared manifest can be older than the latest file revision after an unrelated targeted edit.
    [[nodiscard]] static std::optional<std::uint64_t>
    reusable_generated_header_fingerprint_from_source_index(const std::filesystem::path& project_root,
                                                       std::string_view project_id,
                                                       std::uint64_t latest_source_file_revision,
                                                       std::uint32_t target_pointer_size,
                                                       std::uint32_t target_wchar_size) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-source-headers.json";
        std::error_code error;
        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 4U * 1024U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_renderer_version = marker.find("rendererVersion");
            const auto* stored_pointer_size = marker.find("targetPointerSize");
            const auto* stored_wchar_size = marker.find("targetWcharSize");
            const auto* stored_type_fingerprint = marker.find("generatedHeaderFingerprint");
            const auto* stored_file_count = marker.find("fileCount");
            std::uint64_t marker_source_revision{};
            if (stored_source_version == nullptr || !stored_source_version->is_string())
                return std::nullopt;
            const auto [revision_end, revision_error] = std::from_chars(
                stored_source_version->string().data(),
                stored_source_version->string().data() + stored_source_version->string().size(),
                marker_source_revision);
            if (revision_error != std::errc{} ||
                revision_end != stored_source_version->string().data() + stored_source_version->string().size() ||
                marker_source_revision > latest_source_file_revision || schema == nullptr || !schema->is_integer() ||
                schema->integer() != 3 || stored_project == nullptr || !stored_project->is_string() ||
                stored_project->string() != project_id || stored_root == nullptr || !stored_root->is_string() ||
                stored_root->string() != project_root.generic_string() || stored_renderer_version == nullptr ||
                !stored_renderer_version->is_integer() ||
                stored_renderer_version->integer() != current_generated_header_renderer_version ||
                stored_pointer_size == nullptr || !stored_pointer_size->is_integer() ||
                stored_pointer_size->integer() != target_pointer_size || stored_wchar_size == nullptr ||
                !stored_wchar_size->is_integer() || stored_wchar_size->integer() != target_wchar_size ||
                stored_type_fingerprint == nullptr || !stored_type_fingerprint->is_string() ||
                stored_file_count == nullptr || !stored_file_count->is_integer() || stored_file_count->integer() < 1)
                return std::nullopt;
            std::uint64_t type_fingerprint{};
            const auto [fingerprint_end, fingerprint_error] = std::from_chars(
                stored_type_fingerprint->string().data(),
                stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size(), type_fingerprint);
            if (fingerprint_error != std::errc{} ||
                fingerprint_end !=
                    stored_type_fingerprint->string().data() + stored_type_fingerprint->string().size())
                return std::nullopt;
            return type_fingerprint;
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Reuses global-header metadata from the durable source-file ledger without scanning generated shards.
    [[nodiscard]] static std::optional<std::size_t>
    reusable_global_header_manifest_from_source_index(const std::filesystem::path& project_root,
                                                      std::string_view project_id,
                                                      std::uint64_t latest_source_file_revision) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-global-header.json";
        const auto header_path = project_root / "recode" / GeneratedSourceRepository::global_header_relative_path();
        std::error_code error;
        const auto header_status = std::filesystem::symlink_status(header_path, error);
        if (error || std::filesystem::is_symlink(header_status) || !std::filesystem::is_regular_file(header_status))
            return std::nullopt;
        const auto marker_size = std::filesystem::file_size(marker_path, error);
        if (error || marker_size > 64U * 1024U)
            return std::nullopt;
        std::ifstream marker_input(marker_path, std::ios::binary);
        if (!marker_input)
            return std::nullopt;
        const std::string contents{std::istreambuf_iterator<char>{marker_input}, std::istreambuf_iterator<char>{}};
        try {
            const auto marker = JsonValue::parse(contents);
            if (!marker.is_object())
                return std::nullopt;
            const auto* schema = marker.find("schemaVersion");
            const auto* stored_project = marker.find("projectId");
            const auto* stored_root = marker.find("projectRoot");
            const auto* stored_source_version = marker.find("sourceVersion");
            const auto* stored_global_count = marker.find("globalCount");
            std::uint64_t marker_source_revision{};
            if (stored_source_version == nullptr || !stored_source_version->is_string())
                return std::nullopt;
            const auto [revision_end, revision_error] = std::from_chars(
                stored_source_version->string().data(),
                stored_source_version->string().data() + stored_source_version->string().size(),
                marker_source_revision);
            if (revision_error != std::errc{} ||
                revision_end != stored_source_version->string().data() + stored_source_version->string().size() ||
                marker_source_revision > latest_source_file_revision || schema == nullptr || !schema->is_integer() ||
                schema->integer() != generated_global_header_manifest_schema_version || stored_project == nullptr ||
                !stored_project->is_string() || stored_project->string() != project_id || stored_root == nullptr ||
                !stored_root->is_string() || stored_root->string() != project_root.generic_string() ||
                stored_global_count == nullptr || !stored_global_count->is_integer() ||
                stored_global_count->integer() < 0)
                return std::nullopt;
            const auto global_count = static_cast<std::size_t>(stored_global_count->integer());
            if (global_count != 0U) {
                const auto definition_path =
                    project_root / "recode" / core::generated_global_definition_relative_path(
                                                    GeneratedSourceRepository::global_header_relative_path()
                                                        .generic_string());
                error.clear();
                const auto definition_status = std::filesystem::symlink_status(definition_path, error);
                if (error || std::filesystem::is_symlink(definition_status) ||
                    !std::filesystem::is_regular_file(definition_status))
                    return std::nullopt;
            }
            return global_count;
        } catch (...) {
            return std::nullopt;
        }
    }

    /// Persists the source revision and filesystem identity for a successfully written global header.
    /// @return True when the optional manifest was stored successfully.
    [[nodiscard]] static bool persist_global_header_manifest(const std::filesystem::path& project_root,
                                                             std::string_view project_id, std::uint64_t source_version,
                                                             std::size_t global_count) {
        const auto marker_path = project_root / ".recode" / "runtime" / "generated-global-header.json";
        const auto header_path =
            project_root / "recode" / GeneratedSourceRepository::global_header_relative_path();
        std::error_code error;
        const auto header_size = std::filesystem::file_size(header_path, error);
        if (error)
            return false;
        const auto header_modified = std::filesystem::last_write_time(header_path, error);
        if (error)
            return false;
        const auto inventory = generated_global_header_inventory_signature(project_root / "recode");
        if (!inventory)
            return false;
        const auto marker = object({{"schemaVersion", generated_global_header_manifest_schema_version},
                                    {"projectId", std::string{project_id}},
                                    {"projectRoot", project_root.generic_string()},
                                    {"sourceVersion", std::to_string(source_version)},
                                    {"headerSize", std::to_string(header_size)},
                                    {"headerModified", std::to_string(header_modified.time_since_epoch().count())},
                                    {"inventoryFingerprint", std::to_string(inventory->first)},
                                    {"fileCount", static_cast<std::int64_t>(inventory->second)},
                                    {"globalCount", static_cast<std::int64_t>(global_count)}});
        try {
            std::error_code write_error;
            GeneratedSourceRepository::write_generated(marker_path, marker.stringify(), write_error);
            return !write_error;
        } catch (...) {
            return false;
        }
    }

    /// Versioned identity for the generated global-header cache manifest.
    static constexpr std::int64_t generated_global_header_manifest_schema_version{13};
};

} // namespace recode::runtime::rpc::service::source
