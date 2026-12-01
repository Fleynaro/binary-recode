// Module purpose: Selects structure-backed functions and plans their generated-file ownership moves.
// The planner consumes bounded runtime snapshots and performs no project queries, file access, or mutation commits.
export module recode.services.source_materialization.structure_method_planner;

import recode.core;
import recode.services.source_materialization.type_rendering;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Applies deterministic source-layout policy to bounded structure-method inputs.
class StructureMethodPlanner final {
public:
    /// Returns the input indices whose first explicit parameter is a pointer to the selected structure.
    [[nodiscard]] static core::Result<std::vector<std::size_t>>
    select_candidates(const core::SourceMaterializationStructureMethodSelectionRequest& request) {
        constexpr std::size_t maximum_candidate_count{10000U};
        if (request.structure_type_id.empty() || request.maximum_candidates == 0U ||
            request.maximum_candidates > maximum_candidate_count ||
            request.candidate_functions.size() > request.maximum_candidates ||
            request.candidate_parameter_types.size() > request.maximum_candidates)
            return invalid<std::vector<std::size_t>>(
                "Structure-method candidate input exceeds its configured 10,000-record budget");

        std::unordered_set<std::string_view> pointer_type_ids;
        pointer_type_ids.reserve(request.candidate_parameter_types.size());
        for (const auto& type : request.candidate_parameter_types)
            if (type.kind == core::DataTypeKind::pointer && type.element_type == request.structure_type_id)
                pointer_type_ids.emplace(type.id);

        std::vector<std::size_t> selected;
        selected.reserve(std::min(request.candidate_functions.size(), pointer_type_ids.size()));
        for (std::size_t index{}; index < request.candidate_functions.size(); ++index) {
            const auto& function = request.candidate_functions[index];
            if (!function.signature || function.signature->parameters.empty())
                continue;
            const auto& first_parameter_type = function.signature->parameters.front().type.value();
            if (pointer_type_ids.contains(first_parameter_type))
                selected.push_back(index);
        }
        std::ranges::sort(selected, [&](std::size_t left, std::size_t right) {
            const auto& left_id = request.candidate_functions[left].key.entity.value();
            const auto& right_id = request.candidate_functions[right].key.entity.value();
            return left_id == right_id ? left < right : left_id < right_id;
        });
        return selected;
    }

    /// Creates one type declaration and matching declaration/definition roles for every unique selected function.
    [[nodiscard]] static core::Result<std::vector<core::GeneratedSourceFileMember>>
    select_members(const core::SourceMaterializationStructureMethodMemberRequest& request) {
        constexpr std::size_t maximum_function_count{9000U};
        if (request.structure_type_id.empty() || request.maximum_function_count == 0U ||
            request.maximum_function_count > maximum_function_count || request.functions.size() > request.maximum_function_count)
            return invalid<std::vector<core::GeneratedSourceFileMember>>(
                "Structure-method members exceed the configured 9,000-function budget");

        std::unordered_set<std::string_view> function_ids;
        function_ids.reserve(request.functions.size());
        std::vector<core::GeneratedSourceFileMember> members;
        members.reserve(request.functions.size() * 2U + 1U);
        members.push_back({core::GeneratedSourceEntityKind::data_type, std::string{request.structure_type_id},
                           core::GeneratedSourceEntityRole::declaration});
        for (const auto& function : request.functions) {
            const auto& id = function.key.entity.value();
            if (id.empty() || !function_ids.emplace(id).second)
                return invalid<std::vector<core::GeneratedSourceFileMember>>(
                    "Structure-method members contain an empty or duplicate function identity");
            members.push_back(
                {core::GeneratedSourceEntityKind::function, id, core::GeneratedSourceEntityRole::declaration});
            members.push_back(
                {core::GeneratedSourceEntityKind::function, id, core::GeneratedSourceEntityRole::definition});
        }
        return members;
    }

    /// Validates and normalizes an explicit relative header path, or chooses the deterministic default pair.
    [[nodiscard]] static core::Result<core::SourceMaterializationStructureMethodFilePaths>
    file_paths(const core::DataTypeDescriptor& type, std::optional<std::string_view> validated_header_path) {
        if (type.kind != core::DataTypeKind::structure)
            return invalid<core::SourceMaterializationStructureMethodFilePaths>(
                "Structure-method paths require a structure descriptor");

        std::filesystem::path header_path;
        if (validated_header_path) {
            constexpr std::size_t maximum_path_bytes{4096U};
            constexpr std::size_t maximum_path_components{128U};
            if (validated_header_path->empty() || validated_header_path->size() > maximum_path_bytes ||
                validated_header_path->find('\0') != std::string_view::npos ||
                validated_header_path->find(':') != std::string_view::npos)
                return invalid<core::SourceMaterializationStructureMethodFilePaths>(
                    "The structure-method header path is empty or exceeds its path-size budget");
            std::string normalized{*validated_header_path};
            std::ranges::replace(normalized, '\\', '/');
            const std::filesystem::path candidate{normalized};
            if (candidate.is_absolute() || candidate.has_root_name() || candidate.has_root_directory() ||
                candidate.extension() != ".h")
                return invalid<core::SourceMaterializationStructureMethodFilePaths>(
                    "The structure-method path must be a relative `.h` file");
            std::size_t component_count{};
            for (const auto& component : candidate) {
                if (++component_count > maximum_path_components)
                    return invalid<core::SourceMaterializationStructureMethodFilePaths>(
                        "The structure-method path cannot exceed 128 path components");
                if (component == "." || component == "..")
                    return invalid<core::SourceMaterializationStructureMethodFilePaths>(
                        "The structure-method path cannot contain `.` or `..` components");
            }
            header_path = candidate.lexically_normal();
        } else {
            header_path = "functions/structures";
            const auto rendered_namespace = TypeRendering::source_namespace_name(type.namespace_name);
            std::size_t begin{};
            while (begin < rendered_namespace.size()) {
                const auto separator = rendered_namespace.find("::", begin);
                const auto end = separator == std::string::npos ? rendered_namespace.size() : separator;
                header_path /= TypeRendering::source_identifier(
                    std::string_view{rendered_namespace}.substr(begin, end - begin));
                if (separator == std::string::npos)
                    break;
                begin = separator + 2U;
            }
            const auto name = TypeRendering::source_name(type);
            if (name.empty())
                return invalid<core::SourceMaterializationStructureMethodFilePaths>(
                    "The structure has no source-safe name for its generated method files");
            header_path /= name;
            header_path.replace_extension(".h");
        }

        auto implementation_path = header_path;
        implementation_path.replace_extension(".cpp");
        return core::SourceMaterializationStructureMethodFilePaths{header_path.generic_string(),
                                                                   implementation_path.generic_string()};
    }

    /// Builds all ownership changes before the runtime commits them under its project revision fence.
    [[nodiscard]] static core::Result<core::SourceMaterializationStructureMethodFilePlan>
    plan_files(const core::SourceMaterializationStructureMethodFilePlanRequest& request) {
        constexpr std::size_t maximum_function_count{9000U};
        constexpr std::size_t maximum_file_mutations{256U};
        if (request.structure_type_id.empty() || request.target_header.id.empty() ||
            request.target_header.relative_path.empty() || request.target_header.kind != core::GeneratedSourceFileKind::header ||
            request.target_implementation.id.empty() || request.target_implementation.relative_path.empty() ||
            request.target_implementation.kind != core::GeneratedSourceFileKind::implementation ||
            request.maximum_function_count == 0U || request.maximum_function_count > maximum_function_count ||
            request.maximum_file_mutations == 0U || request.maximum_file_mutations > maximum_file_mutations ||
            request.selected_function_count > request.maximum_function_count ||
            request.selected_members.size() != request.selected_function_count * 2U + 1U)
            return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                "Structure-method layout input is invalid or exceeds its configured budget");

        std::set<core::GeneratedSourceFileMember> moved_members(request.selected_members.begin(),
                                                                request.selected_members.end());
        if (moved_members.size() != request.selected_members.size() ||
            !moved_members.contains({core::GeneratedSourceEntityKind::data_type,
                                     std::string{request.structure_type_id},
                                     core::GeneratedSourceEntityRole::declaration}))
            return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                "Structure-method layout members are duplicated or omit the selected structure declaration");
        std::map<std::string_view, std::uint8_t, std::less<>> function_roles;
        for (const auto& member : request.selected_members) {
            if (member.entity_kind == core::GeneratedSourceEntityKind::data_type || member.entity_id.empty()) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::data_type ||
                    member.entity_id != request.structure_type_id ||
                    member.role != core::GeneratedSourceEntityRole::declaration)
                    return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                        "Structure-method layout contains an unrelated type member");
                continue;
            }
            if (member.entity_kind != core::GeneratedSourceEntityKind::function)
                return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                    "Structure-method layout contains a non-function, non-structure member");
            auto& roles = function_roles[member.entity_id];
            roles |= member.role == core::GeneratedSourceEntityRole::declaration ? 1U : 2U;
        }
        if (function_roles.size() != request.selected_function_count ||
            std::ranges::any_of(function_roles, [](const auto& item) { return item.second != 3U; }))
            return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                "Structure-method layout members do not contain paired function declarations and definitions");

        std::map<std::string, core::GeneratedSourceFile, std::less<>> old_files;
        for (const auto& file : request.existing_files) {
            if (file.id.empty() || file.id == request.target_header.id || file.id == request.target_implementation.id ||
                !old_files.emplace(file.id, file).second)
                return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                    "Structure-method layout contains a duplicate or target file owner");
        }

        std::map<core::GeneratedSourceFileMember, core::SourceMaterializationGeneratedSourceMemberOwner> owners;
        for (const auto& owner : request.member_owners) {
            if (owner.member.entity_id.empty() || owner.file_id.empty())
                return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                    "Structure-method ownership contains an empty member or file identity");
            const auto [position, inserted] = owners.emplace(owner.member, owner);
            if (!inserted && (position->second.file_id != owner.file_id ||
                              position->second.relative_path != owner.relative_path))
                return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                    "Structure-method ownership contains conflicting file owners");
        }

        core::SourceMaterializationStructureMethodFilePlan plan;
        auto target_header = request.target_header;
        auto target_implementation = request.target_implementation;
        plan.preflight_header = target_header;
        auto append_member = [](core::GeneratedSourceFile& file, const core::GeneratedSourceFileMember& member) {
            if (std::ranges::find(file.members, member) == file.members.end())
                file.members.push_back(member);
        };
        for (const auto& member : request.selected_members) {
            if (member.role == core::GeneratedSourceEntityRole::declaration)
                append_member(plan.preflight_header, member);
            append_member(member.role == core::GeneratedSourceEntityRole::definition ? target_implementation
                                                                                     : target_header,
                          member);
        }

        std::set<std::string, std::less<>> files_to_remove;
        for (auto& [id, file] : old_files) {
            static_cast<void>(id);
            std::erase_if(file.members, [&](const auto& member) { return moved_members.contains(member); });
            if (file.members.empty())
                files_to_remove.emplace(file.id);
            else
                plan.files_to_upsert.push_back(file);
        }

        plan.files_to_upsert.push_back(std::move(target_header));
        plan.publish_implementation = !target_implementation.members.empty();
        if (plan.publish_implementation)
            plan.files_to_upsert.push_back(std::move(target_implementation));
        else if (request.target_implementation_existed)
            files_to_remove.emplace(request.target_implementation.id);
        plan.file_ids_to_remove.assign(files_to_remove.begin(), files_to_remove.end());

        if (plan.files_to_upsert.size() + plan.file_ids_to_remove.size() > request.maximum_file_mutations)
            return invalid<core::SourceMaterializationStructureMethodFilePlan>(
                "Collecting these methods would update more than 256 generated files; no changes were made");

        const auto add_superseded_path = [&](std::string_view path) {
            if (path.empty())
                return;
            std::string normalized{path};
            std::ranges::replace(normalized, '\\', '/');
            plan.superseded_function_header_paths.emplace(std::move(normalized));
        };
        add_superseded_path(request.current_type_header_path);
        for (const auto& member : request.selected_members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::function ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                continue;
            const auto owner = owners.find(member);
            if (owner == owners.end())
                continue;
            if (owner->second.file_id == request.target_header.id) {
                add_superseded_path(request.target_header.relative_path);
                continue;
            }
            if (const auto old_file = old_files.find(owner->second.file_id); old_file != old_files.end())
                add_superseded_path(old_file->second.relative_path);
            else
                add_superseded_path(owner->second.relative_path);
        }
        return plan;
    }

private:
    template <typename T>
    [[nodiscard]] static std::unexpected<core::Error> invalid(std::string message) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, std::move(message)));
    }
};

} // namespace recode::services::source_materialization
