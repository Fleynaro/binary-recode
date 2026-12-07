// Module purpose: Renders deterministic canonical C++ text for generated types, globals, and function declarations.
// It separates source formatting from RPC routing and project ownership, while keeping generated function headers
// compilable and read-only for consumers such as runtime patches.
export module recode.services.source_materialization.text_builder;

import recode.core;
import recode.core.generated_global_symbol;
import recode.services.source_materialization.type_rendering;
import recode.services.source_materialization.source_text_rewriter;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Supplies short-lived canonical type lookups and rendering callbacks to generated text algorithms.
struct GeneratedSourceTextContext final {
    /// Generic physical files that contain the selected type declarations and their dependencies.
    std::vector<core::GeneratedSourceFile> generated_source_files;
    /// Pointer width of the target architecture, used when imported pointer descriptors omit their size.
    std::uint32_t target_pointer_size{};
    /// Native target compiler wchar_t width, used when imported built-in descriptors report a different size.
    std::uint32_t target_wchar_size{};
    /// User-defined p-code operation names from the active project's compiled SLEIGH specification.
    std::vector<std::string> builtin_user_operation_names;
    /// Fast identity-to-header lookup built once so one-header-per-type projects do not scan the full catalog per edge.
    std::unordered_map<std::string, std::string> type_source_paths_by_id;
    /// Sparse namespace paths captured for this renderer's pinned project revision.
    std::shared_ptr<const core::NamespacePathMappingIndex> namespace_path_mappings;
    /// Cross-header dependencies omitted to break include cycles, keyed by owning header then dependency header.
    std::unordered_map<std::string, std::unordered_set<std::string>> omitted_header_dependencies;
    /// Cyclic generated headers grouped by a stable component identity for include-order-safe inline definitions.
    const std::unordered_map<std::string, std::size_t>* cyclic_header_component_by_path{};
    /// Maps only exact namespace/type collisions using the current project's indexed type-name lookup.
    std::function<std::string(std::string_view)> source_namespace_name;
    /// Resolves a recovered type name after stable project-wide collision suffixes have been assigned.
    std::function<std::string(const core::DataTypeDescriptor&)> source_type_name;
    /// Callback that resolves a data-type identity to a descriptor borrowed from the active query snapshot.
    /// Returned pointers stay valid only while the snapshot or renderer-owned lookup cache remains alive.
    std::function<const core::DataTypeDescriptor*(std::string_view)> find_type;
    /// Callback that resolves the source-language spelling of a data type.
    std::function<std::string(std::string_view)> source_type_spelling;
    /// Resolves a stable type identity or an exact emitted type spelling to a descriptor identity.
    std::function<std::string(std::string_view)> member_mapping_type_id;
    /// Callback that builds a declaration for the selected data type.
    std::function<std::string(std::string_view, std::string)> source_type_declaration;
    /// Callback that resolves one type's generated header through its stable file identity.
    std::function<std::optional<std::string>(std::string_view)> find_type_source_path;
    /// Callback that resolves a named project type's generated header when native source retained only its spelling.
    std::function<std::optional<std::string>(std::string_view)> find_type_source_path_by_source_name;
    /// Callback that identifies string-backed storage so complete bytes can be emitted as literals when available.
    std::function<bool(std::string_view, std::uint64_t)> is_string_data_at_address;
};

/// Bounded render-time plan for cross-header dependencies in strongly connected type-header components.
struct GeneratedTypeDependencyPlan final {
    /// Real dependency edges omitted to give each cyclic component a deterministic acyclic include order.
    std::unordered_map<std::string, std::unordered_set<std::string>> omitted_dependencies;
    /// Header-to-component map for cyclic strongly connected components.
    std::unordered_map<std::string, std::size_t> cyclic_header_component_by_path;
};

/// Produces deterministic C++ text for file members, including type declarations and global declarations.
class GeneratedSourceTextBuilder final {
public:
    /// Resolves one type name using the shared project collision map when the caller prepared one.
    [[nodiscard]] static std::string source_type_name(const GeneratedSourceTextContext& context,
                                                      const core::DataTypeDescriptor& type) {
        return TypeRendering::source_name(type, context.source_type_name);
    }

    /// Builds the type-to-path index from the shared physical file membership records.
    /// @param files Generic files with declaration members for the selected type closure.
    /// @return Owning map from stable data-type identity to project-relative header path.
    [[nodiscard]] static std::unordered_map<std::string, std::string>
    index_type_source_paths(std::span<const core::GeneratedSourceFile> files) {
        std::size_t membership_count{};
        for (const auto& file : files)
            membership_count += file.members.size();
        std::unordered_map<std::string, std::string> paths;
        paths.reserve(membership_count);
        for (const auto& file : files)
            for (const auto& member : file.members)
                if (member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                    member.role == core::GeneratedSourceEntityRole::declaration)
                    paths.try_emplace(member.entity_id, file.relative_path);
        return paths;
    }

    /// Returns whether a structure is a vtable whose virtual-function signatures should stay beside its fields.
    /// @param type Candidate structure from a generated type catalog.
    [[nodiscard]] static bool is_vtable_structure(const core::DataTypeDescriptor& type) {
        if (type.kind != core::DataTypeKind::structure)
            return false;
        if (type.name.ends_with("_vftable"))
            return true;
        return std::ranges::any_of(type.fields, [](const auto& field) {
            return field.name.starts_with("vfunction") || field.comment.find("virtual function") != std::string::npos;
        });
    }

    /// Finds declarations that a generated header must inline to keep by-value layouts valid across include cycles.
    /// The walk follows only dependencies reachable by value from selected owners and preserves cycle exclusions.
    /// Callers use this bounded set to fetch member descriptors for inline aggregates without expanding every
    /// referenced structure in the project.
    [[nodiscard]] static std::vector<std::string>
    cycle_inline_type_ids(std::span<const core::DataTypeDescriptor> owner_types, std::string_view relative_path,
                          const GeneratedSourceTextContext& context) {
        const auto current_path = std::filesystem::path{relative_path}.generic_string();
        const auto dependency_is_omitted = [&](std::string_view dependency_path) {
            const auto owner = context.omitted_header_dependencies.find(current_path);
            return owner != context.omitted_header_dependencies.end() &&
                   owner->second.contains(std::filesystem::path{dependency_path}.generic_string());
        };
        const auto dependency_is_in_cyclic_component = [&](std::string_view dependency_path) {
            if (context.cyclic_header_component_by_path == nullptr)
                return false;
            const auto owner = context.cyclic_header_component_by_path->find(current_path);
            const auto dependency = context.cyclic_header_component_by_path->find(
                std::filesystem::path{dependency_path}.generic_string());
            return owner != context.cyclic_header_component_by_path->end() &&
                   dependency != context.cyclic_header_component_by_path->end() && owner->second == dependency->second;
        };
        std::set<std::string> local_type_ids;
        for (const auto& type : owner_types)
            local_type_ids.emplace(type.id);
        std::vector<std::string> active_inline_dependencies;
        std::set<std::string> cyclic_inline_dependencies;
        std::set<std::string> cycle_inline_dependency_ids;
        std::vector<std::string> cycle_inline_dependency_order;
        const auto add_inline_cycle_dependency = [&](const auto& self, std::string_view id,
                                                     bool inspect_dependency_closure) -> void {
            const auto* dependency = context.find_type ? context.find_type(id) : nullptr;
            if (dependency == nullptr)
                return;
            if (dependency->kind == core::DataTypeKind::pointer)
                return;
            if (dependency->kind == core::DataTypeKind::array) {
                // The element type still has to be declared for a zero-length flexible-array member.
                self(self, dependency->element_type, inspect_dependency_closure);
                return;
            }
            const bool aggregate = dependency->kind == core::DataTypeKind::structure ||
                                   dependency->kind == core::DataTypeKind::union_type;
            const bool declarable = aggregate || dependency->kind == core::DataTypeKind::enumeration ||
                                    dependency->kind == core::DataTypeKind::typedef_type ||
                                    dependency->kind == core::DataTypeKind::unknown ||
                                    dependency->kind == core::DataTypeKind::boolean ||
                                    dependency->kind == core::DataTypeKind::signed_integer ||
                                    dependency->kind == core::DataTypeKind::unsigned_integer ||
                                    dependency->kind == core::DataTypeKind::floating_point;
            if (!declarable)
                return;
            const auto active = std::ranges::find(active_inline_dependencies, dependency->id);
            if (active != active_inline_dependencies.end()) {
                cyclic_inline_dependencies.insert(active, active_inline_dependencies.end());
                return;
            }
            const auto path = type_source_path(context, dependency->id);
            if (!path)
                return;
            const bool omitted = dependency_is_omitted(*path);
            const bool cyclic_dependency = dependency_is_in_cyclic_component(*path);
            // A pointer typedef can be expanded at its use site without the pointee definition. Keeping a
            // second local declaration for that alias prevents the renderer from using the available forward
            // declaration directly and can make the field depend on a declaration that is not needed by value.
            const auto is_pointer_alias = [&] {
                if (dependency->kind != core::DataTypeKind::typedef_type)
                    return false;
                std::set<std::string> visited;
                auto target_id = dependency->element_type;
                while (!target_id.empty() && visited.emplace(target_id).second) {
                    const auto* target = context.find_type ? context.find_type(target_id) : nullptr;
                    if (!target)
                        return false;
                    if (target->kind == core::DataTypeKind::pointer)
                        return true;
                    if (target->kind != core::DataTypeKind::typedef_type)
                        return false;
                    target_id = target->element_type;
                }
                return false;
            }();
            const bool is_inline_candidate = (omitted || cyclic_dependency) && !is_pointer_alias &&
                                             !local_type_ids.contains(dependency->id);
            if (!inspect_dependency_closure && !omitted && !cyclic_dependency)
                return;
            active_inline_dependencies.push_back(dependency->id);
            if (aggregate)
                for (const auto& field : dependency->fields)
                    if (field.bit_size == 0U)
                        self(self, field.type_id, true);
            else if (dependency->kind == core::DataTypeKind::typedef_type && !dependency->element_type.empty())
                self(self, dependency->element_type, true);
            active_inline_dependencies.pop_back();
            if (is_inline_candidate && cycle_inline_dependency_ids.emplace(dependency->id).second)
                cycle_inline_dependency_order.push_back(dependency->id);
        };
        for (const auto& type : owner_types) {
            active_inline_dependencies.push_back(type.id);
            for (const auto& field : type.fields)
                if (field.bit_size == 0U)
                    add_inline_cycle_dependency(add_inline_cycle_dependency, field.type_id, false);
            active_inline_dependencies.pop_back();
        }

        std::vector<std::string> result;
        result.reserve(cycle_inline_dependency_order.size());
        for (const auto& dependency_id : cycle_inline_dependency_order)
            if (!cyclic_inline_dependencies.contains(dependency_id) && !local_type_ids.contains(dependency_id))
                result.push_back(dependency_id);
        return result;
    }

    /// Finds a deterministic subset of real cross-header edges to omit so every generated type include graph is a DAG.
    /// Only selected edges inside cyclic components are omitted; by-value members retain their recovered types by
    /// inlining the needed declarations. The plan retains O(headers + dependency edges) data, including for large cycles.
    /// @param files Generic physical file records for the generated project headers.
    /// @param types The selected type closure represented by those bindings.
    /// @return Owning header to dependency headers whose includes would close a cycle.
    [[nodiscard]] static GeneratedTypeDependencyPlan
    index_cyclic_type_dependencies(std::span<const core::GeneratedSourceFile> files,
                                   std::span<const core::DataTypeDescriptor> types) {
        const auto paths_by_id = index_type_source_paths(files);
        return index_cyclic_type_dependencies(files, types, paths_by_id);
    }

    /// Follows the same imported aliases that inline callback declarations expand in their source spelling.
    template <typename FindType>
    [[nodiscard]] static std::string_view callback_signature_dependency(std::string_view id,
                                                                         const FindType& find_type) {
        const auto original_id = id;
        for (std::size_t depth{}; depth < 32U; ++depth) {
            const auto* type = find_type(id);
            if (type == nullptr || type->kind != core::DataTypeKind::typedef_type || type->element_type.empty() ||
                !type->source_archive || *type->source_archive != "ghidra.gzf")
                return id;
            id = type->element_type;
        }
        return original_id;
    }

    /// Reuses the path index already prepared by a shared-header rendering pass.
    /// @param files Generic physical file records for generated project headers.
    /// @param types The selected type closure represented by those bindings.
    /// @param paths_by_id Existing stable type identity to header-path index.
    /// @return Owning header to the small set of dependency edges omitted to break cycles.
    [[nodiscard]] static GeneratedTypeDependencyPlan
    index_cyclic_type_dependencies(std::span<const core::GeneratedSourceFile> files,
                                   std::span<const core::DataTypeDescriptor> types,
                                   const std::unordered_map<std::string, std::string>& paths_by_id) {
        std::vector<std::string> file_paths;
        file_paths.reserve(files.size());
        for (const auto& file : files)
            if (!file.relative_path.empty())
                file_paths.push_back(std::filesystem::path{file.relative_path}.generic_string());
        std::ranges::sort(file_paths);
        const auto unique_paths = std::ranges::unique(file_paths);
        file_paths.erase(unique_paths.begin(), unique_paths.end());
        std::unordered_map<std::string, std::size_t> file_indices;
        file_indices.reserve(file_paths.size());
        for (std::size_t index{}; index < file_paths.size(); ++index)
            file_indices.emplace(file_paths[index], index);

        std::unordered_map<std::string, const core::DataTypeDescriptor*> types_by_id;
        types_by_id.reserve(types.size());
        for (const auto& type : types)
            types_by_id.try_emplace(type.id, std::addressof(type));
        const auto find_type = [&types_by_id](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto type = types_by_id.find(std::string{id});
            return type != types_by_id.end() ? type->second : nullptr;
        };

        const auto function_prototype_type = [&](std::string_view type_id) -> const core::DataTypeDescriptor* {
            std::unordered_set<std::string> visited;
            auto current_id = std::string{type_id};
            while (visited.emplace(current_id).second) {
                const auto current = types_by_id.find(current_id);
                if (current == types_by_id.end())
                    return nullptr;
                const auto& candidate = *current->second;
                if (candidate.kind == core::DataTypeKind::function_definition)
                    return std::addressof(candidate);
                if ((candidate.kind != core::DataTypeKind::pointer &&
                     candidate.kind != core::DataTypeKind::typedef_type) ||
                    candidate.element_type.empty())
                    return nullptr;
                current_id = candidate.element_type;
            }
            return nullptr;
        };

        std::vector<std::vector<std::size_t>> dependencies(file_paths.size());
        std::vector<std::vector<std::size_t>> layout_dependencies(file_paths.size());
        for (const auto& file : files) {
            if (file.relative_path.empty())
                continue;
            const auto owner_key = std::filesystem::path{file.relative_path}.generic_string();
            const auto owner = file_indices.find(owner_key);
            if (owner == file_indices.end())
                continue;
            for (const auto& member : file.members) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::data_type ||
                    member.role != core::GeneratedSourceEntityRole::declaration)
                    continue;
                const auto owner_type = types_by_id.find(member.entity_id);
                if (owner_type == types_by_id.end() || owner_type->second->kind == core::DataTypeKind::pointer ||
                    owner_type->second->kind == core::DataTypeKind::array)
                    continue;
                const auto& type = *owner_type->second;
                std::set<std::tuple<std::string, bool, bool>> visited;
                const std::function<void(std::string_view, bool, bool)> add_dependency =
                    [&](std::string_view id, bool by_value, bool needs_layout) {
                    const auto found = types_by_id.find(std::string{id});
                    if (found == types_by_id.end())
                        return;
                    const auto& dependency = *found->second;
                    if (!visited.emplace(dependency.id, by_value, needs_layout).second)
                        return;
                    if (dependency.kind == core::DataTypeKind::pointer) {
                        const auto target = types_by_id.find(dependency.element_type);
                        const bool array = target != types_by_id.end() &&
                                           target->second->kind == core::DataTypeKind::array;
                        add_dependency(dependency.element_type, array, needs_layout && array);
                        return;
                    }
                    if (dependency.kind == core::DataTypeKind::array) {
                        add_dependency(dependency.element_type, true, needs_layout);
                        return;
                    }
                    const bool aggregate = dependency.kind == core::DataTypeKind::structure ||
                                           dependency.kind == core::DataTypeKind::union_type ||
                                           dependency.kind == core::DataTypeKind::enumeration;
                    if (!by_value && aggregate)
                        return;
                    if (needs_layout && dependency.kind == core::DataTypeKind::typedef_type)
                        add_dependency(dependency.element_type, by_value, true);
                    const auto dependency_path = paths_by_id.find(dependency.id);
                    if (dependency_path == paths_by_id.end())
                        return;
                    const auto dependency_key = std::filesystem::path{dependency_path->second}.generic_string();
                    const auto target = file_indices.find(dependency_key);
                    if (target != file_indices.end() && target->second != owner->second) {
                        dependencies[owner->second].push_back(target->second);
                        if (needs_layout && aggregate)
                            layout_dependencies[owner->second].push_back(target->second);
                    }
                };

                if (!type.element_type.empty())
                    add_dependency(type.element_type, type.kind != core::DataTypeKind::typedef_type, false);
                for (const auto& field : type.fields) {
                    const auto* prototype = (type.kind == core::DataTypeKind::structure ||
                                             type.kind == core::DataTypeKind::union_type)
                                                 ? function_prototype_type(field.type_id)
                                                 : nullptr;
                    const auto prototype_path = prototype ? paths_by_id.find(prototype->id) : paths_by_id.end();
                    const bool local_prototype =
                        prototype &&
                        (is_vtable_structure(type) || type.namespace_name != prototype->namespace_name ||
                         (prototype_path != paths_by_id.end() &&
                          std::filesystem::path{prototype_path->second}.generic_string() != owner_key));
                    if (!local_prototype) {
                        add_dependency(field.type_id, true, true);
                        continue;
                    }

                    // Vtable fields get a local alias in their owning structure. Follow the signature's actual type
                    // dependencies instead of adding an include edge to the shared alias header; this both keeps
                    // the prototype beside its vtable and prevents inherited-vtable include cycles.
                    if (prototype->function_signature) {
                        add_dependency(callback_signature_dependency(prototype->function_signature->return_type,
                                                                     find_type), false, false);
                        for (const auto& parameter : prototype->function_signature->parameters)
                            add_dependency(callback_signature_dependency(parameter.type_id, find_type), false, false);
                    }
                }
                if (type.function_signature) {
                    // Declaring a function type does not instantiate its return or parameter objects. Even
                    // by-value aggregate types only need a tag here, unlike a field embedded in an object.
                    add_dependency(callback_signature_dependency(type.function_signature->return_type, find_type),
                                   false, false);
                    for (const auto& parameter : type.function_signature->parameters)
                        add_dependency(callback_signature_dependency(parameter.type_id, find_type), false, false);
                }
            }
        }
        std::vector<std::vector<std::size_t>> reverse_dependencies(file_paths.size());
        std::vector<std::vector<std::size_t>> layout_users(file_paths.size());
        for (std::size_t owner{}; owner < file_paths.size(); ++owner) {
            auto& targets = dependencies[owner];
            std::ranges::sort(targets);
            targets.erase(std::unique(targets.begin(), targets.end()), targets.end());
            for (const auto target : targets)
                reverse_dependencies[target].push_back(owner);
            auto& layouts = layout_dependencies[owner];
            std::ranges::sort(layouts);
            const auto duplicate_layouts = std::ranges::unique(layouts);
            layouts.erase(duplicate_layouts.begin(), duplicate_layouts.end());
            for (const auto target : layouts)
                layout_users[target].push_back(owner);
        }

        // Use iterative Kosaraju passes so even a very large imported type catalog cannot exhaust the C++ stack.
        std::vector<bool> visited(file_paths.size());
        std::vector<std::size_t> finish_order;
        finish_order.reserve(file_paths.size());
        std::vector<std::pair<std::size_t, std::size_t>> traversal;
        for (std::size_t root{}; root < file_paths.size(); ++root) {
            if (visited[root])
                continue;
            visited[root] = true;
            traversal.emplace_back(root, 0U);
            while (!traversal.empty()) {
                auto& [owner, next_dependency] = traversal.back();
                if (next_dependency < dependencies[owner].size()) {
                    const auto target = dependencies[owner][next_dependency++];
                    if (!visited[target]) {
                        visited[target] = true;
                        traversal.emplace_back(target, 0U);
                    }
                    continue;
                }
                finish_order.push_back(owner);
                traversal.pop_back();
            }
        }

        std::ranges::fill(visited, false);
        GeneratedTypeDependencyPlan plan;
        std::vector<std::size_t> component;
        std::vector<std::size_t> pending;
        std::vector<std::size_t> component_by_file(file_paths.size(), file_paths.size());
        std::size_t component_id{};
        std::vector<std::size_t> order_in_component(file_paths.size(), file_paths.size());
        std::vector<std::size_t> remaining_layouts(file_paths.size());
        for (auto position = finish_order.rbegin(); position != finish_order.rend(); ++position) {
            const auto root = *position;
            if (visited[root])
                continue;
            component.clear();
            pending.push_back(root);
            visited[root] = true;
            while (!pending.empty()) {
                const auto owner = pending.back();
                pending.pop_back();
                component.push_back(owner);
                for (const auto target : reverse_dependencies[owner])
                    if (!visited[target]) {
                        visited[target] = true;
                        pending.push_back(target);
                    }
            }
            const bool self_cycle =
                component.size() == 1U && std::ranges::find(dependencies[root], root) != dependencies[root].end();
            if (component.size() == 1U && !self_cycle)
                continue;
            for (const auto member : component)
                component_by_file[member] = component_id;
            std::set<std::size_t> remaining(component.begin(), component.end());
            std::set<std::size_t> ready;
            for (const auto member : component) {
                remaining_layouts[member] = static_cast<std::size_t>(
                    std::ranges::count_if(layout_dependencies[member], [&](const auto target) {
                        return component_by_file[target] == component_id;
                    }));
                if (remaining_layouts[member] == 0U)
                    ready.emplace(member);
            }
            for (std::size_t order{}; !remaining.empty(); ++order) {
                // Only a cycle of required layouts can exhaust the ready set. Keep the existing deterministic
                // byte-storage fallback for that case, including malformed mutually embedded types.
                const auto member = ready.empty() ? *remaining.begin() : *ready.begin();
                ready.erase(member);
                remaining.erase(member);
                order_in_component[member] = order;
                for (const auto user : layout_users[member])
                    if (component_by_file[user] == component_id &&
                        order_in_component[user] == file_paths.size() && --remaining_layouts[user] == 0U)
                        ready.emplace(user);
            }
            ++component_id;
        }
        // Include dependencies ordered before their users. Prefer complete definitions for embedded fields
        // over includes used for declarations, which can often use a forward declaration or expand an alias.
        for (std::size_t owner{}; owner < dependencies.size(); ++owner)
            if (component_by_file[owner] != file_paths.size()) {
                plan.cyclic_header_component_by_path.emplace(file_paths[owner], component_by_file[owner]);
                for (const auto target : dependencies[owner])
                    if (component_by_file[target] == component_by_file[owner] &&
                        order_in_component[target] > order_in_component[owner])
                        plan.omitted_dependencies[file_paths[owner]].emplace(file_paths[target]);
            }
        return plan;
    }

    /// Resolves a type's generated header in constant time, with a small-fixture fallback for direct builder callers.
    /// @param context Rendering context containing generic file memberships and an optional prebuilt index.
    /// @param type_id Stable canonical data-type identity to locate.
    /// @return Project-relative path when the type owns a generated header, or an empty optional otherwise.
    [[nodiscard]] static std::optional<std::string> type_source_path(const GeneratedSourceTextContext& context,
                                                                     std::string_view type_id) {
        if (!context.type_source_paths_by_id.empty()) {
            const auto found = context.type_source_paths_by_id.find(std::string{type_id});
            if (found != context.type_source_paths_by_id.end())
                return found->second;
        }
        if (context.find_type_source_path)
            if (const auto path = context.find_type_source_path(type_id))
                return path;
        for (const auto& file : context.generated_source_files)
            if (std::ranges::any_of(file.members, [&](const auto& member) {
                    return member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                           member.role == core::GeneratedSourceEntityRole::declaration && member.entity_id == type_id;
                }))
                return file.relative_path;
        return std::nullopt;
    }

    /// Renders canonical descriptors into the generated type header for one bound file.
    /// @param types Data type descriptors to validate or render.
    /// @param relative_path Project-relative path to use for the generated file.
    /// @param context Generation options and project facts used to build source artifacts.
    [[nodiscard]] static std::string render_type_declarations(std::span<const core::DataTypeDescriptor> types,
                                                      std::string_view relative_path,
                                                      const GeneratedSourceTextContext& context,
                                                      const core::GeneratedSourceFile* file_layout = nullptr) {
        /// Keeps user-provided type comments on one generated source line.
        const auto comment = [](std::string value) {
            for (auto& character : value)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return value;
        };
        std::set<std::string> dependencies;
        std::set<std::string> include_dependencies;
        const auto current_path = std::filesystem::path{relative_path}.generic_string();
        const auto dependency_is_omitted = [&](std::string_view dependency_path) {
            const auto owner = context.omitted_header_dependencies.find(current_path);
            return owner != context.omitted_header_dependencies.end() &&
                   owner->second.contains(std::filesystem::path{dependency_path}.generic_string());
        };
        // A file-level include cycle can hide a perfectly representable aggregate that another generated header
        // needs by value. Keep that dependency's real descriptor local to this header so the member keeps its
        // recovered type and layout. Its normal declaration remains in its owning header under the same identity
        // guard, so either include order defines it only once in a translation unit.
        std::vector<core::DataTypeDescriptor> inline_cycle_dependencies;
        std::set<std::string> local_type_ids;
        for (const auto& type : types)
            local_type_ids.emplace(type.id);
        for (const auto& dependency_id : cycle_inline_type_ids(types, relative_path, context)) {
            if (!local_type_ids.emplace(dependency_id).second)
                continue;
            const auto* dependency = context.find_type ? context.find_type(dependency_id) : nullptr;
            if (dependency != nullptr)
                inline_cycle_dependencies.push_back(*dependency);
        }

        const auto resolve_imported_signature_typedef = [&](std::string_view id) {
            return callback_signature_dependency(id, context.find_type);
        };
        /// Returns the named function signature behind pointer and typedef wrappers.
        const auto function_prototype_type = [&](std::string_view type_id)
            -> const core::DataTypeDescriptor* {
            std::unordered_set<std::string> visited;
            auto current_id = std::string{type_id};
            while (visited.emplace(current_id).second) {
                const auto* type = context.find_type ? context.find_type(current_id) : nullptr;
                if (!type)
                    return nullptr;
                if (type->kind == core::DataTypeKind::function_definition)
                    return type;
                if ((type->kind != core::DataTypeKind::pointer && type->kind != core::DataTypeKind::typedef_type) ||
                    type->element_type.empty())
                    return nullptr;
                current_id = type->element_type;
            }
            return nullptr;
        };
        const auto source_namespace = [&](std::string_view name_space) {
            return context.source_namespace_name ? context.source_namespace_name(name_space)
                                                 : TypeRendering::source_namespace_name(name_space);
        };
        const auto prototype_needs_local_alias = [&](const core::DataTypeDescriptor& owner,
                                                      const core::DataTypeDescriptor& prototype) {
            const auto prototype_path = type_source_path(context, prototype.id);
            return is_vtable_structure(owner) ||
                   (prototype_path &&
                    std::filesystem::path{*prototype_path}.generic_string() != current_path) ||
                   source_namespace(owner.namespace_name) != source_namespace(prototype.namespace_name);
        };
        const auto local_prototype_declaration = [&](const core::DataTypeDescriptor& prototype) {
            if (!prototype.function_signature ||
                (prototype.source_archive && *prototype.source_archive == "ghidra.gzf"))
                return context.source_type_declaration(prototype.id, "*");

            // Non-GZF function-definition descriptors are emitted as named aliases by the ordinary type renderer.
            // Inline their signature here so a same-header vtable does not merely wrap that shared alias again.
            const auto& signature = *prototype.function_signature;
            std::string declaration =
                context.source_type_spelling(resolve_imported_signature_typedef(signature.return_type)) + "(*) (";
            for (std::size_t index{}; index < signature.parameters.size(); ++index) {
                if (index != 0U)
                    declaration += ", ";
                const auto& parameter = signature.parameters[index];
                if (!parameter.name.empty())
                    declaration += context.source_type_declaration(
                        resolve_imported_signature_typedef(parameter.type_id),
                        TypeRendering::source_identifier(parameter.name));
                else
                    declaration += context.source_type_spelling(
                        resolve_imported_signature_typedef(parameter.type_id));
            }
            if (signature.variadic) {
                if (!signature.parameters.empty())
                    declaration += ", ";
                declaration += "...";
            }
            declaration += ")";
            return declaration;
        };
        /// Collects direct type dependencies while keeping pointer-only aggregate edges as forward declarations.
        /// Typedefs and function aliases still need their headers even when reached through a pointer wrapper.
        std::set<std::pair<std::string, bool>> visited_dependencies;
        std::unordered_set<std::string> locally_materialized_function_prototypes;
        for (const auto& owner : types)
            if (owner.kind == core::DataTypeKind::structure || owner.kind == core::DataTypeKind::union_type)
                for (const auto& field : owner.fields)
                    if (const auto* prototype = function_prototype_type(field.type_id);
                        prototype && prototype_needs_local_alias(owner, *prototype))
                        locally_materialized_function_prototypes.emplace(prototype->id);
        const std::function<void(std::string_view, bool)> add_dependency = [&](std::string_view id, bool by_value) {
            const auto* type = context.find_type(id);
            if (!type || !visited_dependencies.emplace(type->id, by_value).second)
                return;
            if (type->kind == core::DataTypeKind::pointer) {
                const auto* target = context.find_type(type->element_type);
                // A pointer to an array still requires its element object type to be complete.
                add_dependency(type->element_type, target && target->kind == core::DataTypeKind::array);
                return;
            }
            if (type->kind == core::DataTypeKind::array) {
                add_dependency(type->element_type, true);
                return;
            }
            // A function type can be nested behind one or more pointer wrappers. If its header include is omitted
            // to break a cycle, the owning declaration is rendered inline, so collect the nested signature's
            // dependencies here as well. Otherwise names used only by that callback signature are undeclared.
            if (type->function_signature) {
                add_dependency(resolve_imported_signature_typedef(type->function_signature->return_type), false);
                for (const auto& parameter : type->function_signature->parameters)
                    add_dependency(resolve_imported_signature_typedef(parameter.type_id), false);
            }
            dependencies.insert(type->id);
            const bool aggregate = type->kind == core::DataTypeKind::structure ||
                                   type->kind == core::DataTypeKind::union_type ||
                                   type->kind == core::DataTypeKind::enumeration;
            if (by_value || !aggregate)
                include_dependencies.insert(type->id);
            // When a cycle forces this alias header edge to be omitted, collect the alias's own dependencies too.
            // Its C++ spelling may be expanded through a primitive/pointer target below, which still needs its
            // defining header even though the typedef's owning header cannot be included here.
            if (type->kind == core::DataTypeKind::typedef_type && !type->element_type.empty()) {
                const auto type_path = type_source_path(context, type->id);
                if (type_path && dependency_is_omitted(*type_path))
                    add_dependency(type->element_type, by_value);
            }
        };
        const auto add_type_dependencies = [&](const core::DataTypeDescriptor& type) {
            // Pointer and array descriptors have no standalone declaration in the generated header. Their target
            // dependencies are collected from actual use sites (fields and signatures) by add_dependency(); treating
            // every top-level pointer wrapper as a by-value declaration creates spurious cross-header includes.
            if (type.kind != core::DataTypeKind::pointer && type.kind != core::DataTypeKind::array &&
                !type.element_type.empty())
                add_dependency(type.element_type, type.kind != core::DataTypeKind::typedef_type);
            for (const auto& field : type.fields) {
                const auto* prototype = (type.kind == core::DataTypeKind::structure ||
                                         type.kind == core::DataTypeKind::union_type)
                                            ? function_prototype_type(field.type_id)
                                            : nullptr;
                if (!prototype || !prototype_needs_local_alias(type, *prototype)) {
                    add_dependency(field.type_id, true);
                    continue;
                }
                if (prototype->function_signature) {
                    add_dependency(resolve_imported_signature_typedef(prototype->function_signature->return_type), false);
                    for (const auto& parameter : prototype->function_signature->parameters)
                        add_dependency(resolve_imported_signature_typedef(parameter.type_id), false);
                }
            }
            if (type.function_signature) {
                add_dependency(resolve_imported_signature_typedef(type.function_signature->return_type), false);
                for (const auto& parameter : type.function_signature->parameters)
                    add_dependency(resolve_imported_signature_typedef(parameter.type_id), false);
            }
        };
        for (const auto& type : types)
            add_type_dependencies(type);
        for (const auto& type : inline_cycle_dependencies)
            add_type_dependencies(type);

        std::map<std::string, const core::DataTypeDescriptor*> declarations_by_id;
        for (const auto& type : types)
            declarations_by_id.emplace(type.id, &type);
        for (const auto& type : inline_cycle_dependencies)
            declarations_by_id.emplace(type.id, &type);
        const auto declaration_available = [&](std::string_view type_id) {
            if (declarations_by_id.contains(std::string{type_id}))
                return true;
            if (locally_materialized_function_prototypes.contains(std::string{type_id}))
                return true;
            const auto path = type_source_path(context, type_id);
            return path && std::filesystem::path{*path}.generic_string() != current_path &&
                   !dependency_is_omitted(*path);
        };
        std::map<std::string, std::uint8_t> visit_state;
        std::vector<const core::DataTypeDescriptor*> ordered_types;
        /// Orders by-value dependencies before their users; pointer cycles remain legal because all aggregates are
        /// forward-declared before included headers and definitions.
        const auto visit_type = [&](const auto& self, const core::DataTypeDescriptor& type) -> void {
            const auto state = visit_state[type.id];
            if (state == 2U || state == 1U)
                return;
            visit_state[type.id] = 1U;
            std::set<std::string> direct_dependencies;
            /// Orders named aliases and by-value aggregates while leaving pointer-only aggregate edges to the
            /// forward declarations emitted before includes.
            std::set<std::pair<std::string, bool>> inspected_dependencies;
            std::function<void(std::string_view, bool)> add_definition_dependency;
            add_definition_dependency = [&](std::string_view id, bool indirect) {
                const auto dependency = context.find_type(id);
                if (!dependency)
                    return;
                if (!inspected_dependencies.emplace(dependency->id, indirect).second)
                    return;
                if (dependency->kind == core::DataTypeKind::pointer) {
                    const auto target = context.find_type(dependency->element_type);
                    // A pointer to a fixed-size array still requires its complete element type.
                    add_definition_dependency(dependency->element_type,
                                              target && target->kind == core::DataTypeKind::array ? indirect : true);
                    return;
                }
                if (dependency->kind == core::DataTypeKind::array) {
                    add_definition_dependency(dependency->element_type, indirect);
                    return;
                }
                const bool aggregate = dependency->kind == core::DataTypeKind::structure ||
                                       dependency->kind == core::DataTypeKind::union_type ||
                                       dependency->kind == core::DataTypeKind::enumeration;
                if ((!aggregate || !indirect) && dependency->id != type.id &&
                    declarations_by_id.contains(dependency->id))
                    direct_dependencies.insert(dependency->id);
            };
            if (!type.element_type.empty())
                add_definition_dependency(type.element_type, false);
            for (const auto& field : type.fields)
                add_definition_dependency(field.type_id, false);
            if (type.function_signature) {
                add_definition_dependency(type.function_signature->return_type, true);
                for (const auto& parameter : type.function_signature->parameters)
                    add_definition_dependency(parameter.type_id, true);
            }
            for (const auto& dependency_id : direct_dependencies) {
                const auto dependency = declarations_by_id.find(dependency_id);
                if (dependency != declarations_by_id.end())
                    self(self, *dependency->second);
            }
            visit_state[type.id] = 2U;
            ordered_types.push_back(&type);
        };
        std::vector<const core::DataTypeDescriptor*> stable_input_order;
        stable_input_order.reserve(types.size() + inline_cycle_dependencies.size());
        for (const auto& type : types)
            stable_input_order.push_back(&type);
        for (const auto& type : inline_cycle_dependencies)
            stable_input_order.push_back(&type);
        const bool globally_group_types_by_namespace =
            file_layout != nullptr && file_layout->order_mode == core::GeneratedSourceOrderMode::automatic &&
            file_layout->group_by_namespace;
        std::unordered_map<std::string, std::size_t> manual_ordinals;
        if (file_layout != nullptr && file_layout->order_mode == core::GeneratedSourceOrderMode::manual) {
            manual_ordinals.reserve(file_layout->members.size());
            for (std::size_t ordinal{}; ordinal < file_layout->members.size(); ++ordinal) {
                const auto& member = file_layout->members[ordinal];
                if (member.entity_kind == core::GeneratedSourceEntityKind::data_type &&
                    member.role == core::GeneratedSourceEntityRole::declaration)
                    manual_ordinals.try_emplace(member.entity_id, ordinal);
            }
        }
        const auto namespace_rank = [&](std::string_view name_space) {
            if (!globally_group_types_by_namespace)
                return std::size_t{};
            const auto explicit_order = std::ranges::find(file_layout->namespace_order, name_space);
            return explicit_order == file_layout->namespace_order.end()
                       ? file_layout->namespace_order.size()
                       : static_cast<std::size_t>(explicit_order - file_layout->namespace_order.begin());
        };
        std::ranges::stable_sort(stable_input_order, [&](const auto* left, const auto* right) {
            if (globally_group_types_by_namespace) {
                const auto left_rank = namespace_rank(left->namespace_name);
                const auto right_rank = namespace_rank(right->namespace_name);
                if (left_rank != right_rank)
                    return left_rank < right_rank;
                if (left->namespace_name != right->namespace_name)
                    return left->namespace_name < right->namespace_name;
            }
            if (file_layout != nullptr && file_layout->order_mode == core::GeneratedSourceOrderMode::manual) {
                const auto left_order =
                    manual_ordinals.contains(left->id) ? manual_ordinals.at(left->id) : manual_ordinals.size();
                const auto right_order =
                    manual_ordinals.contains(right->id) ? manual_ordinals.at(right->id) : manual_ordinals.size();
                if (left_order != right_order)
                    return left_order < right_order;
            } else if (file_layout != nullptr && left->name != right->name) {
                return left->name < right->name;
            }
            if (file_layout == nullptr)
                return false;
            return left->id < right->id;
        });
        for (const auto* type : stable_input_order)
            visit_type(visit_type, *type);
        std::unordered_map<std::string, std::size_t> local_definition_order;
        local_definition_order.reserve(ordered_types.size());
        for (std::size_t index{}; index < ordered_types.size(); ++index)
            local_definition_order.try_emplace(ordered_types[index]->id, index);

        /// Splits a canonical namespace into owned components so adjacent declarations can share every common prefix.
        const auto namespace_components = [](std::string_view qualified_namespace) {
            std::vector<std::string> components;
            std::size_t begin = 0U;
            while (begin < qualified_namespace.size()) {
                const auto separator = qualified_namespace.find("::", begin);
                const auto end = separator == std::string_view::npos ? qualified_namespace.size() : separator;
                components.emplace_back(qualified_namespace.substr(begin, end - begin));
                if (separator == std::string_view::npos)
                    break;
                begin = separator + 2U;
            }
            return components;
        };
        /// Transitions open namespace scopes to the next qualified namespace, retaining its longest common prefix.
        const auto transition_namespace = [](std::vector<std::string>& open_components,
                                             const std::vector<std::string>& requested_components) {
            std::size_t common_prefix{};
            while (common_prefix < open_components.size() && common_prefix < requested_components.size() &&
                   open_components[common_prefix] == requested_components[common_prefix])
                ++common_prefix;
            std::string result;
            while (open_components.size() > common_prefix) {
                result += "} // namespace " + open_components.back() + "\n";
                open_components.pop_back();
            }
            while (open_components.size() < requested_components.size()) {
                const auto& component = requested_components[open_components.size()];
                result += "namespace " + component + " {\n";
                open_components.push_back(component);
            }
            return result;
        };
        const auto close_namespaces = [&transition_namespace](std::vector<std::string>& open_components) {
            return transition_namespace(open_components, {});
        };

        std::string result =
            "// Generated by ReCode C++23 type projection.\n#pragma once\n\n#include <cstddef>\n#include <cstdint>\n";
        if (relative_path == "types/builtins.h")
            result += "#include <array>\n#include <bit>\n#include <cmath>\n#include <cstdlib>\n#include <cstring>\n#include <memory>\n#include <tuple>\n#include <type_traits>\n#include <utility>\n";
        else
            // Unknown imported datatype references render through this shared special storage type.
            result += "#include \"types/builtins.h\"\n";
        if (relative_path == "types/builtins.h")
            result += "\nnamespace re {\ntemplate <::std::size_t Width>\nstruct unknown_bytes;\n} // namespace re\n";
        result += "// Define RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT to enable recovered ABI layout assertions.\n";
        // These declarations let independently generated headers refer to one another through pointers without
        // requiring a complete object layout at include time.
        std::map<std::string, const core::DataTypeDescriptor*, std::less<>> forward_declarations;
        /// A root union is only needed when one overlapping storage component occupies the complete object.
        /// This mirrors the component grouping below so forward declarations and definitions share one C++ kind.
        const auto root_is_union = [&](const core::DataTypeDescriptor& type) {
            if (type.kind != core::DataTypeKind::structure || type.fields.size() < 2U || type.size == 0U)
                return false;
            std::vector<const core::DataTypeField*> fields;
            fields.reserve(type.fields.size());
            for (const auto& field : type.fields)
                fields.push_back(std::addressof(field));
            std::ranges::stable_sort(fields, [](const auto* left, const auto* right) {
                return left->offset < right->offset ||
                       (left->offset == right->offset && left->ordinal < right->ordinal);
            });
            const auto reliable_source_size = [&](const auto& self, std::string_view id,
                                                  std::set<std::string>& active) -> bool {
                const auto* field_type = context.find_type(id);
                if (!field_type || !active.emplace(field_type->id).second)
                    return false;
                bool reliable = false;
                if (field_type->name == "wchar_t" || field_type->source_name == "wchar_t")
                    reliable = context.target_wchar_size != 0U;
                else {
                    switch (field_type->kind) {
                        case core::DataTypeKind::boolean:
                        case core::DataTypeKind::signed_integer:
                        case core::DataTypeKind::unsigned_integer:
                            reliable = field_type->size == 1U || field_type->size == 2U || field_type->size == 4U ||
                                       field_type->size == 8U;
                            break;
                        case core::DataTypeKind::floating_point:
                            reliable = field_type->size == 4U || field_type->size == 8U;
                            break;
                        case core::DataTypeKind::enumeration:
                            reliable = field_type->size == 1U || field_type->size == 2U || field_type->size == 4U ||
                                       field_type->size == 8U;
                            break;
                        case core::DataTypeKind::pointer:
                            reliable = context.target_pointer_size != 0U;
                            break;
                        case core::DataTypeKind::array:
                        case core::DataTypeKind::typedef_type:
                            reliable = self(self, field_type->element_type, active);
                            break;
                        case core::DataTypeKind::function_definition:
                            reliable = field_type->source_archive && *field_type->source_archive == "ghidra.gzf" &&
                                       context.target_pointer_size != 0U;
                            break;
                        default:
                            break;
                    }
                }
                active.erase(field_type->id);
                return reliable;
            };
            const auto extent = [&](const core::DataTypeField* field) {
                auto size = std::max<std::uint64_t>(1U, field->length);
                if (field->bit_size == 0U && field->length != 0U) {
                    std::set<std::string> active;
                    if (const auto natural = TypeRendering::source_object_size(
                            field->type_id, context.find_type, context.target_pointer_size, context.target_wchar_size);
                        natural && reliable_source_size(reliable_source_size, field->type_id, active))
                        size = std::max<std::uint64_t>(size, *natural);
                }
                return size;
            };
            const auto start = static_cast<std::uint64_t>(fields.front()->offset);
            if (start != 0U)
                return false;
            auto end = start + extent(fields.front());
            std::size_t limit = 1U;
            while (limit < fields.size() && fields[limit]->offset < end) {
                end = std::max(end, static_cast<std::uint64_t>(fields[limit]->offset) + extent(fields[limit]));
                ++limit;
            }
            if (limit != fields.size() || end != type.size)
                return false;

            std::vector<const core::DataTypeField*> bit_fields;
            bool has_ordinary_field = false;
            for (const auto* field : fields) {
                if (field->bit_size == 0U)
                    has_ordinary_field = true;
                else
                    bit_fields.push_back(field);
            }
            if (has_ordinary_field)
                return true;
            if (bit_fields.empty())
                return true;
            std::ranges::stable_sort(bit_fields, [](const auto* left, const auto* right) {
                return left->bit_offset < right->bit_offset ||
                       (left->bit_offset == right->bit_offset && left->ordinal < right->ordinal);
            });
            std::uint64_t bit_end{};
            bool disjoint = true;
            for (const auto* field : bit_fields) {
                disjoint = disjoint && field->bit_offset >= bit_end;
                bit_end = std::max<std::uint64_t>(bit_end,
                                                  static_cast<std::uint64_t>(field->bit_offset) + field->bit_size);
            }
            const auto* first = bit_fields.front();
            const bool one_storage = disjoint && std::ranges::all_of(bit_fields, [first](const auto* field) {
                return field->offset == first->offset && field->length == first->length &&
                       field->type_id == first->type_id;
            });
            return !one_storage;
        };
        const auto add_forward_declaration = [&](const core::DataTypeDescriptor& type) {
            if (type.kind != core::DataTypeKind::structure && type.kind != core::DataTypeKind::union_type &&
                type.kind != core::DataTypeKind::enumeration)
                return;
            const auto type_namespace = context.source_namespace_name
                                            ? context.source_namespace_name(type.namespace_name)
                                            : TypeRendering::source_namespace_name(type.namespace_name);
            const auto type_name = source_type_name(context, type);
            const auto key = type_namespace.empty() ? type_name : type_namespace + "::" + type_name;
            forward_declarations.try_emplace(key, std::addressof(type));
        };
        for (const auto* type : ordered_types)
            add_forward_declaration(*type);
        for (const auto& dependency_id : dependencies)
            if (const auto* type = context.find_type(dependency_id))
                add_forward_declaration(*type);
        std::vector<std::string> forward_namespace;
        for (const auto& [unused, type] : forward_declarations) {
            const auto type_namespace = context.source_namespace_name
                                            ? context.source_namespace_name(type->namespace_name)
                                            : TypeRendering::source_namespace_name(type->namespace_name);
            result += transition_namespace(forward_namespace, namespace_components(type_namespace));
            const auto type_name = source_type_name(context, *type);
            if (type->kind == core::DataTypeKind::union_type)
                result += "union " + type_name + ";\n";
            else if (type->kind == core::DataTypeKind::structure)
                result += std::string{root_is_union(*type) ? "union " : "struct "} + type_name + ";\n";
            else {
                const auto underlying = type->signed_value ? "int" : "uint";
                result +=
                    "enum class " + type_name + " : std::" + underlying + std::to_string(type->size * 8U) + "_t;\n";
            }
        }
        result += close_namespaces(forward_namespace);
        std::set<std::string> include_paths;
        for (const auto& dependency_id : include_dependencies)
            if (const auto path = type_source_path(context, dependency_id);
                path && std::filesystem::path{*path}.generic_string() != current_path &&
                !dependency_is_omitted(*path))
                include_paths.emplace(std::filesystem::path{*path}.generic_string());
        for (const auto& include_path : include_paths)
            result += "\n#include \"" + include_path + "\"";
        result += "\n\n";
        std::set<std::string> emitted_source_declarations;
        std::vector<std::string> emitted_namespace;
        for (std::size_t current_definition_order{}; current_definition_order < ordered_types.size();
             ++current_definition_order) {
            const auto* type_pointer = ordered_types[current_definition_order];
            const auto& type = *type_pointer;
            if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array) {
                // C++ expresses pointer and array wrappers in use-site declarators, so neither has a standalone
                // source declaration or materialized entity block.
                continue;
            }
            const bool global_function_type = TypeRendering::uses_synthetic_ghidra_function_type_name(type);
            const auto type_namespace =
                global_function_type
                    ? std::string{}
                    : (context.source_namespace_name ? context.source_namespace_name(type.namespace_name)
                                                     : TypeRendering::source_namespace_name(type.namespace_name));
            const auto type_name = source_type_name(context, type);
            const auto declaration_key = type_namespace.empty() ? type_name : type_namespace + "::" + type_name;
            if (!emitted_source_declarations.emplace(declaration_key).second)
                continue;
            // These spellings are intrinsic C++ types; redeclaring any as a using-alias is ill-formed.
            if (type_name == "bool" || type_name == "float" || type_name == "double" || type_name == "wchar_t" ||
                type_name == "char8_t" || type_name == "char16_t" || type_name == "char32_t" ||
                type_name == "long" || type_name == "unsigned long")
                continue;
            result += transition_namespace(emitted_namespace, namespace_components(type_namespace));
            if (!type.comment.empty())
                result += "// " + comment(type.comment) + "\n";
            result += "// <recode-type id=\"" + type.id + "\">\n";
            if (type.function_signature)
                for (const auto& parameter : type.function_signature->parameters)
                    result += "// Parameter " + comment(parameter.name) + ": " +
                              (parameter.comment.empty() ? "No comment" : comment(parameter.comment)) + "\n";
            const auto declaration_guard = TypeRendering::source_identity_macro(type.id);
            result += "#ifndef " + declaration_guard + "\n#define " + declaration_guard + "\n";
            // Namespace blocks keep the declaration identifier itself valid C++ while preserving its PDB scope.
            switch (type.kind) {
                case core::DataTypeKind::structure:
                case core::DataTypeKind::union_type: {
                    const bool root_union = type.kind == core::DataTypeKind::union_type || root_is_union(type);
                    std::vector<const core::DataTypeField*> ordered_fields;
                    ordered_fields.reserve(type.fields.size());
                    for (const auto& field : type.fields)
                        ordered_fields.push_back(&field);
                    std::ranges::stable_sort(ordered_fields, [](const auto* left, const auto* right) {
                        return left->offset < right->offset ||
                               (left->offset == right->offset && left->ordinal < right->ordinal);
                    });
                    std::unordered_map<std::string, std::string> local_prototype_alias_names;
                    std::vector<std::pair<std::string, const core::DataTypeDescriptor*>> local_prototype_aliases;
                    for (const auto* field : ordered_fields) {
                        const auto* prototype = function_prototype_type(field->type_id);
                        if (!prototype ||
                            !locally_materialized_function_prototypes.contains(prototype->id) ||
                            local_prototype_alias_names.contains(prototype->id) ||
                            !context.source_type_declaration)
                            continue;
                        const auto alias_name = TypeRendering::source_identifier(
                            std::string{"recode_"} + type_name + "_prototype_" +
                            std::to_string(local_prototype_aliases.size() + 1U));
                        local_prototype_alias_names.emplace(prototype->id, alias_name);
                        local_prototype_aliases.emplace_back(alias_name, prototype);
                    }
                    for (const auto& [alias_name, prototype] : local_prototype_aliases) {
                        result += "// Local signature alias keeps this composite layout self-contained.\n";
                        result += "using " + alias_name + " = " + local_prototype_declaration(*prototype) + ";\n";
                    }
                    if (!local_prototype_aliases.empty())
                        result += "\n";
                    result += "#pragma pack(push, 1)\n";
                    result += root_union ? "union " : "struct ";
                    if (type.alignment != 0)
                        result += "alignas(" + std::to_string(type.alignment) + ") ";
                    result += type_name + " {\n";
                    // Synthetic byte arrays fill exact gaps without entering the persisted type descriptor.
                    std::set<std::string> occupied_names;
                    std::map<const core::DataTypeField*, std::string> emitted_field_names;
                    for (const auto* field : ordered_fields) {
                        const auto base_name = TypeRendering::source_identifier(field->name);
                        occupied_names.insert(base_name);
                        emitted_field_names.emplace(field, base_name);
                    }
                    const auto emitted_field_name = [&](const core::DataTypeField* field) -> const std::string& {
                        return emitted_field_names.at(field);
                    };
                    std::size_t padding_index = 0;
                    /// Selects a deterministic synthetic field name that cannot collide with a real member.
                    const auto next_padding_name = [&]() {
                        std::string name;
                        do {
                            name = "recode_padding_" + std::to_string(padding_index++);
                        } while (occupied_names.contains(name));
                        occupied_names.insert(name);
                        return name;
                    };
                    /// Appends an explicit storage gap without adding synthetic fields to the persisted model.
                    const auto emit_padding = [&](std::uint64_t length, std::string_view reason) {
                        if (length == 0)
                            return;
                        const auto name = next_padding_name();
                        result += "    std::uint8_t " + name + "[" + std::to_string(length) + "]; // " +
                                  std::string{reason} + " (synthetic)\n";
                    };
                    bool layout_assertions_valid = true;
                    /// Detects field types that cannot have an object member in C++, including direct `void` and
                    /// arrays whose element type cannot be expressed. A zero-length array with a recoverable
                    /// element type uses the target compiler's flexible-array extension. Pointers remain valid
                    /// even when their pointee is incomplete.
                    const auto invalid_by_value_type = [&](const auto& self, std::string_view id,
                                                           std::set<std::string>& active) -> bool {
                        const auto* field_type = context.find_type(id);
                        if (!field_type || !active.emplace(field_type->id).second)
                            return true;
                        const bool has_declaration = declaration_available(field_type->id);
                        bool invalid = false;
                        if (field_type->kind == core::DataTypeKind::pointer) {
                            const auto* target = context.find_type(field_type->element_type);
                            if (target && target->kind == core::DataTypeKind::array)
                                invalid = self(self, target->id, active);
                            else if (target && target->kind == core::DataTypeKind::typedef_type &&
                                     declaration_available(target->id)) {
                                // A visible typedef can name a pointer whose aggregate pointee is intentionally
                                // incomplete here because its definition header was omitted to break a cycle.
                                // Requiring the aggregate's owning header below incorrectly turns that valid
                                // pointer member into byte storage even when the included typedef header provides
                                // the declaration needed to name it.
                                invalid = false;
                            } else if (target && target->kind == core::DataTypeKind::typedef_type) {
                                // An omitted header may hide typedef names in the pointee chain while the
                                // canonical aggregate itself is forward-declared in this header. A pointer may
                                // name that incomplete aggregate regardless of where its full definition appears.
                                const core::DataTypeDescriptor* canonical_target = target;
                                std::set<std::string> aliases;
                                while (canonical_target && canonical_target->kind == core::DataTypeKind::typedef_type &&
                                       !canonical_target->element_type.empty() &&
                                       aliases.emplace(canonical_target->id).second) {
                                    canonical_target = context.find_type(canonical_target->element_type);
                                }
                                if (!canonical_target ||
                                    (canonical_target->kind == core::DataTypeKind::typedef_type &&
                                     !aliases.emplace(canonical_target->id).second))
                                    invalid = true;
                                else if (canonical_target->kind == core::DataTypeKind::structure ||
                                         canonical_target->kind == core::DataTypeKind::union_type ||
                                         canonical_target->kind == core::DataTypeKind::enumeration)
                                    invalid = !declaration_available(canonical_target->id);
                                else if (canonical_target->kind == core::DataTypeKind::array ||
                                         canonical_target->kind == core::DataTypeKind::pointer)
                                    invalid = self(self, canonical_target->id, active);
                                else if (canonical_target->kind == core::DataTypeKind::unknown)
                                    invalid = !TypeRendering::has_intrinsic_source_spelling(*canonical_target) &&
                                              !declaration_available(canonical_target->id);
                                else if (canonical_target->kind == core::DataTypeKind::function_definition)
                                    invalid = !declaration_available(canonical_target->id);
                            } else if (target && target->kind == core::DataTypeKind::unknown)
                                invalid = !TypeRendering::has_intrinsic_source_spelling(*target) &&
                                          !declaration_available(target->id);
                            else if (target && target->kind == core::DataTypeKind::function_definition)
                                invalid = !declaration_available(target->id);
                        } else if (field_type->kind == core::DataTypeKind::array)
                            invalid = self(self, field_type->element_type, active);
                        else if (field_type->kind == core::DataTypeKind::typedef_type)
                            // An imported alias can be unavailable here because its header edge was removed to
                            // break a cycle. Its target may still be directly expressible (notably a pointer to a
                            // forward-declarable aggregate), so validate the target before falling back to bytes.
                            invalid = self(self, field_type->element_type, active);
                        else if (field_type->kind == core::DataTypeKind::structure ||
                                 field_type->kind == core::DataTypeKind::union_type ||
                                 field_type->kind == core::DataTypeKind::enumeration) {
                            const auto local_definition = local_definition_order.find(field_type->id);
                            invalid = !has_declaration || (local_definition != local_definition_order.end() &&
                                                           local_definition->second >= current_definition_order);
                        } else if (field_type->kind == core::DataTypeKind::unknown)
                            invalid = !has_declaration &&
                                      !TypeRendering::has_intrinsic_source_spelling(*field_type);
                        else if (field_type->kind == core::DataTypeKind::function_definition)
                            invalid = !has_declaration;
                        else
                            invalid = field_type->kind == core::DataTypeKind::void_type;
                        active.erase(field_type->id);
                        return invalid;
                    };
                    /// Determines whether a recovered descriptor size is trustworthy for padding placement.
                    /// Compiler-native spellings and pointer/function widths require known target ABI metadata.
                    const auto source_size_is_reliable = [&](const auto& self, std::string_view id,
                                                              std::set<std::string>& active) -> bool {
                        const auto* field_type = context.find_type(id);
                        if (!field_type || !active.emplace(field_type->id).second)
                            return false;
                        bool reliable = false;
                        if (field_type->name == "wchar_t" || field_type->source_name == "wchar_t")
                            reliable = context.target_wchar_size != 0U;
                        else {
                            switch (field_type->kind) {
                                case core::DataTypeKind::boolean:
                                case core::DataTypeKind::signed_integer:
                                case core::DataTypeKind::unsigned_integer:
                                    reliable = field_type->size == 1U || field_type->size == 2U ||
                                               field_type->size == 4U || field_type->size == 8U;
                                    break;
                                case core::DataTypeKind::floating_point:
                                    reliable = field_type->size == 4U || field_type->size == 8U;
                                    break;
                                case core::DataTypeKind::enumeration:
                                    reliable = field_type->size == 1U || field_type->size == 2U ||
                                               field_type->size == 4U || field_type->size == 8U;
                                    break;
                                case core::DataTypeKind::pointer:
                                    reliable = field_type->size != 0U || context.target_pointer_size != 0U;
                                    break;
                                case core::DataTypeKind::array:
                                case core::DataTypeKind::typedef_type:
                                    reliable = self(self, field_type->element_type, active);
                                    break;
                                case core::DataTypeKind::function_definition:
                                    reliable = field_type->source_archive &&
                                               *field_type->source_archive == "ghidra.gzf" &&
                                               context.target_pointer_size != 0U;
                                    break;
                                default:
                                    break;
                            }
                        }
                        active.erase(field_type->id);
                        return reliable;
                    };
                    struct EmittedMemberLayout final {
                        bool invalid_type{};
                        bool natural_size_is_reliable{};
                        std::optional<std::uint32_t> natural_size;
                    };
                    const auto flexible_array_element_type = [&context](std::string_view type_id)
                        -> std::optional<std::string> {
                        std::set<std::string> visited;
                        auto current_id = std::string{type_id};
                        while (visited.emplace(current_id).second) {
                            const auto* current = context.find_type ? context.find_type(current_id) : nullptr;
                            if (current == nullptr)
                                return std::nullopt;
                            if (current->kind == core::DataTypeKind::array)
                                return current->element_count == 0U && !current->element_type.empty()
                                           ? std::optional<std::string>{current->element_type}
                                           : std::nullopt;
                            if (current->kind != core::DataTypeKind::typedef_type || current->element_type.empty())
                                return std::nullopt;
                            current_id = current->element_type;
                        }
                        return std::nullopt;
                    };
                    const auto is_zero_length_array_type = [&flexible_array_element_type](std::string_view type_id) {
                        return flexible_array_element_type(type_id).has_value();
                    };
                    std::unordered_map<const core::DataTypeField*, EmittedMemberLayout> member_layouts;
                    member_layouts.reserve(ordered_fields.size());
                    for (const auto* field : ordered_fields) {
                        EmittedMemberLayout layout;
                        if (field->bit_size == 0U) {
                            std::set<std::string> active;
                            layout.invalid_type = invalid_by_value_type(invalid_by_value_type, field->type_id, active);
                            if (!layout.invalid_type) {
                                layout.natural_size = TypeRendering::source_object_size(
                                    field->type_id, context.find_type, context.target_pointer_size,
                                    context.target_wchar_size);
                                std::set<std::string> active_sizes;
                                layout.natural_size_is_reliable =
                                    source_size_is_reliable(source_size_is_reliable, field->type_id, active_sizes);
                            }
                        }
                        member_layouts.emplace(field, std::move(layout));
                    }
                    const auto emit_flexible_array_member = [&](const core::DataTypeField* field,
                                                                std::string_view indent) {
                        const auto element_type_id = flexible_array_element_type(field->type_id);
                        if (!element_type_id)
                            return false;
                        const auto field_name = emitted_field_name(field);
                        const auto suffix = std::to_string(field->ordinal);
                        const auto pointer_alias = "recode_flexible_array_pointer_" + suffix;
                        const auto getter_name = "recode_flexible_array_get_" + suffix;
                        const auto pointer_type = context.source_type_declaration(*element_type_id, "(*)");
                        const auto getter_declaration =
                            context.source_type_declaration(*element_type_id, "*" + getter_name + "()");
                        const auto field_comment = field->comment.empty() ? "No comment" : comment(field->comment);
                        result += std::string{indent} + "using " + pointer_alias + " = " + pointer_type + ";\n";
                        result += std::string{indent} + getter_declaration + " {\n";
                        result += std::string{indent} + "    return reinterpret_cast<" + pointer_alias +
                                  ">(reinterpret_cast<::std::byte*>(this) + " + std::to_string(field->offset) +
                                  "U);\n";
                        result += std::string{indent} + "}\n";
                        result += std::string{indent} + "#if defined(_MSC_VER)\n";
                        result += std::string{indent} + "__declspec(property(get = " + getter_name + ")) " +
                                  pointer_alias + " " + field_name + "; // offset " +
                                  std::to_string(field->offset) + " | " + field_comment + "\n";
                        result += std::string{indent} + "#else\n";
                        result += std::string{indent} + pointer_alias + " " + field_name + "() { return " + getter_name +
                                  "(); } // offset " + std::to_string(field->offset) + " | " + field_comment + "\n";
                        result += std::string{indent} + "#endif\n";
                        return true;
                    };
                    const auto member_declaration = [&](const core::DataTypeField* field) {
                        const auto& layout = member_layouts.at(field);
                        const auto declaration_type_id = [&] {
                            std::set<std::string> visited;
                            auto type_id = field->type_id;
                            while (visited.emplace(type_id).second) {
                                const auto* field_type = context.find_type ? context.find_type(type_id) : nullptr;
                                if (!field_type || field_type->kind != core::DataTypeKind::typedef_type ||
                                    declaration_available(field_type->id) || field_type->element_type.empty())
                                    break;
                                // The alias spelling is not visible through this header's include graph. Emit its
                                // canonical target instead; source_type_declaration keeps pointer/array binding.
                                type_id = field_type->element_type;
                            }
                            return type_id;
                        }();
                        const auto requires_byte_storage = [&](const auto& self, std::string_view type_id,
                                                               std::set<std::string>& visited) -> bool {
                            if (!visited.emplace(type_id).second)
                                return false;
                            const auto* dependency = context.find_type ? context.find_type(type_id) : nullptr;
                            if (!dependency)
                                return false;
                            if (dependency->kind == core::DataTypeKind::pointer)
                                return false;
                            if ((dependency->kind == core::DataTypeKind::array ||
                                 dependency->kind == core::DataTypeKind::typedef_type) &&
                                !dependency->element_type.empty())
                                return self(self, dependency->element_type, visited);
                            if (dependency->kind != core::DataTypeKind::structure &&
                                dependency->kind != core::DataTypeKind::union_type &&
                                dependency->kind != core::DataTypeKind::enumeration)
                                return false;
                            const auto dependency_path = type_source_path(context, dependency->id);
                            return dependency_path && dependency_is_omitted(*dependency_path) &&
                                   !declarations_by_id.contains(dependency->id);
                        };
                        std::set<std::string> visited_types;
                        const bool omitted_by_value_dependency =
                            requires_byte_storage(requires_byte_storage, field->type_id, visited_types);
                        const bool invalid_type = layout.invalid_type || omitted_by_value_dependency;
                        if (field->length == 0U && !is_zero_length_array_type(field->type_id))
                            layout_assertions_valid = false;
                        const auto& natural_size = layout.natural_size;
                        const auto& field_name = emitted_field_name(field);
                        if (invalid_type) {
                            // Preserve the archived byte extent when a partially recovered type cannot be represented
                            // as a C++ object, rather than emitting invalid forms such as `void member;`.
                            // The archived alignment may rely on the unavailable dependency, so do not assert a
                            // recovered field layout against a fallback representation.
                            layout_assertions_valid = false;
                            const auto storage_length = std::max<std::uint32_t>(1U, field->length);
                            return "\n#if defined(RECODE_STRICT_MATERIALIZED_EXECUTION)\n"
                                   "#error ReCode could not recover a typed member with its required layout\n"
                                   "#endif\n    ::re::unknown_bytes<1U> " + field_name + "[" +
                                   std::to_string(storage_length) + "]";
                        }
                        if (const auto* prototype = function_prototype_type(field->type_id)) {
                            if (const auto local = local_prototype_alias_names.find(prototype->id);
                                local != local_prototype_alias_names.end())
                                return local->second + " " + field_name;
                            if (prototype->id == field->type_id && prototype->source_archive &&
                                *prototype->source_archive == "ghidra.gzf")
                                return context.source_type_declaration(declaration_type_id, "*" + field_name);
                            return context.source_type_spelling(declaration_type_id) + " " + field_name;
                        }
                        return context.source_type_declaration(declaration_type_id, field_name);
                    };
                    const auto emit_member_storage = [&](const core::DataTypeField* field, std::string_view indent,
                                                         bool extent_mismatch_uses_following_gap = false) {
                        if (emit_flexible_array_member(field, indent))
                            return;
                        const auto declaration = member_declaration(field);
                        const auto& layout = member_layouts.at(field);
                        const bool invalid_type = layout.invalid_type;
                        const auto& natural_size = layout.natural_size;
                        // Preserve a recovered allocation with an overlay when the emitted object is larger or its
                        // size is unknown. For a reliable standalone structure member, use the surrounding gap to
                        // reconcile either a smaller or larger emitted extent with the recovered field length.
                        const bool extent_mismatch = natural_size && field->length != 0U &&
                                                     *natural_size != field->length;
                        const bool mismatch_uses_gap = extent_mismatch && extent_mismatch_uses_following_gap &&
                                                       layout.natural_size_is_reliable;
                        const bool needs_storage_overlay =
                            !invalid_type && field->length != 0U && (!natural_size ||
                                                                     (extent_mismatch && !mismatch_uses_gap));
                        const auto field_comment = field->comment.empty() ? "No comment" : comment(field->comment);
                        const auto field_annotation = "; // offset " + std::to_string(field->offset) + " | " + field_comment;
                        if (const auto* prototype_type = function_prototype_type(field->type_id)) {
                            // The field uses the stable alias so edits and navigation target the declared prototype;
                            // this adjacent comment preserves the full recovered signature for source inspection.
                            result += std::string{indent} + "// Prototype: " +
                                      comment(context.source_type_declaration(
                                          prototype_type->id, "*" + emitted_field_name(field))) + "\n";
                        }
                        if (needs_storage_overlay) {
                            result += std::string{indent} + "union {\n" + std::string{indent} + "    " + declaration +
                                      field_annotation + "\n" + std::string{indent} + "    std::uint8_t " +
                                      next_padding_name() + "[" +
                                      std::to_string(field->length) + "];\n" + std::string{indent} + "};\n";
                            if (natural_size && *natural_size > field->length && !mismatch_uses_gap)
                                layout_assertions_valid = false;
                        } else {
                            // Unavailable fields carry their own leading newline so preprocessor diagnostics remain
                            // at column zero. Do not write the member indentation before that newline; it would leave
                            // trailing spaces on the otherwise blank line in generated headers.
                            if (declaration.starts_with('\n'))
                                result += declaration + field_annotation + "\n";
                            else
                                result += std::string{indent} + declaration + field_annotation + "\n";
                        }
                    };
                    const auto emit_bitfield_storage = [&](std::span<const core::DataTypeField* const> bit_fields,
                                                           std::string_view indent) {
                        std::uint64_t storage_length{};
                        for (const auto* bit_field : bit_fields)
                            storage_length = std::max<std::uint64_t>(storage_length, bit_field->length);
                        bool direct_layout_supported = storage_length == 1U || storage_length == 2U ||
                                                       storage_length == 4U || storage_length == 8U;
                        if (storage_length == 0U) {
                            storage_length = 1U;
                            layout_assertions_valid = false;
                        }
                        if (!direct_layout_supported)
                            layout_assertions_valid = false;
                        const auto storage_bits = std::min<std::uint64_t>(64U, storage_length * 8U);
                        const auto storage_width = storage_bits <= 8U    ? 8U
                                                   : storage_bits <= 16U ? 16U
                                                   : storage_bits <= 32U ? 32U
                                                                         : 64U;
                        std::vector<const core::DataTypeField*> ordered_bit_fields(bit_fields.begin(),
                                                                                   bit_fields.end());
                        std::ranges::stable_sort(ordered_bit_fields, [](const auto* left, const auto* right) {
                            return left->bit_offset < right->bit_offset ||
                                   (left->bit_offset == right->bit_offset && left->ordinal < right->ordinal);
                        });
                        const auto storage_type = "std::uint" + std::to_string(storage_width) + "_t";
                        std::uint64_t validation_cursor{};
                        for (const auto* bit_field : ordered_bit_fields) {
                            const auto bit_offset = static_cast<std::uint64_t>(bit_field->bit_offset);
                            const auto bit_size = static_cast<std::uint64_t>(bit_field->bit_size);
                            if (bit_offset < validation_cursor || bit_size == 0U || bit_size > storage_bits ||
                                bit_offset + bit_size > storage_bits) {
                                direct_layout_supported = false;
                                layout_assertions_valid = false;
                                continue;
                            }
                            validation_cursor = bit_offset + bit_size;
                        }
                        if (direct_layout_supported) {
                            std::uint64_t bit_cursor{};
                            for (const auto* bit_field : ordered_bit_fields) {
                                const auto bit_offset = static_cast<std::uint64_t>(bit_field->bit_offset);
                                const auto bit_size = static_cast<std::uint64_t>(bit_field->bit_size);
                                if (bit_offset > bit_cursor)
                                    result += std::string{indent} + storage_type + " : " +
                                              std::to_string(bit_offset - bit_cursor) + "; // synthetic bit padding\n";
                                result +=
                                    std::string{indent} + storage_type + " " + emitted_field_name(bit_field) + " : " +
                                    std::to_string(bit_size) + "; // offset " + std::to_string(bit_field->offset) +
                                    " | bit offset " + std::to_string(bit_field->bit_offset) + " | " +
                                    (bit_field->comment.empty() ? "No comment" : comment(bit_field->comment)) + "\n";
                                bit_cursor = bit_offset + bit_size;
                            }
                            if (bit_cursor < storage_bits)
                                result += std::string{indent} + storage_type + " : " +
                                          std::to_string(storage_bits - bit_cursor) +
                                          "; // trailing synthetic bit padding\n";
                            return;
                        }

                        // Keep an explicit byte overlay when the recovered range cannot be expressed as one
                        // complete compiler bitfield allocation unit.
                        result += std::string{indent} + "union {\n" + std::string{indent} + "    struct {\n";
                        std::uint64_t bit_cursor{};
                        for (const auto* bit_field : ordered_bit_fields) {
                            const auto bit_offset = static_cast<std::uint64_t>(bit_field->bit_offset);
                            const auto bit_size = static_cast<std::uint64_t>(bit_field->bit_size);
                            if (bit_offset < bit_cursor || bit_size == 0U || bit_size > storage_bits ||
                                bit_offset + bit_size > storage_bits) {
                                layout_assertions_valid = false;
                                result += std::string{indent} + "        " + storage_type + " " +
                                          emitted_field_name(bit_field) + "; // unsupported bit-field layout | " +
                                          (bit_field->comment.empty() ? "No comment" : comment(bit_field->comment)) +
                                          "\n";
                                continue;
                            }
                            if (bit_offset > bit_cursor)
                                result += std::string{indent} + "        " + storage_type + " : " +
                                          std::to_string(bit_offset - bit_cursor) + "; // synthetic bit padding\n";
                            result += std::string{indent} + "        " + storage_type + " " +
                                      emitted_field_name(bit_field) + " : " + std::to_string(bit_size) +
                                      "; // offset " + std::to_string(bit_field->offset) + " | bit offset " +
                                      std::to_string(bit_field->bit_offset) + " | " +
                                      (bit_field->comment.empty() ? "No comment" : comment(bit_field->comment)) + "\n";
                            bit_cursor = bit_offset + bit_size;
                        }
                        result += std::string{indent} + "    };\n" + std::string{indent} + "    std::uint8_t " +
                                  next_padding_name() + "[" + std::to_string(storage_length) + "];\n" +
                                  std::string{indent} + "};\n";
                    };

                    std::uint64_t cursor = 0U;
                    std::size_t index = 0U;
                    const auto member_storage_extent = [&](const core::DataTypeField* field) {
                        const auto layout = member_layouts.find(field);
                        if (field->length == 0U && layout != member_layouts.end() && !layout->second.invalid_type &&
                            is_zero_length_array_type(field->type_id))
                            return std::uint64_t{0U};
                        return std::max<std::uint64_t>(1U, field->length);
                    };
                    const auto component_field_extent = [&](const core::DataTypeField* field) {
                        auto extent = member_storage_extent(field);
                        if (field->bit_size == 0U && field->length != 0U) {
                            const auto& layout = member_layouts.at(field);
                            if (!layout.invalid_type && layout.natural_size && layout.natural_size_is_reliable)
                                extent = std::max<std::uint64_t>(extent, *layout.natural_size);
                        }
                        return extent;
                    };
                    const auto emitted_member_extent = [&](const core::DataTypeField* field) {
                        const auto& layout = member_layouts.at(field);
                        if (layout.natural_size && layout.natural_size_is_reliable)
                            return static_cast<std::uint64_t>(*layout.natural_size);
                        return member_storage_extent(field);
                    };
                    while (index < ordered_fields.size()) {
                        const auto component_start = static_cast<std::uint64_t>(ordered_fields[index]->offset);
                        std::uint64_t component_end =
                            component_start + component_field_extent(ordered_fields[index]);
                        std::size_t component_limit = index + 1U;
                        while (component_limit < ordered_fields.size() &&
                               ordered_fields[component_limit]->offset < component_end) {
                            component_end =
                                std::max(component_end,
                                         static_cast<std::uint64_t>(ordered_fields[component_limit]->offset) +
                                             component_field_extent(ordered_fields[component_limit]));
                            ++component_limit;
                        }
                        if (component_end > type.size)
                            layout_assertions_valid = false;
                        std::vector<const core::DataTypeField*> bit_fields;
                        std::vector<const core::DataTypeField*> ordinary_fields;
                        for (auto member = index; member < component_limit; ++member) {
                            const auto* candidate = ordered_fields[member];
                            (candidate->bit_size != 0U ? bit_fields : ordinary_fields).push_back(candidate);
                        }
                        if (component_start > cursor) {
                            emit_padding(component_start - cursor, "layout gap");
                            cursor = component_start;
                        }
                        const bool overlapping = component_limit - index > 1U;
                        auto bit_fields_by_range = bit_fields;
                        std::ranges::stable_sort(bit_fields_by_range, [](const auto* left, const auto* right) {
                            return left->bit_offset < right->bit_offset ||
                                   (left->bit_offset == right->bit_offset && left->ordinal < right->ordinal);
                        });
                        std::uint64_t bit_range_cursor{};
                        bool bit_ranges_are_disjoint = true;
                        for (const auto* bit_field : bit_fields_by_range) {
                            if (bit_field->bit_offset < bit_range_cursor)
                                bit_ranges_are_disjoint = false;
                            bit_range_cursor = std::max<std::uint64_t>(
                                bit_range_cursor, static_cast<std::uint64_t>(bit_field->bit_offset) + bit_field->bit_size);
                        }
                        const bool one_bitfield_storage =
                            ordinary_fields.empty() && !bit_fields.empty() && bit_ranges_are_disjoint &&
                            std::ranges::all_of(bit_fields, [first = bit_fields.front()](const auto* field) {
                                return field->offset == first->offset && field->length == first->length &&
                                       field->type_id == first->type_id;
                            });
                        const bool needs_storage_union = overlapping && !one_bitfield_storage;
                        const bool flatten_root_union = root_union && needs_storage_union && component_start == 0U &&
                                                       component_end == type.size && index == 0U &&
                                                       component_limit == ordered_fields.size();
                        if (needs_storage_union && !flatten_root_union)
                            result += "    union {\n";
                        const auto branch_indent =
                            needs_storage_union && !flatten_root_union ? std::string_view{"        "}
                                                                       : std::string_view{"    "};
                        if (needs_storage_union) {
                            using BitStorageKey = std::tuple<std::uint32_t, std::uint32_t, std::string>;
                            std::map<BitStorageKey, std::vector<const core::DataTypeField*>> bit_groups;
                            for (const auto* bit_field : bit_fields)
                                bit_groups[{bit_field->offset, bit_field->length, bit_field->type_id}].push_back(bit_field);
                            for (const auto& [storage, fields_at_offset] : bit_groups) {
                                const auto offset = std::get<0>(storage);
                                std::vector<const core::DataTypeField*> ordered_storage_fields = fields_at_offset;
                                std::ranges::stable_sort(ordered_storage_fields, [](const auto* left, const auto* right) {
                                    return left->bit_offset < right->bit_offset ||
                                           (left->bit_offset == right->bit_offset && left->ordinal < right->ordinal);
                                });
                                std::vector<std::vector<const core::DataTypeField*>> bit_alternatives;
                                std::vector<std::uint64_t> bit_alternative_ends;
                                for (const auto* field : ordered_storage_fields) {
                                    const auto bit_start = static_cast<std::uint64_t>(field->bit_offset);
                                    const auto bit_end = bit_start + field->bit_size;
                                    auto branch = std::ranges::find_if(bit_alternative_ends,
                                                                      [bit_start](std::uint64_t end) {
                                                                          return end <= bit_start;
                                                                      });
                                    const auto branch_index =
                                        static_cast<std::size_t>(branch - bit_alternative_ends.begin());
                                    if (branch == bit_alternative_ends.end()) {
                                        bit_alternatives.emplace_back();
                                        bit_alternative_ends.push_back(bit_end);
                                    } else {
                                        *branch = bit_end;
                                    }
                                    bit_alternatives[branch_index].push_back(field);
                                }
                                for (const auto& alternative : bit_alternatives) {
                                    result += std::string{branch_indent} + "struct {\n";
                                    if (offset > component_start)
                                        result += std::string{branch_indent} + "    std::uint8_t " + next_padding_name() +
                                                  "[" + std::to_string(offset - component_start) + "];\n";
                                    emit_bitfield_storage(alternative, std::string{branch_indent} + "    ");
                                    const auto branch_end = static_cast<std::uint64_t>(offset) +
                                                            std::get<1>(storage);
                                    if (branch_end < component_end)
                                        result += std::string{branch_indent} + "    std::uint8_t " + next_padding_name() +
                                                  "[" + std::to_string(component_end - branch_end) +
                                                  "]; // alternative extent (synthetic)\n";
                                    result += std::string{branch_indent} + "};\n";
                                }
                            }

                            // Interval coloring packs every set of disjoint fields into one recovered struct
                            // alternative. A wider overlapping field occupies another branch, with synthetic gaps
                            // making every branch span the same component extent in the emitted union.
                            std::vector<std::vector<const core::DataTypeField*>> alternatives;
                            std::vector<std::uint64_t> alternative_ends;
                            for (const auto* field : ordinary_fields) {
                                const auto field_start = static_cast<std::uint64_t>(field->offset);
                                const auto field_end = field_start + component_field_extent(field);
                                auto branch = std::ranges::find_if(alternative_ends, [field_start](std::uint64_t end) {
                                    return end <= field_start;
                                });
                                const auto branch_index = static_cast<std::size_t>(branch - alternative_ends.begin());
                                if (branch == alternative_ends.end()) {
                                    alternatives.emplace_back();
                                    alternative_ends.push_back(field_end);
                                } else {
                                    *branch = field_end;
                                }
                                alternatives[branch_index].push_back(field);
                            }
                            for (const auto& alternative : alternatives) {
                                if (alternative.size() == 1U) {
                                    const auto* field = alternative.front();
                                    const auto field_start = static_cast<std::uint64_t>(field->offset);
                                    if (field_start == component_start &&
                                        field_start + emitted_member_extent(field) == component_end) {
                                        emit_member_storage(field, branch_indent, true);
                                        continue;
                                    }
                                }
                                result += std::string{branch_indent} + "struct {\n";
                                auto branch_cursor = component_start;
                                for (const auto* field : alternative) {
                                    const auto field_start = static_cast<std::uint64_t>(field->offset);
                                    if (field_start > branch_cursor)
                                        result += std::string{branch_indent} + "    std::uint8_t " +
                                                  next_padding_name() + "[" +
                                                  std::to_string(field_start - branch_cursor) +
                                                  "]; // alternative gap (synthetic)\n";
                                    emit_member_storage(field, std::string{branch_indent} + "    ", true);
                                    branch_cursor = field_start + emitted_member_extent(field);
                                }
                                if (branch_cursor < component_end)
                                    result += std::string{branch_indent} + "    std::uint8_t " + next_padding_name() +
                                              "[" + std::to_string(component_end - branch_cursor) +
                                              "]; // alternative extent (synthetic)\n";
                                result += std::string{branch_indent} + "};\n";
                            }
                            if (!flatten_root_union)
                                result += "    };\n";
                        } else if (!bit_fields.empty()) {
                            emit_bitfield_storage(bit_fields, branch_indent);
                        }
                        bool standalone_member_uses_layout_gap = false;
                        if (!overlapping && bit_fields.empty() && ordinary_fields.size() == 1U) {
                            const auto* field = ordinary_fields.front();
                            const auto& layout = member_layouts.at(field);
                            standalone_member_uses_layout_gap =
                                field->length != 0U && layout.natural_size && layout.natural_size_is_reliable &&
                                static_cast<std::uint64_t>(field->offset) + *layout.natural_size <= type.size;
                            emit_member_storage(field, branch_indent, standalone_member_uses_layout_gap);
                        }
                        auto emitted_component_end = component_end;
                        if (!overlapping && bit_fields.empty() && ordinary_fields.size() == 1U) {
                            const auto* field = ordinary_fields.front();
                            const auto& layout = member_layouts.at(field);
                            if (standalone_member_uses_layout_gap)
                                emitted_component_end = static_cast<std::uint64_t>(field->offset) +
                                                        *layout.natural_size;
                        }
                        cursor = std::max(cursor, emitted_component_end);
                        index = component_limit;
                    }
                    if (type.size > cursor)
                        emit_padding(static_cast<std::uint64_t>(type.size) - cursor, "trailing layout gap");
                    // MSVC models LARGE_INTEGER as a union around QuadPart and freely casts integer offsets to and
                    // from that union. Keep the recovered eight-byte storage layout, while giving C++ those scalar
                    // conversions so generated WinAPI calls remain valid without rewriting every use site.
                    if (type.name == "_LARGE_INTEGER") {
                        result += "    constexpr _LARGE_INTEGER() noexcept {}\n";
                        result += "    template <typename Value> requires (::std::is_integral_v<Value>)\n";
                        // The union can be materialized outside the original WinNT namespace (for example as a
                        // PDB-global aggregate). Refer to its actual storage member so the helper remains valid in
                        // either namespace layout and does not depend on an unrelated platform typedef header.
                        result += "    constexpr _LARGE_INTEGER(Value value) noexcept : QuadPart(static_cast<decltype(QuadPart)>(value)) {}\n";
                        result += "    constexpr operator decltype(QuadPart)() const noexcept { return QuadPart; }\n";
                    }
                    result += "};\n#pragma pack(pop)\n";
                    if (layout_assertions_valid) {
                        result += "#ifdef RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT\n";
                        if (type.size != 0 && (type.alignment == 0U || type.size % type.alignment == 0U))
                            result += "static_assert(sizeof(" + type_name + ") == " + std::to_string(type.size) +
                                      ", \"ReCode type size mismatch: " + type_name + "\");\n";
                        if (type.alignment != 0 && (type.size == 0U || type.size % type.alignment == 0U))
                            result += "static_assert(alignof(" + type_name + ") == " + std::to_string(type.alignment) +
                                      ", \"ReCode type alignment mismatch: " + type_name + "\");\n";
                        for (const auto& field : type.fields)
                            if (field.bit_size == 0 && !is_zero_length_array_type(field.type_id))
                                result +=
                                    "static_assert(offsetof(" + type_name + ", " +
                                    emitted_field_name(std::addressof(field)) + ") == " + std::to_string(field.offset) +
                                    ", \"ReCode field offset mismatch: " + emitted_field_name(std::addressof(field)) +
                                    "\");\n";
                        result += "#endif // RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT\n";
                    }
                    break;
                }
                case core::DataTypeKind::enumeration: {
                    const auto signed_type = type.signed_value ? "int" : "uint";
                    const auto width = type.size * 8U;
                    result += "enum class " + type_name + " : std::" + signed_type + std::to_string(width) + "_t {\n";
                    for (const auto& value : type.enum_values)
                        result += "    " + TypeRendering::source_identifier(value.name) + " = " +
                                  std::to_string(value.value) + "," + " // " +
                                  (value.comment.empty() ? "No comment" : comment(value.comment)) + "\n";
                    result += "};\n";
                    result += "#ifdef RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT\n";
                    if (type.size != 0)
                        result += "static_assert(sizeof(" + type_name + ") == " + std::to_string(type.size) +
                                  ", \"ReCode enum size mismatch: " + type_name + "\");\n";
                    if (type.alignment != 0)
                        result += "static_assert(alignof(" + type_name + ") == " + std::to_string(type.alignment) +
                                  ", \"ReCode enum alignment mismatch: " + type_name + "\");\n";
                    result += "#endif // RECODE_VALIDATE_IMPORTED_TYPE_LAYOUT\n";
                    break;
                }
                case core::DataTypeKind::typedef_type: {
                    const auto* target = context.find_type ? context.find_type(type.element_type) : nullptr;
                    const auto* pointer_target =
                        target != nullptr && target->kind == core::DataTypeKind::pointer && context.find_type
                            ? context.find_type(target->element_type)
                            : nullptr;
                    const bool is_gzf_function_type =
                        (target != nullptr && target->kind == core::DataTypeKind::function_definition &&
                         target->source_archive && *target->source_archive == "ghidra.gzf") ||
                        (pointer_target != nullptr && pointer_target->kind == core::DataTypeKind::function_definition &&
                         pointer_target->source_archive && *pointer_target->source_archive == "ghidra.gzf");
                    const auto target_path = target == nullptr ? std::nullopt : type_source_path(context, target->id);
                    const auto function_type_path =
                        target != nullptr && target->kind == core::DataTypeKind::function_definition
                            ? target_path
                            : pointer_target != nullptr ? type_source_path(context, pointer_target->id) : std::nullopt;
                    const bool omitted_gzf_function_dependency =
                        is_gzf_function_type && context.source_type_declaration && function_type_path &&
                        dependency_is_omitted(*function_type_path);
                    const auto has_self_contained_alias_target = [&](const auto& self, std::string_view id,
                                                                     std::set<std::string>& visited) -> bool {
                        const auto* candidate = context.find_type ? context.find_type(id) : nullptr;
                        if (candidate == nullptr || !visited.emplace(candidate->id).second)
                            return false;
                        if (candidate->kind == core::DataTypeKind::pointer)
                            return self(self, candidate->element_type, visited);
                        if (candidate->kind == core::DataTypeKind::typedef_type)
                            return candidate->source_archive && *candidate->source_archive == "ghidra.gzf" &&
                                   self(self, candidate->element_type, visited);
                        return candidate->kind == core::DataTypeKind::void_type ||
                               candidate->kind == core::DataTypeKind::boolean ||
                               candidate->kind == core::DataTypeKind::signed_integer ||
                               candidate->kind == core::DataTypeKind::unsigned_integer ||
                               candidate->kind == core::DataTypeKind::floating_point;
                    };
                    std::set<std::string> alias_target_path;
                    alias_target_path.emplace(type.id);
                    const bool omitted_typedef_dependency =
                        !is_gzf_function_type && target != nullptr &&
                        target->kind == core::DataTypeKind::typedef_type && !target->element_type.empty() &&
                        context.source_type_declaration && target_path && dependency_is_omitted(*target_path) &&
                        has_self_contained_alias_target(has_self_contained_alias_target, target->element_type,
                                                        alias_target_path);
                    // An omitted edge in a cyclic header graph cannot provide the referenced typedef's name. Keep the
                    // canonical declaration for this typedef, but spell a simple imported alias through its target so
                    // the owning header does not depend on a later include to define that name (for example,
                    // HLOCAL = HANDLE = void_t*).
                    // Keep a true typedef as a name-to-name relationship unless its defining header is unavailable.
                    // A GZF function definition is a function type; only a pointer descriptor adds indirection.
                    const auto aliased_type =
                        omitted_typedef_dependency ? context.source_type_declaration(target->element_type, {})
                        : omitted_gzf_function_dependency ? context.source_type_declaration(type.element_type, {})
                                                          : context.source_type_spelling(type.element_type);
                    result += "using " + type_name + " = " + aliased_type + ";\n";
                    break;
                }
                case core::DataTypeKind::function_definition:
                    if (!type.function_signature) {
                        const auto function_spelling = type.source_archive && *type.source_archive == "ghidra.gzf"
                                                           ? std::string{"void()"}
                                                           : std::string{"void(*)()"};
                        result += "using " + type_name + " = " + function_spelling + ";\n";
                        break;
                    }
                    if (type.source_archive && *type.source_archive == "ghidra.gzf") {
                        // Ghidra's function definition is a function type. Explicit pointer wrappers in the archive
                        // must remain explicit so `_func *` does not become a pointer-to-function-pointer.
                        const auto function_type = context.source_type_declaration(type.id, "");
                        result += "using " + type_name + " = " + function_type + ";\n";
                        break;
                    }
                    result += "using " + type_name + " = " +
                              context.source_type_spelling(
                                  resolve_imported_signature_typedef(type.function_signature->return_type)) + "(*) (";
                    for (std::size_t index = 0; index < type.function_signature->parameters.size(); ++index) {
                        if (index != 0)
                            result += ", ";
                        const auto& parameter = type.function_signature->parameters[index];
                        if (context.source_type_declaration && !parameter.name.empty())
                            result += context.source_type_declaration(
                                resolve_imported_signature_typedef(parameter.type_id),
                                                                      TypeRendering::source_identifier(parameter.name));
                        else
                            result += context.source_type_spelling(
                                resolve_imported_signature_typedef(parameter.type_id));
                    }
                    if (type.function_signature->variadic) {
                        if (!type.function_signature->parameters.empty())
                            result += ", ";
                        result += "...";
                    }
                    result += ");\n";
                    break;
                default:
                    if (type.kind == core::DataTypeKind::void_type)
                        result += "using " + type_name + " = void;\n";
                    else if (type.kind == core::DataTypeKind::boolean)
                        result += "using " + type_name + " = bool;\n";
                    else if (type.kind == core::DataTypeKind::floating_point)
                        result += "using " + type_name + " = " + (type.size == 8U ? "double" : "float") + ";\n";
                    else if (type.kind == core::DataTypeKind::unknown) {
                        // Keep unavailable imported semantics visible while retaining the archived object extent.
                        const auto width = std::max<std::uint32_t>(1U, type.size);
                        result += "using " + type_name + " = ::re::unknown_bytes<" + std::to_string(width) + "U>;\n";
                    } else {
                        const auto width = std::min<std::uint32_t>(64, std::max<std::uint32_t>(8, type.size * 8));
                        const auto integer_type = type.kind == core::DataTypeKind::signed_integer ? "int" : "uint";
                        result += "using " + type_name + " = std::" + integer_type + std::to_string(width) + "_t;\n";
                    }
                    break;
            }
            result += "// </recode-type>\n\n";
            result += "#endif // " + declaration_guard + "\n\n";
        }
        result += close_namespaces(emitted_namespace);
        // The decompiler emits `code **` for indirect calls with no recovered prototype. A plain function type keeps
        // its existing `(**(code **)slot)()` expressions valid C++ while preserving the x64 RAX result width.
        // Emit this compatibility declaration only in the primitive header and only when no canonical `code` type
        // already owns the spelling, so a user-provided declaration is never duplicated.
        const bool already_declares_code =
            std::ranges::any_of(types, [](const auto& type) { return type.name == "code"; });
        if (relative_path == "types/builtins.h" && !already_declares_code) {
            result += "// Unprototyped decompiler function type used by indirect calls.\n"
                      "using code = ::std::uint64_t(...);\n";
        }
        if (relative_path == "types/builtins.h") {
            result += "\n// Ghidra's Windows C printer uses this typedef spelling for the C++ wchar_t builtin.\n"
                      "using wchar_t_ = wchar_t;\n"
                      "using unkint7 = ::std::uint64_t;\n"
                      "\nnamespace re {\n"
                      "// A recovered path cannot continue after a P-code halt.\n"
                      "[[noreturn]] inline void halt() noexcept { ::std::abort(); }\n"
                      "[[noreturn]] inline void halt_baddata() noexcept { halt(); }\n"
                      "[[noreturn]] inline void halt_unimplemented() noexcept { halt(); }\n"
                      "[[noreturn]] inline void halt_missing() noexcept { halt(); }\n"
                      "\n"
                      "// Reads and writes recovered Ghidra subpieces at their little-endian byte offset.\n"
                      "template <::std::size_t Offset, ::std::size_t Width, typename Value>\n"
                      "class subpiece_reference {\n"
                      "    static_assert(Width > 0U && Width <= 16U);\n"
                      "    using ScalarResult = ::std::conditional_t<(Width <= 1U), ::std::uint8_t,\n"
                      "        ::std::conditional_t<(Width <= 2U), ::std::uint16_t,\n"
                      "        ::std::conditional_t<(Width <= 4U), ::std::uint32_t, ::std::uint64_t>>>;\n"
                      "    using Result = ::std::conditional_t<(Width <= 8U), ScalarResult, ::std::array<::std::uint8_t, Width>>;\n"
                      "public:\n"
                      "    explicit subpiece_reference(Value& value) noexcept : value_(&value) {}\n"
                      "    [[nodiscard]] operator Result() const noexcept {\n"
                      "        const auto address = reinterpret_cast<::std::uintptr_t>(value_) + Offset;\n"
                      "        const auto* bytes = reinterpret_cast<const ::std::uint8_t*>(address);\n"
                      "        if constexpr (Width > 8U) {\n"
                      "            Result result{};\n"
                      "            for (::std::size_t index = 0; index < Width; ++index) result[index] = bytes[index];\n"
                      "            return result;\n"
                      "        } else {\n"
                      "        ::std::uint64_t bits{};\n"
                      "        for (::std::size_t index = 0; index < Width; ++index)\n"
                      "            bits |= static_cast<::std::uint64_t>(bytes[index]) << (index * 8U);\n"
                      "        return static_cast<Result>(bits);\n"
                      "        }\n"
                      "    }\n"
                      "    subpiece_reference& operator=(Result value) noexcept {\n"
                      "        const auto address = reinterpret_cast<::std::uintptr_t>(value_) + Offset;\n"
                      "        auto* bytes = reinterpret_cast<::std::uint8_t*>(address);\n"
                      "        if constexpr (Width > 8U) {\n"
                      "            for (::std::size_t index = 0; index < Width; ++index) bytes[index] = value[index];\n"
                      "        } else {\n"
                      "        const auto bits = static_cast<::std::uint64_t>(value);\n"
                      "        for (::std::size_t index = 0; index < Width; ++index)\n"
                      "            bytes[index] = static_cast<::std::uint8_t>(bits >> (index * 8U));\n"
                      "        }\n"
                      "        return *this;\n"
                      "    }\n"
                      "    subpiece_reference& operator=(\n"
                      "        const subpiece_reference& other) noexcept {\n"
                      "        return *this = static_cast<Result>(other);\n"
                      "    }\n"
                      "    template <typename Other>\n"
                      "    subpiece_reference& operator=(const Other& other) noexcept {\n"
                      "        if constexpr (Width > 8U) {\n"
                      "            const auto* source = [&]() {\n"
                      "                if constexpr (requires { other.data(); }) return reinterpret_cast<const ::std::uint8_t*>(other.data());\n"
                      "                else return reinterpret_cast<const ::std::uint8_t*>(&other);\n"
                      "            }();\n"
                      "            const auto source_size = [&]() -> ::std::size_t {\n"
                      "                if constexpr (requires { other.data(); other.size(); }) return other.size() * sizeof(*other.data());\n"
                      "                else return sizeof(Other);\n"
                      "            }();\n"
                      "            const auto address = reinterpret_cast<::std::uintptr_t>(value_) + Offset;\n"
                      "            auto* bytes = reinterpret_cast<::std::uint8_t*>(address);\n"
                      "            for (::std::size_t index = 0; index < Width; ++index)\n"
                      "                bytes[index] = index < source_size ? source[index] : 0U;\n"
                      "            return *this;\n"
                      "        } else {\n"
                      "        return *this = static_cast<Result>(other);\n"
                      "        }\n"
                      "    }\n"
                      "    [[nodiscard]] const ::std::uint8_t* data() const noexcept {\n"
                      "        const auto address = reinterpret_cast<::std::uintptr_t>(value_) + Offset;\n"
                      "        return reinterpret_cast<const ::std::uint8_t*>(address);\n"
                      "    }\n"
                      "    [[nodiscard]] static constexpr ::std::size_t size() noexcept { return Width; }\n"
                      "private:\n"
                      "    Value* value_;\n"
                      "};\n"
                      "template <::std::size_t Offset, ::std::size_t Width, typename Value>\n"
                      "[[nodiscard]] inline auto subpiece(Value& value) noexcept {\n"
                      "    return subpiece_reference<Offset, Width, Value>{value};\n"
                      "}\n"
                      "template <::std::size_t Offset, ::std::size_t Width, typename Value>\n"
                      "[[nodiscard]] inline auto subpiece(const Value& value) noexcept {\n"
                      "    static_assert(Width > 0U && Width <= 16U);\n"
                      "    using ScalarResult = ::std::conditional_t<(Width <= 1U), ::std::uint8_t,\n"
                      "        ::std::conditional_t<(Width <= 2U), ::std::uint16_t,\n"
                      "        ::std::conditional_t<(Width <= 4U), ::std::uint32_t, ::std::uint64_t>>>;\n"
                      "    using Result = ::std::conditional_t<(Width <= 8U), ScalarResult, ::std::array<::std::uint8_t, Width>>;\n"
                      "    const auto address = reinterpret_cast<::std::uintptr_t>(&value) + Offset;\n"
                      "    const auto* bytes = reinterpret_cast<const ::std::uint8_t*>(address);\n"
                      "    if constexpr (Width > 8U) {\n"
                      "        Result result{};\n"
                      "        for (::std::size_t index = 0; index < Width; ++index) result[index] = bytes[index];\n"
                      "        return result;\n"
                      "    } else {\n"
                      "    ::std::uint64_t bits{};\n"
                      "    for (::std::size_t index = 0; index < Width; ++index)\n"
                      "        bits |= static_cast<::std::uint64_t>(bytes[index]) << (index * 8U);\n"
                      "    return static_cast<Result>(bits);\n"
                      "    }\n"
                      "}\n"
                      "} // namespace re\n";
            // Decompiler concatenation names encode the byte widths of their high and low operands. Emit a
            // bounded family for every supported result up to 64 bits, plus the one-operand form used by
            // partially recovered p-code expressions.
            for (std::uint32_t high_width = 1U; high_width <= 7U; ++high_width) {
                for (std::uint32_t low_width = 1U; high_width + low_width <= 8U; ++low_width) {
                    const auto name = "CONCAT" + std::to_string(high_width) + std::to_string(low_width);
                    const auto low_bits = low_width * 8U;
                    const auto result_size_bits = (high_width + low_width) * 8U;
                    const auto result_bits = result_size_bits <= 16U ? 16U : result_size_bits <= 32U ? 32U : 64U;
                    const auto high_mask = (std::uint64_t{1} << (high_width * 8U)) - 1U;
                    const auto low_mask = (std::uint64_t{1} << low_bits) - 1U;
                    result += "template <typename High, typename Low>\n"
                              "[[nodiscard]] constexpr ::std::uint" + std::to_string(result_bits) + "_t " + name +
                              "(High high, Low low) noexcept {\n"
                              "    return static_cast<::std::uint" + std::to_string(result_bits) +
                              "_t>(((static_cast<::std::uint64_t>(high) & " + std::to_string(high_mask) +
                              "ULL) << " + std::to_string(low_bits) +
                              "U) | (static_cast<::std::uint64_t>(low) & " + std::to_string(low_mask) +
                              "ULL));\n}\n";
                    result += "template <typename Value>\n"
                              "[[nodiscard]] constexpr ::std::uint64_t " + name +
                              "(Value value) noexcept { return static_cast<::std::uint64_t>(value); }\n";
                }
            }
            result += "\n// Extracts one byte from the first four-byte operand, as in Ghidra's SUBPIECE helper.\n"
                      "template <typename Value, typename Offset>\n"
                      "[[nodiscard]] constexpr ::std::uint8_t SUB41(Value value, Offset offset) noexcept {\n"
                      "    const auto byte_offset = static_cast<::std::size_t>(offset);\n"
                      "    if (byte_offset >= sizeof(Value)) return 0U;\n"
                      "    return static_cast<::std::uint8_t>(static_cast<::std::uint64_t>(value) >> (byte_offset * 8U));\n"
                      "}\n";
            result += "\nnamespace re {\n"
                      "// Stores an unknown-width scalar without widening its object representation.\n"
                      "template <::std::size_t Width>\n"
                      "struct unknown_bytes {\n"
                      "    static_assert(Width > 0U);\n"
                      "    ::std::uint8_t bytes[Width];\n"
                      "    constexpr unknown_bytes() noexcept = default;\n"
                      "    template <typename Value>\n"
                      "        requires ((::std::is_trivially_copyable_v<::std::remove_cvref_t<Value>> &&\n"
                      "                   !::std::is_same_v<::std::remove_cvref_t<Value>, unknown_bytes>) ||\n"
                      "                  requires(const Value& source) { source.data(); source.size(); })\n"
                      "    unknown_bytes(const Value& value) noexcept {\n"
                      "        ::std::memset(bytes, 0, Width);\n"
                      "        if constexpr (requires { value.data(); value.size(); }) {\n"
                      "            const auto source_size = value.size() * sizeof(*value.data());\n"
                      "            const auto copy_size = source_size < Width ? source_size : Width;\n"
                      "            ::std::memcpy(bytes, value.data(), copy_size);\n"
                      "        } else {\n"
                      "            const auto copy_size = sizeof(value) < Width ? sizeof(value) : Width;\n"
                      "            ::std::memcpy(bytes, ::std::addressof(value), copy_size);\n"
                      "        }\n"
                      "    }\n"
                      "    [[nodiscard]] constexpr operator ::std::uint64_t() const noexcept\n"
                      "        requires (Width <= sizeof(::std::uint64_t)) {\n"
                      "        ::std::uint64_t bits{};\n"
                      "        for (::std::size_t index = 0; index < Width; ++index)\n"
                      "            bits |= static_cast<::std::uint64_t>(bytes[index]) << (index * 8U);\n"
                      "        return bits;\n"
                      "    }\n"
                      "    template <typename Pointer>\n"
                      "        requires (::std::is_pointer_v<Pointer> && Width <= sizeof(Pointer))\n"
                      "    [[nodiscard]] explicit operator Pointer() const noexcept {\n"
                      "        Pointer value{};\n"
                      "        ::std::memcpy(::std::addressof(value), bytes, Width);\n"
                      "        return value;\n"
                      "    }\n"
                      "};\n"
                      "// Stores a source pointer whose encoded width differs from the target's native pointer width.\n"
                      "template <typename Pointee, ::std::size_t Width>\n"
                      "struct alignas((Width != 0U && (Width & (Width - 1U)) == 0U) ? Width : 1U) pointer_storage {\n"
                      "    static_assert(Width > 0U);\n"
                      "    ::std::byte bytes[Width];\n"
                      "};\n"
                      "// Layout-compatible wrapper for assignable vector-valued decompiler byte arrays.\n"
                      "template <typename Element, ::std::size_t Extent>\n"
                      "struct array {\n"
                      "    Element values[Extent];\n"
                      "    [[nodiscard]] constexpr Element& operator[](::std::size_t index) noexcept { return values[index]; }\n"
                      "    [[nodiscard]] constexpr const Element& operator[](::std::size_t index) const noexcept { return values[index]; }\n"
                      "    template <typename Index> requires (::std::is_integral_v<Index>)\n"
                      "    [[nodiscard]] constexpr Element& operator[](Index index) noexcept { return values[index]; }\n"
                      "    template <typename Index> requires (::std::is_integral_v<Index>)\n"
                      "    [[nodiscard]] constexpr const Element& operator[](Index index) const noexcept { return values[index]; }\n"
                      "    [[nodiscard]] constexpr Element* data() noexcept { return values; }\n"
                      "    [[nodiscard]] constexpr const Element* data() const noexcept { return values; }\n"
                      "    [[nodiscard]] static constexpr ::std::size_t size() noexcept { return Extent; }\n"
                      "    constexpr operator Element*() noexcept { return values; }\n"
                      "    constexpr operator const Element*() const noexcept { return values; }\n"
                      "    template <typename Pointer>\n"
                      "        requires (::std::is_pointer_v<Pointer>)\n"
                      "    constexpr operator Pointer() noexcept { return reinterpret_cast<Pointer>(values); }\n"
                      "    template <::std::size_t SourceExtent>\n"
                      "    constexpr array& operator=(const Element (&source)[SourceExtent]) noexcept {\n"
                      "        for (::std::size_t index = 0; index < Extent && index < SourceExtent; ++index)\n"
                      "            values[index] = source[index];\n"
                      "        return *this;\n"
                      "    }\n"
                      "    template <typename Source>\n"
                      "        requires requires(const Source& source) { source.data(); source.size(); }\n"
                      "    constexpr array& operator=(const Source& source) noexcept {\n"
                      "        const auto* source_bytes = reinterpret_cast<const ::std::uint8_t*>(source.data());\n"
                      "        const auto source_size = source.size() * sizeof(*source.data());\n"
                      "        auto* destination_bytes = reinterpret_cast<::std::uint8_t*>(values);\n"
                      "        for (::std::size_t index = 0; index < sizeof(values); ++index)\n"
                      "            destination_bytes[index] = index < source_size ? source_bytes[index] : 0U;\n"
                      "        return *this;\n"
                      "    }\n"
                      "    template <typename Value>\n"
                      "        requires (::std::is_integral_v<Value> || ::std::is_enum_v<Value> ||\n"
                      "                  ::std::is_floating_point_v<Value>)\n"
                      "    [[nodiscard]] constexpr operator Value() const noexcept {\n"
                      "        ::std::uint64_t bits{};\n"
                      "        for (::std::size_t index = 0; index < Extent && index < sizeof(Value) && index < 8U; ++index)\n"
                      "            bits |= static_cast<::std::uint64_t>(static_cast<::std::uint8_t>(values[index])) << (index * 8U);\n"
                      "        if constexpr (::std::is_floating_point_v<Value>) {\n"
                      "            if constexpr (sizeof(Value) == sizeof(::std::uint32_t))\n"
                      "                return ::std::bit_cast<Value>(static_cast<::std::uint32_t>(bits));\n"
                      "            else if constexpr (sizeof(Value) == sizeof(::std::uint64_t))\n"
                      "                return ::std::bit_cast<Value>(bits);\n"
                      "            else\n"
                      "                return Value{};\n"
                      "        } else {\n"
                      "            return static_cast<Value>(bits);\n"
                      "        }\n"
                      "    }\n"
                      "};\n"
                      "} // namespace re\n";
            // PrintC uses unkbyteN for anonymous unknown scalars. Standard widths already have a native
            // machine type, while odd widths need exact byte storage for subpiece offsets and CONCAT operands.
            for (const auto width : {1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U}) {
                const auto name = "unkbyte" + std::to_string(width);
                if (std::ranges::any_of(types, [&](const auto& type) { return type.name == name; }))
                    continue;
                result += "using " + name + " = ";
                if (std::has_single_bit(width))
                    result += "::std::uint" + std::to_string(width * 8U) + "_t;\n";
                else
                    result += "::re::unknown_bytes<" + std::to_string(width) + "U>;\n";
            }
            result += "\n// Preserves C-style integer promotion for arithmetic over scoped recovered enums.\n"
                      "template <typename Left, typename Right>\n"
                      "    requires (::std::is_enum_v<Left> && ::std::is_enum_v<Right>)\n"
                      "[[nodiscard]] constexpr auto operator-(Left left, Right right) noexcept {\n"
                      "    using LeftValue = ::std::underlying_type_t<Left>;\n"
                      "    using RightValue = ::std::underlying_type_t<Right>;\n"
                      "    return static_cast<LeftValue>(left) - static_cast<RightValue>(right);\n"
                      "}\n"
                      "template <typename Enum, typename Integer>\n"
                      "    requires (::std::is_enum_v<Enum> && ::std::is_integral_v<Integer>)\n"
                      "[[nodiscard]] constexpr auto operator-(Enum left, Integer right) noexcept {\n"
                      "    return static_cast<::std::underlying_type_t<Enum>>(left) - right;\n"
                      "}\n"
                      "template <typename Integer, typename Enum>\n"
                      "    requires (::std::is_integral_v<Integer> && ::std::is_enum_v<Enum>)\n"
                      "[[nodiscard]] constexpr auto operator-(Integer left, Enum right) noexcept {\n"
                      "    return left - static_cast<::std::underlying_type_t<Enum>>(right);\n"
                      "}\n";
        }
        if (relative_path == "types/builtins.h") {
            // Ghidra's Windows compiler spec uses these short spellings in decompiler C. Keep their LLP64 widths
            // explicit so the generated source does not depend on non-standard aliases from the host SDK.
            static constexpr std::array aliases{
                std::pair{std::string_view{"float4"}, std::string_view{"float"}},
                std::pair{std::string_view{"float8"}, std::string_view{"double"}},
                std::pair{std::string_view{"uint"}, std::string_view{"::std::uint32_t"}},
                std::pair{std::string_view{"ulong"}, std::string_view{"unsigned long"}},
                std::pair{std::string_view{"uchar"}, std::string_view{"::std::uint8_t"}},
                std::pair{std::string_view{"ushort"}, std::string_view{"::std::uint16_t"}},
            };
            for (const auto& [alias, target] : aliases) {
                const bool already_declared = std::ranges::any_of(types, [&](const auto& type) {
                    return type.namespace_name.empty() && source_type_name(context, type) == alias;
                });
                if (!already_declared)
                    result += "using " + std::string{alias} + " = " + std::string{target} + ";\n";
            }
            result += "\nnamespace re {\n"
                      "// P-code square root used by floating-point instruction lifting.\n"
                      "template <typename Value>\n"
                      "[[nodiscard]] inline auto sqrt(Value value) noexcept\n"
                      "    -> decltype(::std::sqrt(value)) { return ::std::sqrt(value); }\n"
                      "\n// Calls whose complete binary ABI could not be proven.\n"
                      "template <typename Value> Value unverified_call_target(Value value)\n"
                      "#if defined(RECODE_STRICT_MATERIALIZED_EXECUTION)\n"
                      "    = delete;\n"
                      "#else\n"
                      "    noexcept { return value; }\n"
                      "#endif\n"
                      "\n// Converts a proven integer register result without returning a C++ wrapper by ABI.\n"
                      "template <typename Target, typename Word>\n"
                      "[[nodiscard]] inline Target register_result_cast(Word value) noexcept {\n"
                      "    static_assert(::std::is_integral_v<Word>);\n"
                      "    if constexpr (::std::is_pointer_v<Target>) {\n"
                      "        static_assert(sizeof(Target) == sizeof(Word));\n"
                      "        return reinterpret_cast<Target>(value);\n"
                      "    } else {\n"
                      "        return static_cast<Target>(value);\n"
                      "    }\n"
                      "}\n"
                      "\n// Reconciles a recovered raw address result with the actual emitted callee declaration.\n"
                      "template <typename Target, typename Value>\n"
                      "[[nodiscard]] inline Target address_result_cast(Value value) noexcept {\n"
                      "    static_assert(::std::is_pointer_v<Target>);\n"
                      "    if constexpr (requires { static_cast<Target>(value); }) {\n"
                      "        return static_cast<Target>(value);\n"
                      "    } else {\n"
                      "        static_assert(::std::is_pointer_v<Value> || ::std::is_integral_v<Value>);\n"
                      "        static_assert(sizeof(Value) == sizeof(Target));\n"
                      "        return reinterpret_cast<Target>(value);\n"
                      "    }\n"
                      "}\n"
                      "\n// Preserve address bits when a separately emitted global is a pointer-width integer.\n"
                      "// Otherwise keep the original pointer value and ordinary C++ assignment semantics.\n"
                      "template <typename Target, typename Value>\n"
                      "[[nodiscard]] inline auto address_store_value(Value value) noexcept {\n"
                      "    if constexpr (::std::is_pointer_v<Value> && ::std::is_integral_v<Target> &&\n"
                      "                  !::std::is_same_v<::std::remove_cv_t<Target>, bool>) {\n"
                      "        if constexpr (sizeof(Target) == sizeof(Value))\n"
                      "            return reinterpret_cast<Target>(value);\n"
                      "        else\n"
                      "            return value;\n"
                      "    } else {\n"
                      "        return value;\n"
                      "    }\n"
                      "}\n"
                      "\n// Compile-only fallbacks for user-defined operations in the active SLEIGH language.\n"
                      "namespace userop_detail {\n"
                      "template <typename... Arguments>\n"
                      "[[nodiscard]] inline auto fallback(Arguments&&... arguments) noexcept {\n"
                      "#if defined(RECODE_STRICT_MATERIALIZED_EXECUTION)\n"
                      "    static_assert(sizeof...(Arguments) != sizeof...(Arguments),\n"
                      "                  \"Unsupported SLEIGH operation in runnable recovered source\");\n"
                      "#endif\n"
                      "    if constexpr (sizeof...(Arguments) == 0U)\n"
                      "        return ::std::uint64_t{};\n"
                      "    else\n"
                      "        return ::std::get<0>(::std::forward_as_tuple(::std::forward<Arguments>(arguments)...));\n"
                      "}\n"
                      "} // namespace userop_detail\n"
                      "} // namespace re\n";
            const auto is_cpp_identifier = [](std::string_view name) {
                if (name.empty())
                    return false;
                const auto is_alpha_or_underscore = [](unsigned char character) {
                    return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                           character == '_';
                };
                if (!is_alpha_or_underscore(static_cast<unsigned char>(name.front())))
                    return false;
                return std::ranges::all_of(name.substr(1U), [&](unsigned char character) {
                    return is_alpha_or_underscore(character) || (character >= '0' && character <= '9');
                });
            };
            std::unordered_set<std::string> emitted_user_operations;
            for (const auto& operation : context.builtin_user_operation_names) {
                if (!is_cpp_identifier(operation) || !emitted_user_operations.emplace(operation).second)
                    continue;
                result += "template <typename... Arguments>\n"
                          "[[nodiscard]] inline auto " + operation +
                          "(Arguments&&... arguments) noexcept {\n"
                          "    return re::userop_detail::fallback(\n"
                          "        ::std::forward<Arguments>(arguments)...);\n"
                          "}\n";
            }
        }
        qualify_standard_namespace(result);
        return result;
    }

    /// Makes standard-library type references independent of recovered namespaces named `std`.
    /// @param text Generated header text that may place declarations inside namespaces such as `ClassDataTypes::std`.
    static void qualify_standard_namespace(std::string& text) {
        const auto is_identifier_character = [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_';
        };
        std::size_t cursor{};
        while ((cursor = text.find("std::", cursor)) != std::string::npos) {
            const bool follows_identifier = cursor != 0U &&
                                            is_identifier_character(static_cast<unsigned char>(text[cursor - 1U]));
            if (!follows_identifier && (cursor == 0U || text[cursor - 1U] != ':')) {
                text.insert(cursor, "::");
                cursor += 7U;
            } else {
                cursor += 5U;
            }
        }
    }

    /// Derives a usable declaration bound for initialized character arrays.
    /// @param initializer Exact initializer text emitted by the adjacent global definition.
    /// @param type Current global type descriptor, when one is available.
    /// @param symbol_size Mapped byte extent, used as a final bound for one-byte characters.
    /// @return A C++ bound expression or element count, or no value when no extent can be proven.
    [[nodiscard]] static std::optional<std::string> global_char_array_bound(
        std::string_view initializer, const core::DataTypeDescriptor* type, std::uint32_t symbol_size) {
        while (!initializer.empty() &&
               std::isspace(static_cast<unsigned char>(initializer.front())) != 0)
            initializer.remove_prefix(1U);
        while (!initializer.empty() &&
               std::isspace(static_cast<unsigned char>(initializer.back())) != 0)
            initializer.remove_suffix(1U);

        // String literals are valid constant expressions for sizeof and preserve their terminating null byte.
        constexpr std::array<std::string_view, 5U> string_literal_prefixes{"\"", "u8\"", "u\"", "U\"", "L\""};
        if (std::ranges::any_of(string_literal_prefixes,
                                [initializer](std::string_view prefix) { return initializer.starts_with(prefix); }))
            return "sizeof(" + std::string{initializer} + ")";

        // Generated byte snapshots use simple cast expressions in braces. Count only top-level clauses so commas
        // inside nested aggregates, calls, and quoted strings do not change the inferred definition's array bound.
        if (initializer.size() >= 2U && initializer.front() == '{' && initializer.back() == '}') {
            std::size_t brace_depth{};
            std::size_t parenthesis_depth{};
            std::size_t bracket_depth{};
            std::size_t element_count{};
            bool element_has_token{};
            char active_quote{};
            bool escaped{};
            for (std::size_t index{1U}; index + 1U < initializer.size(); ++index) {
                const auto character = initializer[index];
                if (active_quote != '\0') {
                    element_has_token = true;
                    if (escaped) {
                        escaped = false;
                    } else if (character == '\\') {
                        escaped = true;
                    } else if (character == active_quote) {
                        active_quote = '\0';
                    }
                    continue;
                }
                if (character == '"' || character == '\'') {
                    active_quote = character;
                    element_has_token = true;
                    continue;
                }
                if (character == '(') {
                    ++parenthesis_depth;
                } else if (character == ')' && parenthesis_depth > 0U) {
                    --parenthesis_depth;
                } else if (character == '[') {
                    ++bracket_depth;
                } else if (character == ']' && bracket_depth > 0U) {
                    --bracket_depth;
                } else if (character == '{') {
                    ++brace_depth;
                } else if (character == '}' && brace_depth > 0U) {
                    --brace_depth;
                } else if (character == ',' && brace_depth == 0U && parenthesis_depth == 0U &&
                           bracket_depth == 0U) {
                    if (element_has_token)
                        ++element_count;
                    element_has_token = false;
                    continue;
                }
                if (std::isspace(static_cast<unsigned char>(character)) == 0)
                    element_has_token = true;
            }
            if (element_has_token)
                ++element_count;
            if (element_count > 0U)
                return std::to_string(element_count);
        }

        if (type != nullptr && type->kind == core::DataTypeKind::array && type->element_count > 0U)
            return std::to_string(type->element_count);
        if (symbol_size > 0U)
            return std::to_string(symbol_size);
        return std::nullopt;
    }

    /// Renders stable global declarations and their canonical type-header dependencies.
    /// @param symbols Symbols to resolve, index, or include in the result.
    /// @param context Generation options and project facts used to build source artifacts.
    /// @param global_type_overrides Session-local type selections applied by stable symbol identity.
    /// @param renamed_symbol_id Optional symbol whose process-local name override is applied without copying the map.
    /// @param renamed_symbol_name Effective spelling for `renamed_symbol_id` when supplied.
    [[nodiscard]] static std::string render_global_file(
        const std::map<std::string, core::GeneratedGlobalSymbol>& symbols, const GeneratedSourceTextContext& context,
        const std::map<std::string, std::string>& global_type_overrides = {}, std::string_view renamed_symbol_id = {},
        std::string_view renamed_symbol_name = {}, const core::GeneratedSourceFile* file_layout = nullptr,
        const std::map<std::string, std::string>& initializer_expressions = {},
        std::span<const std::string> initializer_header_paths = {}, bool declarations_only = false,
        std::string_view definition_header_path = {}, bool inline_definitions = true,
        const std::map<std::string, std::vector<std::string>>& initializer_comments = {},
        std::vector<core::SourceMaterializationGlobalLinkageRequest>* emitted_linkages = nullptr) {
        // Persisted string facts identify literal storage, while a user-selected current type takes precedence so
        // changing a string symbol to an array, pointer, or scalar immediately restores ordinary typed emission.
        const auto is_string_data_symbol = [&](const core::GeneratedGlobalSymbol& symbol) {
            const auto override = global_type_overrides.find(symbol.id);
            if (override == global_type_overrides.end() && context.is_string_data_at_address &&
                context.is_string_data_at_address(symbol.space, symbol.address))
                return true;
            const auto type_id = override == global_type_overrides.end() ? std::string_view{symbol.type_id}
                                                                         : std::string_view{override->second};
            if (type_id.empty() || !context.find_type)
                return false;
            const auto* type = context.find_type(type_id);
            return type != nullptr && TypeRendering::is_string_type_name(type->name);
        };
        std::string result = "// Generated by ReCode C++23 global projection.\n";
        if (declarations_only)
            result += "#pragma once\n";
        std::set<std::string> dependencies;
        const auto& source_files = context.generated_source_files;
        const auto primitive_file = std::ranges::find(source_files, "generated-source:types/builtins.h", &core::GeneratedSourceFile::id);
        const bool has_primitive_file = primitive_file != source_files.end();
        if (has_primitive_file)
            dependencies.insert(std::filesystem::path(primitive_file->relative_path).generic_string());
        else
            result += "\n#include <cstdint>\n";
        /// Recursively collects emitted type headers while avoiding cycles in malformed type graphs.
        const std::function<void(std::string_view, std::set<std::string>&)> add_dependency =
            [&](std::string_view type_id, std::set<std::string>& visited) {
                if (!visited.insert(std::string{type_id}).second)
                    return;
                const auto type = context.find_type(type_id);
                if (!type)
                    return;
                if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) {
                    add_dependency(type->element_type, visited);
                    return;
                }
                if (const auto path = type_source_path(context, type->id))
                    dependencies.insert(std::filesystem::path(*path).generic_string());
                if (!type->element_type.empty())
                    add_dependency(type->element_type, visited);
                if (type->function_signature) {
                    add_dependency(type->function_signature->return_type, visited);
                    for (const auto& parameter : type->function_signature->parameters)
                        add_dependency(parameter.type_id, visited);
                }
                for (const auto& field : type->fields)
                    add_dependency(field.type_id, visited);
            };
        for (const auto& [symbol_id, symbol] : symbols) {
            // PE import-address-table cells are linker implementation details; the DLL function declaration and
            // import library now represent that linkage, so these cells must never become C++ globals.
            if (symbol.name.starts_with("__imp_"))
                continue;
            if (is_string_data_symbol(symbol) && initializer_expressions.contains(symbol_id))
                continue;
            const auto override = global_type_overrides.find(symbol_id);
            const auto type_id = override == global_type_overrides.end() ? std::string_view{symbol.type_id}
                                                                         : std::string_view{override->second};
            if (!type_id.empty()) {
                std::set<std::string> visited;
                add_dependency(type_id, visited);
            }
        }
        if (!declarations_only)
            for (const auto& path : initializer_header_paths)
                if (!path.empty())
                    dependencies.insert(std::filesystem::path(path).generic_string());
        if (!declarations_only && !definition_header_path.empty())
            result += "\n#include \"" + std::string{definition_header_path} + "\"\n";
        for (const auto& include_path : dependencies)
            result += "#include \"" + include_path + "\"\n";
        if (!declarations_only && !initializer_expressions.empty())
            result += "#include <bit>\n#include <cstdint>\n";
        if (!dependencies.empty())
            result.push_back('\n');
        else if (!initializer_expressions.empty())
            result.push_back('\n');

        std::vector<const core::GeneratedGlobalSymbol*> ordered_symbols;
        ordered_symbols.reserve(symbols.size());
        for (const auto& [unused, symbol] : symbols) {
            static_cast<void>(unused);
            if (symbol.name.starts_with("__imp_"))
                continue;
            ordered_symbols.push_back(&symbol);
        }
        /// Resolves the emitted name used both by deterministic sorting and namespace grouping.
        const auto effective_name = [renamed_symbol_id, renamed_symbol_name](const auto* symbol) {
            return symbol->id == renamed_symbol_id ? renamed_symbol_name : std::string_view{symbol->name};
        };
        std::unordered_map<std::string, std::size_t> manual_ordinals;
        const bool globally_group_globals_by_namespace =
            file_layout != nullptr && file_layout->order_mode == core::GeneratedSourceOrderMode::automatic &&
            file_layout->group_by_namespace;
        if (file_layout != nullptr && file_layout->order_mode == core::GeneratedSourceOrderMode::manual) {
            manual_ordinals.reserve(file_layout->members.size());
            for (std::size_t ordinal{}; ordinal < file_layout->members.size(); ++ordinal) {
                const auto& member = file_layout->members[ordinal];
                if (member.entity_kind == core::GeneratedSourceEntityKind::global &&
                    member.role == core::GeneratedSourceEntityRole::declaration)
                    manual_ordinals.try_emplace(member.entity_id, ordinal);
            }
        }
        const auto namespace_rank = [&](std::string_view name_space) {
            if (!globally_group_globals_by_namespace)
                return std::size_t{};
            const auto explicit_order = std::ranges::find(file_layout->namespace_order, name_space);
            if (explicit_order != file_layout->namespace_order.end())
                return static_cast<std::size_t>(explicit_order - file_layout->namespace_order.begin());
            return file_layout->namespace_order.size();
        };
        if (file_layout != nullptr && file_layout->order_mode == core::GeneratedSourceOrderMode::manual) {
            std::ranges::stable_sort(ordered_symbols, [&](const auto* left, const auto* right) {
                return manual_ordinals[left->id] < manual_ordinals[right->id];
            });
        } else if (file_layout != nullptr) {
            std::ranges::sort(ordered_symbols, [&](const auto* left, const auto* right) {
                if (globally_group_globals_by_namespace) {
                    const auto left_rank = namespace_rank(left->namespace_name);
                    const auto right_rank = namespace_rank(right->namespace_name);
                    if (left_rank != right_rank)
                        return left_rank < right_rank;
                    if (left->namespace_name != right->namespace_name)
                        return left->namespace_name < right->namespace_name;
                }
                return std::tuple{effective_name(left), std::string_view{left->id}, std::string_view{left->space},
                                  left->address} < std::tuple{effective_name(right), std::string_view{right->id},
                                                              std::string_view{right->space}, right->address};
            });
        } else {
            // Legacy callers retain the stable address order until their file has an explicit layout record.
            std::ranges::sort(ordered_symbols, [&](const auto* left, const auto* right) {
                return std::tuple{std::string_view{left->space}, left->address, effective_name(left)} <
                       std::tuple{std::string_view{right->space}, right->address, effective_name(right)};
            });
        }
        const auto global_namespace_components = [](std::string_view name_space) {
            std::vector<std::string_view> components;
            std::size_t begin{};
            while (begin < name_space.size()) {
                const auto separator = name_space.find("::", begin);
                const auto end = separator == std::string_view::npos ? name_space.size() : separator;
                components.push_back(name_space.substr(begin, end - begin));
                if (separator == std::string_view::npos)
                    break;
                begin = separator + 2U;
            }
            return components;
        };
        const auto transition_global_namespace = [](std::vector<std::string>& open_components,
                                                    const std::vector<std::string_view>& requested_components) {
            std::size_t common_prefix{};
            while (common_prefix < open_components.size() && common_prefix < requested_components.size() &&
                   open_components[common_prefix] == requested_components[common_prefix])
                ++common_prefix;
            std::string result;
            while (open_components.size() > common_prefix) {
                result += "} // namespace " + open_components.back() + "\n";
                open_components.pop_back();
            }
            while (open_components.size() < requested_components.size()) {
                const auto component = requested_components[open_components.size()];
                result += "namespace " + std::string{component} + " {\n";
                open_components.emplace_back(component);
            }
            return result;
        };
        std::string grouped_namespace;
        std::vector<std::string> open_namespace_components;
        std::unordered_map<std::string, std::size_t> global_name_counts;
        global_name_counts.reserve(ordered_symbols.size());
        for (const auto* symbol : ordered_symbols) {
            const auto qualified_name = TypeRendering::source_global_qualified_name(
                effective_name(symbol), symbol->namespace_name, symbol->id, context.source_namespace_name);
            ++global_name_counts[qualified_name];
        }
        std::unordered_set<std::string> emitted_global_names;
        emitted_global_names.reserve(global_name_counts.size());
        for (const auto* symbol : ordered_symbols) {
            const auto& name = effective_name(symbol);
            auto qualified_name = TypeRendering::source_global_qualified_name(
                name, symbol->namespace_name, symbol->id, context.source_namespace_name);
            if (global_name_counts[qualified_name] > 1U && !emitted_global_names.emplace(qualified_name).second) {
                const auto separator = qualified_name.rfind("::");
                const auto leaf = separator == std::string::npos ? qualified_name
                                                                  : qualified_name.substr(separator + 2U);
                const auto disambiguated = TypeRendering::source_global_disambiguated_identifier(leaf, symbol->id);
                qualified_name = separator == std::string::npos ? disambiguated
                                                                 : qualified_name.substr(0U, separator + 2U) + disambiguated;
            }
            const auto namespace_separator = qualified_name.rfind("::");
            const auto emitted_namespace = namespace_separator == std::string::npos
                                               ? std::string{}
                                               : qualified_name.substr(0U, namespace_separator);
            const auto emitted_name = namespace_separator == std::string::npos
                                          ? qualified_name
                                          : qualified_name.substr(namespace_separator + 2U);
            if (emitted_namespace != grouped_namespace) {
                const auto requested_components = global_namespace_components(emitted_namespace);
                result += transition_global_namespace(open_namespace_components, requested_components);
                grouped_namespace = emitted_namespace;
            }
            result += "// <recode-global id=\"" + symbol->id + "\">\n";
            if (!declarations_only) {
                const auto comments = initializer_comments.find(symbol->id);
                if (comments != initializer_comments.end())
                    for (const auto& comment : comments->second) {
                        result += "// ";
                        for (const auto character : comment)
                            result.push_back(character == '\r' || character == '\n' ? ' ' : character);
                        result.push_back('\n');
                    }
            }
            if (declarations_only)
                result += "extern ";
            else if (inline_definitions)
                result += "inline ";
            const auto override = global_type_overrides.find(symbol->id);
            const auto type_id = override == global_type_overrides.end() ? std::string_view{symbol->type_id}
                                                                         : std::string_view{override->second};
            const auto* type = type_id.empty() ? nullptr : context.find_type(type_id);
            const auto string_initializer = initializer_expressions.find(symbol->id);
            if (is_string_data_symbol(*symbol) && string_initializer != initializer_expressions.end()) {
                result += "const char " + emitted_name;
                if (declarations_only) {
                    const auto bound = global_char_array_bound(string_initializer->second, type, symbol->size);
                    if (bound)
                        result += "[" + *bound + "]";
                    else
                        result += "[]";
                } else {
                    // Let the initializer infer the array extent in the adjacent definition.
                    result += "[]";
                }
                if (!declarations_only && emitted_linkages != nullptr)
                    emitted_linkages->push_back({symbol->id, qualified_name, std::string{type_id}, "char", {1U}, true});
                if (declarations_only)
                    result += ";\n";
                else
                    result += " = " + string_initializer->second + ";\n";
                result += "// </recode-global>\n\n";
                continue;
            }
            if (type && type->kind == core::DataTypeKind::array && type->element_count == 0U &&
                !type->element_type.empty() && context.source_type_declaration) {
                // A header definition needs a complete object type; preserve the element type and use the same
                // single-element extent used by the old storage materializer for unknown-bound globals.
                result += context.source_type_declaration(type->element_type, emitted_name + "[1]");
            } else if (type && type->kind != core::DataTypeKind::void_type &&
                       (type->kind != core::DataTypeKind::unknown || type->size != 0U) &&
                       context.source_type_declaration) {
                // Width-bearing unknown aliases (for example `undefined4`) still define an object representation.
                // Do not discard that recovered width in favor of the loader's possibly narrower symbol extent.
                result += context.source_type_declaration(type_id, emitted_name);
                if (!declarations_only && emitted_linkages != nullptr) {
                    core::SourceMaterializationGlobalLinkageRequest linkage{
                        symbol->id, qualified_name, std::string{type_id}, {}, {}, false};
                    if (const auto declarator = global_linkage_declarator_shape(type_id, context)) {
                        linkage.emitted_base_type = declarator->base_type;
                        linkage.array_extents = declarator->array_extents;
                        linkage.base_const = declarator->base_const;
                        linkage.pointer_depth = declarator->pointer_depth;
                    }
                    emitted_linkages->push_back(std::move(linkage));
                }
            } else if (symbol->size == 1 || symbol->size == 2 || symbol->size == 4 || symbol->size == 8) {
                const auto width = symbol->size * 8U;
                result += has_primitive_file ? "uint" + std::to_string(symbol->size) + " " + emitted_name
                                             : "std::uint" + std::to_string(width) + "_t " + emitted_name;
                if (!declarations_only && emitted_linkages != nullptr)
                    emitted_linkages->push_back({symbol->id, qualified_name, {},
                                                 has_primitive_file ? "uint" + std::to_string(symbol->size)
                                                                    : "std::uint" + std::to_string(width) + "_t",
                                                 {}, false});
            } else {
                const auto byte_type = has_primitive_file ? "uint1 " : "std::uint8_t ";
                result += byte_type + emitted_name + "[" + std::to_string(std::max(1U, symbol->size)) + "]";
                if (!declarations_only && emitted_linkages != nullptr)
                    emitted_linkages->push_back({symbol->id, qualified_name, {},
                                                 has_primitive_file ? "uint1" : "std::uint8_t",
                                                 {std::max(1U, symbol->size)}, false});
            }
            if (declarations_only) {
                result += ";\n";
            } else if (const auto initializer = initializer_expressions.find(symbol->id);
                       initializer != initializer_expressions.end()) {
                result += " = " + initializer->second + ";\n";
            } else {
                result += "{};\n";
            }
            result += "// </recode-global>\n\n";
        }
        result += transition_global_namespace(open_namespace_components, {});
        return result;
    }

    /// Returns the declaration text before the first body brace, skipping the generated preamble.
    [[nodiscard]] static std::string_view native_function_declaration_text(std::string_view source) {
        const auto source_start = function_body_start(source);
        const auto brace = source.find('{', source_start);
        return source.substr(source_start, brace == std::string_view::npos ? std::string_view::npos
                                                                           : brace - source_start);
    }

    /// Collects simple pointee names from the native prototype, without inspecting any body expressions.
    [[nodiscard]] static std::set<std::string> native_function_pointer_pointee_names(std::string_view source) {
        const auto declaration = native_function_declaration_text(source);
        std::set<std::string> names;
        for (auto pointer = declaration.find('*'); pointer != std::string_view::npos;
             pointer = declaration.find('*', pointer + 1U)) {
            auto type_end = pointer;
            while (type_end > 0U && std::isspace(static_cast<unsigned char>(declaration[type_end - 1U])) != 0)
                --type_end;
            auto type_begin = type_end;
            while (type_begin > 0U) {
                const auto character = static_cast<unsigned char>(declaration[type_begin - 1U]);
                if (std::isalnum(character) != 0 || character == '_') {
                    --type_begin;
                    continue;
                }
                if (character == ':' && type_begin >= 2U && declaration[type_begin - 2U] == ':') {
                    type_begin -= 2U;
                    continue;
                }
                break;
            }
            if (type_begin == type_end)
                continue;
            if (const auto name = TypeRendering::native_pointer_pointee_name(
                    declaration.substr(type_begin, pointer - type_begin + 1U)))
                names.emplace(*name);
        }
        return names;
    }

    /// Extracts the native implicit receiver's pointee from a `__thiscall` declaration.
    /// The receiver is an ABI parameter even when it is absent from the persisted editable signature; callers use
    /// this spelling to add the receiver's owning type to a bounded materialization dependency closure.
    /// @param source Decompiled function source containing its native declaration.
    /// @return The receiver pointee spelling when the declaration has a typed `this` parameter.
    [[nodiscard]] static std::optional<std::string>
    native_thiscall_receiver_pointee_name(std::string_view source) {
        const auto declaration = native_function_declaration_text(source);
        const auto convention_position = declaration.find("__thiscall");
        if (convention_position == std::string_view::npos)
            return std::nullopt;
        const auto convention_end = convention_position + std::string_view{"__thiscall"}.size();
        // Hidden aggregate-return storage precedes the receiver on some ABIs. Try both legal receiver positions;
        // the parser verifies the parameter name, so an ordinary explicit argument cannot be mistaken for `this`.
        for (const bool has_hidden_return_parameter : {false, true}) {
            const auto receiver = native_receiver_type_spelling(declaration, convention_end,
                                                                has_hidden_return_parameter);
            if (!receiver)
                continue;
            if (const auto pointee = TypeRendering::native_pointer_pointee_name(*receiver))
                return std::string{*pointee};
        }
        return std::nullopt;
    }

    /// Collects qualified identifiers from C++ tokens so local types emitted only in the function body can pull in
    /// their owning generated headers. The indexed type-name callback filters ordinary qualified calls and members.
    /// @param source Decompiled function source.
    /// @param limit Maximum number of distinct spellings to retain, when the caller only needs optional evidence.
    /// @return Unique globally-qualified or namespace-qualified identifier spellings, without a leading `::`.
    [[nodiscard]] static std::set<std::string> qualified_source_identifiers(
        std::string_view source, std::size_t limit = std::numeric_limits<std::size_t>::max()) {
        const auto is_identifier_start = [](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalpha(character) != 0 || value == '_';
        };
        const auto is_identifier = [&](char value) {
            const auto character = static_cast<unsigned char>(value);
            return std::isalnum(character) != 0 || value == '_';
        };
        std::set<std::string> result;
        std::size_t cursor{};
        while (cursor < source.size() && result.size() < limit) {
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '/') {
                cursor = source.find('\n', cursor + 2U);
                if (cursor == std::string_view::npos)
                    break;
                continue;
            }
            if (source[cursor] == '/' && cursor + 1U < source.size() && source[cursor + 1U] == '*') {
                const auto end = source.find("*/", cursor + 2U);
                cursor = end == std::string_view::npos ? source.size() : end + 2U;
                continue;
            }
            if (source[cursor] == '"' || source[cursor] == '\'') {
                const auto delimiter = source[cursor++];
                while (cursor < source.size()) {
                    if (source[cursor] == '\\' && cursor + 1U < source.size()) {
                        cursor += 2U;
                        continue;
                    }
                    if (source[cursor++] == delimiter)
                        break;
                }
                continue;
            }
            const auto chain_start = cursor;
            if (source[cursor] == ':' && cursor + 1U < source.size() && source[cursor + 1U] == ':')
                cursor += 2U;
            const auto first_name = cursor;
            if (cursor >= source.size() || !is_identifier_start(source[cursor])) {
                cursor = chain_start + 1U;
                continue;
            }
            while (cursor < source.size() && is_identifier(source[cursor]))
                ++cursor;
            auto segment_count = 1U;
            while (cursor + 2U < source.size() && source[cursor] == ':' && source[cursor + 1U] == ':' &&
                   is_identifier_start(source[cursor + 2U])) {
                cursor += 2U;
                while (cursor < source.size() && is_identifier(source[cursor]))
                    ++cursor;
                ++segment_count;
            }
            if (segment_count > 1U)
                result.emplace(source.substr(first_name, cursor - first_name));
            if (cursor == chain_start)
                ++cursor;
        }
        return result;
    }

    /// Resolves canonical function and declaration types to generated header dependencies.
    /// @param function Function identity or snapshot to process.
    /// @param source Original native decompiler C text used to recover bounded type dependencies.
    /// @param signature Effective signature used by the declaration renderer, including source-recovered signatures.
    /// @param context Generation options and project facts used to build source artifacts.
    [[nodiscard]] static std::vector<std::string>
    function_type_header_includes(const core::FunctionSnapshot& function, std::string_view source,
                                  const std::optional<core::FunctionSignature>& signature,
                                  const GeneratedSourceTextContext& context,
                                  bool has_hidden_return_parameter = false) {
        if (context.generated_source_files.empty() && context.type_source_paths_by_id.empty() &&
            !context.find_type_source_path && !context.find_type_source_path_by_source_name)
            return {};

        const auto source_declaration = native_function_declaration_text(source);
        std::set<std::string> referenced_types;
        const auto& effective_signature = signature ? signature : function.signature;
        if (effective_signature) {
            referenced_types.insert(effective_signature->return_type.value());
            for (const auto& parameter : effective_signature->parameters)
                referenced_types.insert(parameter.type.value());
        }
        // Legacy native results can have a complete C prototype without any stored FunctionSignature. Retain the
        // parsed declaration spellings as bounded type dependencies so unknown pointer IDs can still resolve to the
        // generated headers that define their pointee names.
        const auto parameter_open = source_declaration.find('(');
        if (parameter_open != std::string_view::npos) {
            std::size_t parenthesis_depth{};
            auto parameter_close = std::string_view::npos;
            for (auto cursor = parameter_open; cursor < source_declaration.size(); ++cursor) {
                if (source_declaration[cursor] == '(') {
                    ++parenthesis_depth;
                } else if (source_declaration[cursor] == ')' && parenthesis_depth > 0U && --parenthesis_depth == 0U) {
                    parameter_close = cursor;
                    break;
                }
            }
            if (parameter_close != std::string_view::npos) {
                if (const auto parameters = TypeRendering::parse_source_parameters(
                        source_declaration.substr(parameter_open + 1U, parameter_close - parameter_open - 1U));
                    parameters)
                    for (const auto& parameter : *parameters)
                        referenced_types.insert(parameter.type_spelling);
            }
        }
        for (const auto& variable : function.variables)
            referenced_types.insert(variable.type.value());

        const auto& source_files = context.generated_source_files;
        std::set<std::string> include_paths;
        /// Matches a primitive alias as a complete C++ identifier, not as part of a longer name.
        /// Checks exact identifier tokens before deciding whether a primitive alias is used in a declaration.
        const auto contains_identifier = [](std::string_view text, std::string_view identifier) {
            if (identifier.empty())
                return false;
            /// Recognizes the character class used by C++ identifiers for exact token-boundary checks.
            const auto is_identifier_character = [](char character) {
                const auto value = static_cast<unsigned char>(character);
                return std::isalnum(value) != 0 || character == '_';
            };
            auto offset = text.find(identifier);
            while (offset != std::string_view::npos) {
                const auto end = offset + identifier.size();
                const bool left_boundary = offset == 0 || !is_identifier_character(text[offset - 1U]);
                const bool right_boundary = end == text.size() || !is_identifier_character(text[end]);
                if (left_boundary && right_boundary)
                    return true;
                offset = text.find(identifier, end);
            }
            return false;
        };
        for (const auto& referenced_id : referenced_types) {
            std::set<std::string> visited;
            auto type_id = referenced_id;
            const core::DataTypeDescriptor* type = nullptr;
            // Pointer and array wrapper descriptors have no emitted header; resolve them to the declaration they use.
            while (!type_id.empty() && visited.insert(type_id).second) {
                type = context.find_type(type_id);
                if (!type || (type->kind != core::DataTypeKind::pointer && type->kind != core::DataTypeKind::array))
                    break;
                type_id = type->element_type;
            }
            if (!type) {
                if (context.find_type_source_path_by_source_name) {
                    const auto pointee_name = TypeRendering::native_pointer_pointee_name(referenced_id);
                    if (pointee_name) {
                        if (const auto path = context.find_type_source_path_by_source_name(*pointee_name))
                            include_paths.insert(std::filesystem::path{*path}.generic_string());
                    }
                }
                continue;
            }
            if (type->kind == core::DataTypeKind::void_type || type->kind == core::DataTypeKind::pointer ||
                type->kind == core::DataTypeKind::array)
                continue;

            if (const auto path = type_source_path(context, type->id))
                include_paths.insert(std::filesystem::path(*path).generic_string());
        }

        // A native declaration can carry useful type spellings even without a full recovered signature.
        if (context.find_type_source_path_by_source_name)
            for (const auto& pointee_name : native_function_pointer_pointee_names(source))
                if (const auto path = context.find_type_source_path_by_source_name(pointee_name))
                    include_paths.insert(std::filesystem::path{*path}.generic_string());

        // Some compiler-generated stack objects have no HighSymbol/local-variable record. Resolve exact qualified
        // type tokens from the body through the indexed project type-name lookup, then include only their true owners.
        if (context.find_type_source_path_by_source_name)
            for (const auto& spelling : qualified_source_identifiers(source))
                if (const auto path = context.find_type_source_path_by_source_name(spelling))
                    include_paths.insert(std::filesystem::path{*path}.generic_string());

        const auto primitive_file =
            std::ranges::find(source_files, "generated-source:types/builtins.h", &core::GeneratedSourceFile::id);
        if (primitive_file != source_files.end()) {
            const bool used_in_declaration = std::ranges::any_of(primitive_file->members, [&](const auto& member) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::data_type ||
                    member.role != core::GeneratedSourceEntityRole::declaration)
                    return false;
                const auto type = context.find_type(member.entity_id);
                return type && contains_identifier(source_declaration, type->name);
            });
            if (used_in_declaration)
                include_paths.insert(std::filesystem::path(primitive_file->relative_path).generic_string());
        }

        return {include_paths.begin(), include_paths.end()};
    }

    /// Renders simple pointer types in the generated declaration style `Target* value` while preserving complex
    /// array and function-pointer precedence from the shared declarator builder.
    /// @param type_id Canonical type identity requested by the prototype.
    /// @param declarator Parameter name or function name to place after the pointer spelling.
    /// @param context Type lookup and spelling callbacks for the active project.
    /// @param use_array_wrapper Whether this project definition shares the materialized byte-array representation.
    /// @return A readable pointer declaration or the general declarator result for a complex type.
    [[nodiscard]] static std::string render_signature_type_declaration(std::string_view type_id, std::string declarator,
                                                                       const GeneratedSourceTextContext& context,
                                                                       bool use_array_wrapper = false) {
        if (!context.source_type_declaration || !context.find_type)
            return {};
        if (use_array_wrapper) {
            if (const auto extent = TypeRendering::fixed_byte_array_pointer_extent(type_id, context.find_type))
                return "::re::array<undefined1, " + std::to_string(*extent) + "U>*" +
                       (declarator.empty() ? std::string{} : " " + declarator);
        }
        const auto root = context.find_type(type_id);
        if (!root || root->kind != core::DataTypeKind::pointer)
            return context.source_type_declaration(type_id, std::move(declarator));

        std::set<std::string> function_type_path;
        auto pointee_id = root->element_type;
        const core::DataTypeDescriptor* pointee{};
        while (!pointee_id.empty() && function_type_path.emplace(pointee_id).second) {
            pointee = context.find_type(pointee_id);
            if (!pointee || (pointee->kind != core::DataTypeKind::pointer &&
                             pointee->kind != core::DataTypeKind::typedef_type))
                break;
            pointee_id = pointee->element_type;
        }
        if (pointee && pointee->kind == core::DataTypeKind::function_definition && pointee->source_archive &&
            *pointee->source_archive == "ghidra.gzf" && context.source_type_spelling) {
            const auto spelling = context.source_type_spelling(type_id);
            if (!spelling.empty())
                return spelling + (declarator.empty() ? std::string{} : " " + declarator);
        }

        std::set<std::string> visited;
        std::string current_id = root->element_type;
        bool simple_pointee = false;
        for (std::size_t depth = 0; !current_id.empty() && depth < 16U && visited.insert(current_id).second; ++depth) {
            const auto pointee = context.find_type(current_id);
            if (!pointee) {
                simple_pointee = false;
                break;
            }
            if (pointee->kind == core::DataTypeKind::pointer || pointee->kind == core::DataTypeKind::typedef_type) {
                current_id = pointee->element_type;
                continue;
            }
            simple_pointee =
                pointee->kind != core::DataTypeKind::array && pointee->kind != core::DataTypeKind::function_definition;
            break;
        }
        if (simple_pointee && context.source_type_spelling) {
            const auto spelling = context.source_type_spelling(type_id);
            if (!spelling.empty())
                return spelling + (declarator.empty() ? std::string{} : " " + declarator);
        }
        return context.source_type_declaration(type_id, std::move(declarator));
    }

    /// Rebuilds a native declaration with the canonical project name and, when available, its analyzed prototype.
    /// @param function Canonical function whose source identity and linkage metadata are being rendered.
    /// @param source Decompiled function source containing the original declaration and body.
    /// @param signature Current analyzed or user-assigned prototype; absent signatures preserve native ABI text.
    /// @param context Type lookup and declarator callbacks needed to emit valid pointer and array parameters.
    /// @return One declaration line with the canonical name and project prototype when available, or native ABI text.
    [[nodiscard]] static std::string
    render_function_declaration(const core::FunctionSnapshot& function, std::string_view source,
                                const std::optional<core::FunctionSignature>& signature,
                                const GeneratedSourceTextContext& context,
                                bool has_hidden_return_parameter = false) {
        const bool use_host_c_linkage = function.namespace_name.empty() &&
                                        function.name.find("::") == std::string::npos &&
                                        !(signature && signature->this_call) &&
                                        TypeRendering::requires_host_c_linkage(function.name);
        const auto with_host_c_linkage = [use_host_c_linkage, &function, has_hidden_return_parameter](
                                             std::string declaration) {
            // A native definition can be published without recoverable prototype metadata.
            static_cast<void>(SourceTextRewriter::rewrite_native_type_id_spellings(declaration));
            const auto legacy_ellipsis = declaration.find("(void...)");
            if (legacy_ellipsis != std::string::npos)
                declaration.erase(legacy_ellipsis + 1U, 4U);
            static_cast<void>(SourceTextRewriter::add_hidden_return_pointer_parameter(
                declaration, function.name, has_hidden_return_parameter));
            if (!use_host_c_linkage)
                return declaration;

            constexpr std::string_view c_linkage_prefix = "extern \"C\" ";
            if (declaration.starts_with(c_linkage_prefix))
                declaration.erase(0U, c_linkage_prefix.size());
            if (declaration.starts_with("extern "))
                declaration.erase(0U, std::string_view{"extern "}.size());
            declaration.insert(0U, c_linkage_prefix);
            return declaration;
        };
        const auto source_start = function_body_start(source);
        const auto open_brace = source.find('{', source_start);
        if (open_brace == std::string_view::npos || open_brace == 0U)
            return {};
        auto declaration_end = open_brace;
        while (declaration_end != 0U && std::isspace(static_cast<unsigned char>(source[declaration_end - 1U])))
            --declaration_end;
        const auto last_line_break = source.rfind('\n', declaration_end - 1U);
        auto declaration_start =
            last_line_break == std::string_view::npos ? source_start : std::max(source_start, last_line_break + 1U);
        bool inside_block_comment{};
        static_cast<void>(declaration_scan_line_is_comment(
            source.substr(declaration_start, declaration_end - declaration_start), inside_block_comment));
        while (declaration_start > source_start) {
            const auto previous_line_end = declaration_start - 1U;
            if (previous_line_end == 0U)
                break;
            const auto previous_line_break = source.rfind('\n', previous_line_end - 1U);
            const auto previous_line_start = previous_line_break == std::string_view::npos
                                                 ? source_start
                                                 : std::max(source_start, previous_line_break + 1U);
            const auto previous_line = source.substr(previous_line_start, previous_line_end - previous_line_start);
            const auto first = previous_line.find_first_not_of(" \t\r");
            if (first == std::string_view::npos || declaration_scan_line_is_comment(previous_line, inside_block_comment))
                break;
            declaration_start = previous_line_start;
        }
        std::string declaration{source.substr(declaration_start, declaration_end - declaration_start)};
        std::ranges::replace(declaration, '\n', ' ');
        while (!declaration.empty() && std::isspace(static_cast<unsigned char>(declaration.front())))
            declaration.erase(declaration.begin());
        while (!declaration.empty() && std::isspace(static_cast<unsigned char>(declaration.back())))
            declaration.pop_back();
        if (!declaration.empty()) {
            auto open_parenthesis = declaration.find('(');
            if (open_parenthesis == std::string::npos)
                return {};
            const auto first_backtick = declaration.find('`');
            const auto first_quote = declaration.find('\'');
            const auto first_scoped_name_marker = std::min(first_backtick, first_quote);
            if (first_scoped_name_marker != std::string::npos && first_scoped_name_marker < open_parenthesis) {
                const auto member_function = signature && signature->this_call;
                const auto emitted_name = TypeRendering::source_function_declaration_name(
                    function.name, function.namespace_name, member_function, context.source_namespace_name);
                auto prefix = declaration.substr(0U, first_scoped_name_marker);
                while (!prefix.empty() && std::isspace(static_cast<unsigned char>(prefix.back())))
                    prefix.pop_back();
                if (prefix.empty() || emitted_name.empty())
                    return {};
                std::string rebuilt = std::move(prefix);
                rebuilt.push_back(' ');
                rebuilt += emitted_name;
                rebuilt.append(declaration.substr(open_parenthesis));
                return with_host_c_linkage(omit_unknown_calling_convention(std::move(rebuilt)));
            }

            // Locate the native spelling first because the canonical project name may differ from the emitted token.
            std::string native_name;
            std::size_t native_name_start = std::string::npos;
            std::size_t native_name_end = open_parenthesis;
        bool native_qualification_matches_function_namespace{};
            if (!function.name.empty()) {
                native_name_start = declaration.rfind(function.name);
                if (native_name_start != std::string::npos) {
                    const auto after_name = native_name_start + function.name.size();
                    const auto next = declaration.find_first_not_of(" \t", after_name);
                    if (next == std::string::npos || declaration[next] != '(')
                        native_name_start = std::string::npos;
                    else {
                        // Callable operator names contain parentheses, so the first '(' may belong to the name.
                        // Advancing past the complete canonical spelling locates the actual parameter list.
                        open_parenthesis = next;
                        native_name = function.name;
                        native_name_end = after_name;
                    }
                }
            }
            if (native_name_start == std::string::npos) {
                // Address-derived names are valid native tokens but must not replace a known project identity.
                while (native_name_end > 0U &&
                       std::isspace(static_cast<unsigned char>(declaration[native_name_end - 1U])))
                    --native_name_end;
                native_name_start = native_name_end;
                while (native_name_start > 0U) {
                    const auto character = static_cast<unsigned char>(declaration[native_name_start - 1U]);
                    if (!std::isalnum(character) && declaration[native_name_start - 1U] != '_' &&
                        declaration[native_name_start - 1U] != ':' && declaration[native_name_start - 1U] != '~')
                        break;
                    --native_name_start;
                }
                if (native_name_start == native_name_end)
                    return with_host_c_linkage(omit_unknown_calling_convention(std::move(declaration)));
                native_name = declaration.substr(native_name_start, native_name_end - native_name_start);
            }

            const bool member_function = signature && signature->this_call;
            // Native C output can keep the original namespace qualification even though generated free-function
            // declarations are placed inside a namespace wrapper. Replace the matching original scope with the
            // leaf so it is not resolved again relative to that wrapper. Method qualifications remain intact because
            // their class scope is part of the member declarator.
            if (!member_function && !function.namespace_name.empty() && native_name_start >= 2U &&
                declaration.substr(native_name_start - 2U, 2U) == "::") {
                auto qualified_start = native_name_start;
                while (qualified_start >= 2U && declaration.substr(qualified_start - 2U, 2U) == "::") {
                    auto segment_start = qualified_start - 2U;
                    while (segment_start > 0U) {
                        const auto character = static_cast<unsigned char>(declaration[segment_start - 1U]);
                        if (std::isalnum(character) == 0 && declaration[segment_start - 1U] != '_')
                            break;
                        --segment_start;
                    }
                    if (segment_start == qualified_start - 2U)
                        break;
                    qualified_start = segment_start;
                }
                const auto native_namespace =
                    std::string_view{declaration}.substr(qualified_start, native_name_start - qualified_start - 2U);
                if (native_namespace == function.namespace_name) {
                    native_name_start = qualified_start;
                    native_name = declaration.substr(native_name_start, native_name_end - native_name_start);
                    native_qualification_matches_function_namespace = true;
                }
            }

            // A snapshot FUN_<address> label is only a fallback; do not erase a better name already known natively.
            const bool has_project_name =
                !function.name.empty() && function.name != std::format("FUN_{:X}", function.key.entry.offset);
            std::string function_name = has_project_name ? function.name : native_name;
            if (!has_project_name && native_qualification_matches_function_namespace) {
                const auto native_namespace_separator = function_name.rfind("::");
                if (native_namespace_separator != std::string::npos)
                    function_name.erase(0U, native_namespace_separator + 2U);
            }
            const auto emitted_function_name = [&] {
                if (!member_function && native_qualification_matches_function_namespace)
                    return TypeRendering::source_function_identifier(function_name);
                return TypeRendering::source_function_declaration_name(
                    function_name, function.namespace_name, member_function, context.source_namespace_name);
            }();
            if (!signature || !context.source_type_declaration) {
                // Keep native ABI text when no project prototype exists, but make its name a legal C++ identifier.
                const auto emitted_name = TypeRendering::source_function_declaration_name(
                    function_name, function.namespace_name, member_function, context.source_namespace_name);
                const auto replacement_name = !member_function && native_qualification_matches_function_namespace
                                                  ? TypeRendering::source_function_identifier(function_name)
                                                  : emitted_name;
                if (native_name != replacement_name)
                    declaration.replace(native_name_start, native_name_end - native_name_start, replacement_name);
                return with_host_c_linkage(omit_unknown_calling_convention(std::move(declaration)));
            }

            const auto original_prefix = declaration.substr(0U, native_name_start);
            const auto has_word = [](std::string_view text, std::string_view word) {
                auto offset = text.find(word);
                while (offset != std::string_view::npos) {
                    const auto identifier = [](char value) {
                        const auto character = static_cast<unsigned char>(value);
                        return std::isalnum(character) != 0 || value == '_';
                    };
                    const bool left_boundary = offset == 0U || !identifier(text[offset - 1U]);
                    const auto end = offset + word.size();
                    const bool right_boundary = end == text.size() || !identifier(text[end]);
                    if (left_boundary && right_boundary)
                        return true;
                    offset = text.find(word, end);
                }
                return false;
            };
            std::string declaration_prefix;
            for (const auto keyword : {std::string_view{"static"}, std::string_view{"extern"},
                                       std::string_view{"inline"}, std::string_view{"constexpr"}})
                if (has_word(original_prefix, keyword))
                    declaration_prefix += std::string{keyword} + " ";
            if (signature->inline_hint && !has_word(declaration_prefix, "inline"))
                declaration_prefix += "inline ";
            if (signature->no_return)
                declaration_prefix += "[[noreturn]] ";

            auto convention = signature->calling_convention.name;
            if (convention.empty() || convention == "unknown" || convention == "default" ||
                convention == "windows-x64") {
                convention.clear();
                for (const auto candidate :
                     {std::string_view{"__cdecl"}, std::string_view{"__stdcall"}, std::string_view{"__fastcall"},
                      std::string_view{"__thiscall"}, std::string_view{"__vectorcall"}})
                    if (has_word(original_prefix, candidate)) {
                        convention = candidate;
                        break;
                    }
            } else if (!convention.starts_with("__")) {
                if (convention == "cdecl" || convention == "stdcall" || convention == "fastcall" ||
                    convention == "thiscall" || convention == "vectorcall")
                    convention = "__" + convention;
                else
                    convention.clear();
            }

            std::string function_declarator;
            if (!convention.empty())
                function_declarator = convention + " ";
            function_declarator += emitted_function_name;
            function_declarator.push_back('(');
            const bool uses_this_call = signature->this_call || convention == "__thiscall";
            const auto has_explicit_this_parameter =
                std::ranges::any_of(signature->parameters, [](const core::FunctionParameter& parameter) {
                    return parameter.name == "this" || parameter.name == "this_ptr" || parameter.name == "this_";
                });
            const bool add_explicit_this_parameter = uses_this_call && !has_explicit_this_parameter;
            if (add_explicit_this_parameter) {
                const auto constructor_type = constructor_receiver_pointer_type(function, *signature, context);
                if (constructor_type)
                    function_declarator += render_signature_type_declaration(*constructor_type, "this_", context);
                else if (const auto receiver_type = native_receiver_type_spelling(
                             declaration, native_name_end, has_hidden_return_parameter))
                    function_declarator += *receiver_type + " this_";
                else
                    function_declarator += "void_t* this_";
            }
            for (std::size_t index = 0U; index < signature->parameters.size(); ++index) {
                if (index != 0U || add_explicit_this_parameter)
                    function_declarator += ", ";
                const auto& parameter = signature->parameters[index];
                const auto is_receiver = parameter.name == "this" || parameter.name == "this_ptr" ||
                                         parameter.name == "this_";
                const auto parameter_name = is_receiver
                                                ? std::string{"this_"}
                                                : parameter.name.empty()
                                                      ? std::string{"param_"} + std::to_string(index + 1U)
                                                      : TypeRendering::source_identifier(parameter.name);
                const auto constructor_type = is_receiver
                                                  ? constructor_receiver_pointer_type(function, *signature, context)
                                                  : std::nullopt;
                function_declarator += render_signature_type_declaration(
                    constructor_type.value_or(parameter.type.value()), parameter_name, context, !function.external);
                // C-callable imported APIs can be emitted with fewer actual arguments than their recovered
                // prototypes (for example, indirect jumps that Ghidra prints as FlsGetValue()). Give external
                // stubs value-initialized defaults so C++ accepts those source call sites while retaining the
                // declared parameter types for calls that provide arguments.
                if (function.external && !uses_this_call && !signature->variadic)
                    function_declarator += " = {}";
            }
            if (signature->variadic) {
                if (!signature->parameters.empty() || add_explicit_this_parameter)
                    function_declarator += ", ";
                function_declarator += "...";
            } else if (signature->parameters.empty() && !add_explicit_this_parameter) {
                function_declarator += "void";
            }
            function_declarator.push_back(')');

            // Place the function's own parameter list inside the return type declarator. Appending it after a
            // pointer-to-function return type produces `(*name)(callback_args)(function_args)`, which is not a
            // function returning a callback. Passing `name(function_args)` lets nested pointer/array precedence
            // render the valid form `(*name(function_args))(callback_args)`.
            auto result = render_signature_type_declaration(signature->return_type.value(),
                                                            std::move(function_declarator), context, !function.external);
            if (result.empty()) {
                // A missing type descriptor must not undo the name correction that remains possible from source text.
                const auto replacement_name = !member_function && native_qualification_matches_function_namespace
                                                  ? TypeRendering::source_function_identifier(function_name)
                                                  : emitted_function_name;
                if (native_name != replacement_name)
                    declaration.replace(native_name_start, native_name_end - native_name_start, replacement_name);
                return with_host_c_linkage(omit_unknown_calling_convention(std::move(declaration)));
            }
            result.insert(0U, declaration_prefix);
            return with_host_c_linkage(std::move(result));
        }
        return {};
    }

    /// Rebuilds a decompiler function definition with the canonical declaration while preserving its native body.
    /// @param function Canonical function whose project identity and namespace should appear in the definition.
    /// @param source Complete native decompiler text for one function.
    /// @param signature Canonical or native-recovered function signature.
    /// @param context Type lookup and declarator callbacks needed to emit valid pointer and array parameters.
    /// @return Decompiled text with a rebuilt declaration, or an empty value if no complete definition was found.
    [[nodiscard]] static std::string render_function_definition(const core::FunctionSnapshot& function,
                                                                std::string_view source,
                                                                const std::optional<core::FunctionSignature>& signature,
                                                                const GeneratedSourceTextContext& context,
                                                                bool has_hidden_return_parameter = false) {
        const auto source_start = function_body_start(source);
        const auto open_brace = source.find('{', source_start);
        if (open_brace == std::string_view::npos || open_brace == 0U)
            return {};
        const auto declaration = render_function_declaration(function, source, signature, context,
                                                             has_hidden_return_parameter);
        if (declaration.empty())
            return {};

        auto declaration_end = open_brace;
        while (declaration_end != 0U && std::isspace(static_cast<unsigned char>(source[declaration_end - 1U])))
            --declaration_end;
        const auto last_line_break = source.rfind('\n', declaration_end - 1U);
        auto declaration_start =
            last_line_break == std::string_view::npos ? source_start : std::max(source_start, last_line_break + 1U);
        bool inside_block_comment{};
        static_cast<void>(declaration_scan_line_is_comment(
            source.substr(declaration_start, declaration_end - declaration_start), inside_block_comment));
        while (declaration_start > source_start) {
            const auto previous_line_end = declaration_start - 1U;
            if (previous_line_end == 0U)
                break;
            const auto previous_line_break = source.rfind('\n', previous_line_end - 1U);
            const auto previous_line_start = previous_line_break == std::string_view::npos
                                                 ? source_start
                                                 : std::max(source_start, previous_line_break + 1U);
            const auto previous_line = source.substr(previous_line_start, previous_line_end - previous_line_start);
            const auto first = previous_line.find_first_not_of(" \t\r");
            if (first == std::string_view::npos || declaration_scan_line_is_comment(previous_line, inside_block_comment))
                break;
            declaration_start = previous_line_start;
        }
        std::string result{source.substr(0U, declaration_start)};
        result += declaration;
        result.push_back(' ');
        result += rewrite_nested_parameter_member_paths(source.substr(open_brace), signature, context);
        return result;
    }

    /// Applies type-verified nested-aggregate member repair to an already rendered function artifact.
    /// @param source Complete function source, including any generated marker, namespace, and includes.
    /// @param signature Recovered prototype used to associate parameter names with exact aggregate types.
    /// @param context Pinned type lookup used to verify direct and nested member paths.
    /// @return Source with only uniquely resolvable flattened parameter-member paths qualified.
    [[nodiscard]] static std::string rewrite_nested_parameter_member_paths_in_function(
        std::string_view source, const std::optional<core::FunctionSignature>& signature,
        const GeneratedSourceTextContext& context) {
        const auto body_start = function_body_start(source);
        const auto open_brace = source.find('{', body_start);
        if (open_brace == std::string_view::npos)
            return std::string{source};
        auto body = rewrite_nested_parameter_member_paths(source.substr(open_brace), signature, context);
        if (body == source.substr(open_brace))
            return std::string{source};
        std::string rewritten{source.substr(0U, open_brace)};
        rewritten += body;
        return rewritten;
    }

    /// Finds a unique nested aggregate path for a member omitted from a pointer parameter's immediate pointee type.
    /// @param context Type lookup for the pinned source-materialization request.
    /// @param root_type_id Type of the parameter after pointer and typedef wrappers are removed.
    /// @param member_name Member currently printed as though it belonged directly to the root aggregate.
    /// @return Intermediate named fields followed by the member, or no path when direct/ambiguous/unresolvable.
    [[nodiscard]] static std::optional<std::vector<std::string>> nested_member_path(
        const GeneratedSourceTextContext& context, std::string root_type_id, std::string_view member_name) {
        if (!context.find_type || root_type_id.empty() || member_name.empty())
            return std::nullopt;
        const auto resolve_aliases = [&](std::string& type_id) {
            std::set<std::string> visited;
            for (std::size_t depth{}; depth < 32U && visited.insert(type_id).second; ++depth) {
                const auto* type = context.find_type(type_id);
                if (type == nullptr)
                    return static_cast<const core::DataTypeDescriptor*>(nullptr);
                if ((type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::typedef_type) &&
                    !type->element_type.empty()) {
                    type_id = type->element_type;
                    continue;
                }
                return type;
            }
            return static_cast<const core::DataTypeDescriptor*>(nullptr);
        };
        const auto* root = resolve_aliases(root_type_id);
        if (root == nullptr || (root->kind != core::DataTypeKind::structure &&
                                root->kind != core::DataTypeKind::union_type))
            return std::nullopt;
        if (std::ranges::any_of(root->fields, [&](const core::DataTypeField& field) {
                return field.name == member_name;
            }))
            return std::nullopt;

        std::vector<std::vector<std::string>> matches;
        std::vector<std::string> path;
        std::set<std::string> active_types;
        const auto visit = [&](const auto& self, const core::DataTypeDescriptor& aggregate, std::size_t depth) -> void {
            if (depth >= 32U || matches.size() > 1U || !active_types.insert(aggregate.id).second)
                return;
            for (const core::DataTypeField& field : aggregate.fields) {
                if (field.name.empty())
                    continue;
                if (field.name == member_name) {
                    auto candidate = path;
                    candidate.push_back(field.name);
                    matches.push_back(std::move(candidate));
                    continue;
                }
                std::string child_id = field.type_id;
                const auto* declared_child = context.find_type(child_id);
                if (declared_child != nullptr && declared_child->kind == core::DataTypeKind::pointer)
                    continue;
                const auto* child = resolve_aliases(child_id);
                if (child == nullptr || (child->kind != core::DataTypeKind::structure &&
                                         child->kind != core::DataTypeKind::union_type))
                    continue;
                path.push_back(field.name);
                self(self, *child, depth + 1U);
                path.pop_back();
                if (matches.size() > 1U)
                    break;
            }
            active_types.erase(aggregate.id);
        };
        visit(visit, *root, 0U);
        if (matches.size() != 1U)
            return std::nullopt;
        return std::move(matches.front());
    }

    /// Repairs only pointer-parameter member paths that the decompiler flattened across nested aggregates.
    /// @param source Function body text beginning with its opening brace.
    /// @param signature Recovered prototype used to associate parameter names with exact aggregate types.
    /// @param context Pinned type lookup used to verify the direct and nested member paths.
    /// @return Body text with unique, type-verified nested member paths made valid C++.
    [[nodiscard]] static std::string rewrite_nested_parameter_member_paths(
        std::string_view source, const std::optional<core::FunctionSignature>& signature,
        const GeneratedSourceTextContext& context) {
        if (!signature || !context.find_type || source.empty())
            return std::string{source};
        std::map<std::string, std::string, std::less<>> parameter_pointee_types;
        for (const core::FunctionParameter& parameter : signature->parameters) {
            if (parameter.name.empty())
                continue;
            std::string type_id = parameter.type.value();
            const auto* type = context.find_type(type_id);
            std::set<std::string> visited;
            for (std::size_t depth{}; type != nullptr && depth < 32U && visited.insert(type_id).second; ++depth) {
                if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::typedef_type) {
                    if (type->element_type.empty())
                        break;
                    type_id = type->element_type;
                    type = context.find_type(type_id);
                    continue;
                }
                break;
            }
            if (type != nullptr && (type->kind == core::DataTypeKind::structure ||
                                    type->kind == core::DataTypeKind::union_type))
                parameter_pointee_types.emplace(parameter.name, type_id);
        }
        if (parameter_pointee_types.empty())
            return std::string{source};

        enum class LexicalState { code, line_comment, block_comment, string_literal, character_literal };
        LexicalState state = LexicalState::code;
        std::string output;
        output.reserve(source.size());
        for (std::size_t index{}; index < source.size();) {
            const char character = source[index];
            if (state == LexicalState::code) {
                if (character == '/' && index + 1U < source.size() && source[index + 1U] == '/') {
                    state = LexicalState::line_comment;
                    output.append(source.substr(index, 2U));
                    index += 2U;
                    continue;
                }
                if (character == '/' && index + 1U < source.size() && source[index + 1U] == '*') {
                    state = LexicalState::block_comment;
                    output.append(source.substr(index, 2U));
                    index += 2U;
                    continue;
                }
                if (character == '"' || character == '\'') {
                    state = character == '"' ? LexicalState::string_literal : LexicalState::character_literal;
                    output.push_back(character);
                    ++index;
                    continue;
                }
                if (character == '-' && index + 1U < source.size() && source[index + 1U] == '>') {
                    std::size_t base_end = output.size();
                    while (base_end > 0U && std::isspace(static_cast<unsigned char>(output[base_end - 1U])))
                        --base_end;
                    std::size_t base_start = base_end;
                    while (base_start > 0U &&
                           (std::isalnum(static_cast<unsigned char>(output[base_start - 1U])) ||
                            output[base_start - 1U] == '_'))
                        --base_start;
                    std::size_t member_end = index + 2U;
                    while (member_end < source.size() &&
                           (std::isalnum(static_cast<unsigned char>(source[member_end])) || source[member_end] == '_'))
                        ++member_end;
                    if (base_start < base_end && member_end > index + 2U) {
                        const std::string base_name{output.substr(base_start, base_end - base_start)};
                        const auto parameter = parameter_pointee_types.find(base_name);
                        if (parameter != parameter_pointee_types.end()) {
                            const std::string_view member = source.substr(index + 2U, member_end - index - 2U);
                            const auto path = nested_member_path(context, parameter->second, member);
                            if (path) {
                                output.append(source.substr(index, 2U));
                                for (std::size_t field_index{}; field_index + 1U < path->size(); ++field_index) {
                                    output.append((*path)[field_index]);
                                    output.push_back('.');
                                }
                                output.append(source.substr(index + 2U, member_end - index - 2U));
                                index = member_end;
                                continue;
                            }
                        }
                    }
                }
                output.push_back(character);
                ++index;
                continue;
            }
            output.push_back(character);
            ++index;
            if (state == LexicalState::line_comment && character == '\n') {
                state = LexicalState::code;
            } else if (state == LexicalState::block_comment && character == '*' && index < source.size() &&
                       source[index] == '/') {
                output.push_back(source[index++]);
                state = LexicalState::code;
            } else if ((state == LexicalState::string_literal || state == LexicalState::character_literal) &&
                       character == '\\' && index < source.size()) {
                output.push_back(source[index++]);
            } else if (state == LexicalState::string_literal && character == '"') {
                state = LexicalState::code;
            } else if (state == LexicalState::character_literal && character == '\'') {
                state = LexicalState::code;
            }
        }
        return output;
    }

    /// Finds the beginning of the decompiler-owned function body within the generated namespace wrapper.
    /// @param source Complete materialized function text, optionally wrapped in project namespaces.
    /// @return Byte offset after the function marker and any generated preamble; unwrapped inputs start at zero.
    [[nodiscard]] static std::size_t function_body_start(std::string_view source) noexcept {
        constexpr std::string_view marker_prefix{"// <recode-function id=\""};
        const auto marker = source.rfind(marker_prefix);
        const bool has_marker = marker != std::string_view::npos;
        std::size_t line_start{};
        if (has_marker) {
            const auto line_end = source.find('\n', marker + marker_prefix.size());
            line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
        }

        // RPC artifacts may be rendered before the marker is added, or may carry a marker before their namespace
        // wrapper. Skip the leading preamble and every wrapper after that boundary so the first brace belongs to
        // the function definition rather than to a namespace.
        bool inside_generated_namespace{};
        bool skipped_preamble{};
        while (line_start < source.size()) {
            const auto line_end = source.find('\n', line_start);
            const auto line_length = (line_end == std::string_view::npos ? source.size() : line_end) - line_start;
            const auto line = source.substr(line_start, line_length);
            const auto first = line.find_first_not_of(" \t\r");
            const auto trimmed = first == std::string_view::npos ? std::string_view{} : line.substr(first);
            if (trimmed.empty() || trimmed.starts_with("#include") || trimmed.starts_with("#pragma") ||
                trimmed.starts_with("//")) {
                line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                continue;
            }
            // The source composer can insert generated storage declarations inside the function marker.
            // Their brace initializer is not the function body and must not truncate its prototype.
            constexpr std::string_view storage_prefix{"inline ::std::uintptr_t "};
            const auto storage_line = trimmed.substr(0U, trimmed.find_last_not_of(" \t\r") + 1U);
            if ((storage_line.starts_with("inline ") &&
                 storage_line.ends_with("{}; // ReCode verified native pointer fallback")) ||
                (storage_line.starts_with("inline constexpr unsigned char ") &&
                 storage_line.ends_with("}; // ReCode verified native byte storage"))) {
                skipped_preamble = true;
                line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                continue;
            }
            if (storage_line.starts_with(storage_prefix) && storage_line.ends_with("{};")) {
                const auto name = storage_line.substr(storage_prefix.size(),
                                                      storage_line.size() - storage_prefix.size() - 3U);
                if (!name.empty() && std::ranges::all_of(name, [](unsigned char character) {
                        return std::isalnum(character) != 0 || character == '_';
                    })) {
                    skipped_preamble = true;
                    line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                    continue;
                }
            }
            if (trimmed.starts_with("/*")) {
                const auto comment_start = line_start + first;
                const auto comment_end = source.find("*/", comment_start + 2U);
                if (comment_end != std::string_view::npos) {
                    skipped_preamble = true;
                    line_start = comment_end + 2U;
                    continue;
                }
            }
            if (trimmed.starts_with("namespace ")) {
                const auto open_brace = trimmed.find('{');
                if (open_brace != std::string_view::npos) {
                    inside_generated_namespace = true;
                    line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                    continue;
                }

                // Accept the common formatting where a namespace's opening brace starts on the next line.
                // A namespace alias has no following standalone brace and is handled as an ordinary declaration.
                auto next_line_start = line_end == std::string_view::npos ? source.size() : line_end + 1U;
                while (next_line_start < source.size()) {
                    const auto next_line_end = source.find('\n', next_line_start);
                    const auto next_line_length =
                        (next_line_end == std::string_view::npos ? source.size() : next_line_end) - next_line_start;
                    const auto next_line = source.substr(next_line_start, next_line_length);
                    const auto next_first = next_line.find_first_not_of(" \t\r");
                    const auto next_trimmed = next_first == std::string_view::npos
                                                  ? std::string_view{}
                                                  : next_line.substr(next_first);
                    if (next_trimmed.empty() || next_trimmed.starts_with("//") || next_trimmed.starts_with("/*")) {
                        next_line_start =
                            next_line_end == std::string_view::npos ? source.size() : next_line_end + 1U;
                        continue;
                    }
                    if (next_trimmed == "{") {
                        inside_generated_namespace = true;
                        line_start = next_line_end == std::string_view::npos ? source.size() : next_line_end + 1U;
                    }
                    break;
                }
                if (inside_generated_namespace)
                    continue;
            }
            return inside_generated_namespace || has_marker || skipped_preamble ? line_start : 0U;
        }
        return has_marker || skipped_preamble ? line_start : 0U;
    }

    /// Produces a compilable read-only declaration header corresponding to one generated function implementation.
    /// Unknown decompiler conventions are omitted because the `default` label is metadata, not a C++ ABI keyword.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param signature Function signature to assign or inspect.
    /// @param context Generation options and project facts used to build source artifacts.
    [[nodiscard]] static std::string render_function_header(const core::FunctionSnapshot& function,
                                                            std::string_view source,
                                                            const std::optional<core::FunctionSignature>& signature,
                                                             const GeneratedSourceTextContext& context,
                                                             bool has_hidden_return_parameter = false) {
        const auto declaration = render_function_declaration(function, source, signature, context,
                                                             has_hidden_return_parameter);
        auto type_includes = function_type_header_includes(function, source, signature, context,
                                                           has_hidden_return_parameter);
        // Every recovered function may use a compiler-spec primitive that is absent from its typed signature, so
        // make the stable project prelude a direct dependency of each read-only function declaration.
        if (std::ranges::find(type_includes, "types/builtins.h") == type_includes.end()) {
            type_includes.emplace_back("types/builtins.h");
            std::ranges::sort(type_includes);
        }
        std::string header = "#pragma once\n";
        header.push_back('\n');
        for (const auto& include_path : type_includes)
            header += "#include \"" + include_path + "\"\n";
        if (!type_includes.empty())
            header.push_back('\n');

        // These imported CRT entry points already have platform declarations in the target's C runtime headers.
        // Re-emitting an archive prototype with a different return type or exception specification is ill-formed.
        const bool platform_declares_function = TypeRendering::host_crt_declaration(function.name,
            function.namespace_name) != TypeRendering::HostCrtDeclaration::none;
        const bool member_function = signature && signature->this_call;
        const auto qualified_function_name = TypeRendering::source_qualified_function_name(
            function.name, function.namespace_name, context.source_namespace_name);
        const auto namespace_separator = qualified_function_name.rfind("::");
        const auto function_namespace = namespace_separator != std::string::npos
                                            ? std::string_view{qualified_function_name}.substr(0U, namespace_separator)
                                            : std::string_view{};
        auto header_declaration = declaration;
        if (member_function && namespace_separator != std::string::npos && !header_declaration.empty()) {
            const auto qualified_name = TypeRendering::source_function_declaration_name(
                function.name, function.namespace_name, true, context.source_namespace_name);
            const auto function_leaf = TypeRendering::source_function_identifier(function.name);
            if (const auto position = header_declaration.find(qualified_name); position != std::string::npos)
                header_declaration.replace(position, qualified_name.size(), function_leaf);
        }
        const auto declaration_name = member_function
                                          ? TypeRendering::source_function_identifier(function.name)
                                          : TypeRendering::source_function_declaration_name(
                                                function.name, function.namespace_name, false,
                                                context.source_namespace_name);
        auto body = platform_declares_function
                        ? std::string{}
                        : (signature ? function_comment_text(*signature) : std::string{}) +
                              (header_declaration.empty() ? "void " + declaration_name + "();\n"
                                                          : header_declaration + ";\n");
        if (function.external && !platform_declares_function) {
            if (header_declaration.empty())
                header_declaration = "void " + declaration_name + "(...)";
            std::string declaration_attributes;
            constexpr std::string_view no_return_attribute = "[[noreturn]] ";
            if (header_declaration.starts_with(no_return_attribute)) {
                declaration_attributes = no_return_attribute;
                header_declaration.erase(0U, no_return_attribute.size());
            }
            body = (signature ? function_comment_text(*signature) : std::string{}) +
                   declaration_attributes + "__declspec(dllimport) " + header_declaration + ";\n";
        }
        auto result = header + TypeRendering::open_source_namespace(function_namespace) + body +
                      TypeRendering::close_source_namespace(function_namespace);
        qualify_standard_namespace(result);
        return result;
    }

private:
    /// Captures simple scalar/pointer and multidimensional-array ABI facts from the same descriptors that render
    /// the global declaration. This keeps linker identities exact without parsing the generated C++ text.
    struct GlobalLinkageDeclaratorShape final {
        std::string base_type;
        std::vector<std::uint64_t> array_extents;
        std::size_t pointer_depth{};
        bool base_const{};
    };

    [[nodiscard]] static std::optional<GlobalLinkageDeclaratorShape>
    global_linkage_declarator_shape(std::string_view type_id, const GeneratedSourceTextContext& context) {
        if (type_id.empty() || !context.find_type)
            return std::nullopt;
        auto* current = context.find_type(type_id);
        if (current == nullptr)
            return std::nullopt;

        GlobalLinkageDeclaratorShape shape;
        std::unordered_set<std::string> visited;
        bool missing_ghidra_pointee{};
        while (current != nullptr) {
            if (!visited.emplace(current->id).second)
                return std::nullopt;
            if (current->kind == core::DataTypeKind::typedef_type) {
                if (current->element_type.empty())
                    return std::nullopt;
                current = context.find_type(current->element_type);
                if (current == nullptr)
                    return std::nullopt;
                continue;
            }
            if (current->kind == core::DataTypeKind::array) {
                if (shape.array_extents.size() == 8U || current->element_type.empty())
                    return std::nullopt;
                // The C++ emitter gives an unknown-bound standalone array a one-element object extent.
                shape.array_extents.push_back(std::max<std::uint64_t>(1U, current->element_count));
                current = context.find_type(current->element_type);
                if (current == nullptr)
                    return std::nullopt;
                continue;
            }
            if (current->kind == core::DataTypeKind::pointer) {
                if (shape.pointer_depth == 8U || current->function_signature ||
                    (shape.pointer_depth != 0U && current->element_type.empty()))
                    return std::nullopt;
                if (current->element_type.empty()) {
                    if (!current->source_archive || *current->source_archive != "ghidra.gzf")
                        return std::nullopt;
                    ++shape.pointer_depth;
                    shape.base_type = "void_t";
                    missing_ghidra_pointee = true;
                    break;
                }
                ++shape.pointer_depth;
                const auto* target = context.find_type(current->element_type);
                if (target == nullptr) {
                    if (!current->source_archive || *current->source_archive != "ghidra.gzf")
                        return std::nullopt;
                    shape.base_type = "void_t";
                    missing_ghidra_pointee = true;
                    break;
                }
                if (target->kind == core::DataTypeKind::array ||
                    target->kind == core::DataTypeKind::function_definition)
                    return std::nullopt;
                current = target;
                continue;
            }

            const bool intrinsic = current->kind == core::DataTypeKind::void_type ||
                                   current->kind == core::DataTypeKind::boolean ||
                                   current->kind == core::DataTypeKind::signed_integer ||
                                   current->kind == core::DataTypeKind::unsigned_integer ||
                                   current->kind == core::DataTypeKind::floating_point ||
                                   current->kind == core::DataTypeKind::unknown;
            if (!intrinsic || !context.source_type_spelling)
                return std::nullopt;
            shape.base_type = context.source_type_spelling(current->id);
            if (shape.base_type.empty())
                return std::nullopt;
            break;
        }

        if (shape.base_type.empty() || (!missing_ghidra_pointee && shape.array_extents.size() <= 1U))
            return std::nullopt;
        return shape;
    }

    /// Recovers the receiver type emitted by the native ABI prototype when canonical metadata omits auto `this`.
    /// Ghidra stores the implicit receiver outside the editable parameter list, but the decompiler C prototype
    /// contains it. Preserve that analyzed type in the materialized C++ declaration instead of replacing it with
    /// `void_t*`; skip the compiler-managed return-storage argument when the native prototype has one.
    /// @param declaration Native declaration text for this function.
    /// @param native_name_end End of the function identifier in that declaration.
    /// @param has_hidden_return_parameter Whether the native declaration begins with compiler return storage.
    /// @return Native first receiver type spelling, if the parsed argument list contains it.
    [[nodiscard]] static std::optional<std::string>
    native_receiver_type_spelling(std::string_view declaration, std::size_t native_name_end,
                                  bool has_hidden_return_parameter) {
        const auto parameter_open = declaration.find('(', native_name_end);
        if (parameter_open == std::string_view::npos)
            return std::nullopt;
        std::size_t depth{};
        auto parameter_close = std::string_view::npos;
        for (auto cursor = parameter_open; cursor < declaration.size(); ++cursor) {
            if (declaration[cursor] == '(')
                ++depth;
            else if (declaration[cursor] == ')' && depth > 0U && --depth == 0U) {
                parameter_close = cursor;
                break;
            }
        }
        if (parameter_close == std::string_view::npos)
            return std::nullopt;
        const auto parameters = TypeRendering::parse_source_parameters(
            declaration.substr(parameter_open + 1U, parameter_close - parameter_open - 1U));
        if (!parameters)
            return std::nullopt;
        const auto receiver_index = static_cast<std::size_t>(has_hidden_return_parameter);
        if (receiver_index >= parameters->size())
            return std::nullopt;
        const auto& receiver = (*parameters)[receiver_index];
        if (receiver.name != "this" && receiver.name != "this_" && receiver.name != "this_ptr")
            return std::nullopt;
        return receiver.type_spelling.empty() ? std::nullopt
                                              : std::optional<std::string>{receiver.type_spelling};
    }

    /// Uses a class-pointer return type as the omitted receiver only for constructor-like ABI signatures.
    /// Ghidra represents these as ordinary `thiscall` functions whose owner and function names match and whose
    /// return type points to an aggregate. Other methods keep the existing opaque receiver fallback.
    /// @param function Canonical function identity, including its owner namespace.
    /// @param signature Recovered function prototype.
    /// @param context Type lookup for resolving typedef and pointer layers.
    /// @return The signature return type for a constructor-like aggregate pointer, otherwise empty.
    [[nodiscard]] static std::optional<std::string>
    constructor_receiver_pointer_type(const core::FunctionSnapshot& function,
                                      const core::FunctionSignature& signature,
                                      const GeneratedSourceTextContext& context) {
        if (function.name.empty() || function.namespace_name.empty() || !context.find_type)
            return std::nullopt;
        const auto namespace_separator = function.namespace_name.rfind("::");
        const auto owner_name = namespace_separator == std::string::npos
                                    ? std::string_view{function.namespace_name}
                                    : std::string_view{function.namespace_name}.substr(namespace_separator + 2U);
        if (owner_name != function.name)
            return std::nullopt;

        std::set<std::string, std::less<>> visited;
        auto type_id = signature.return_type.value();
        const core::DataTypeDescriptor* type{};
        bool pointer_type{};
        while (!type_id.empty() && visited.emplace(type_id).second) {
            type = context.find_type(type_id);
            if (type == nullptr)
                return std::nullopt;
            if (type->kind == core::DataTypeKind::pointer)
                pointer_type = true;
            if (type->kind == core::DataTypeKind::typedef_type || type->kind == core::DataTypeKind::pointer) {
                type_id = type->element_type;
                continue;
            }
            break;
        }
        if (!pointer_type || type == nullptr || type->kind != core::DataTypeKind::structure)
            return std::nullopt;
        return signature.return_type.value();
    }

    /// Distinguishes block-comment continuation lines from pointer declarators that begin with `*`.
    /// @param line One source line visited while walking a wrapped declaration backwards.
    /// @param inside_block_comment State carried from later lines in the declaration.
    /// @return True when the line is a comment; updates the state for the preceding line.
    [[nodiscard]] static bool declaration_scan_line_is_comment(std::string_view line, bool& inside_block_comment) {
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string_view::npos)
            return true;
        const auto content = line.substr(first);
        if (content.starts_with("//") || content.starts_with("/*"))
            return true;

        auto search_position = content.size();
        while (search_position >= 2U) {
            const auto maximum_token_start = search_position - 2U;
            const auto open = content.rfind("/*", maximum_token_start);
            const auto close = content.rfind("*/", maximum_token_start);
            if (open == std::string_view::npos && close == std::string_view::npos)
                break;
            const auto token = close != std::string_view::npos && (open == std::string_view::npos || close > open)
                                   ? close
                                   : open;
            inside_block_comment = token == close;
            if (token == 0U)
                break;
            search_position = token;
        }
        return content.starts_with("*") && inside_block_comment;
    }

    /// Removes the decompiler's `default` label from a function declarator before it becomes C++ header text.
    /// @param declaration One trimmed function declaration copied from canonical decompiler output.
    /// @return The same declaration with an unknown calling-convention marker omitted.
    /// @post Explicit named conventions and every other declaration token remain unchanged.
    [[nodiscard]] static std::string omit_unknown_calling_convention(std::string declaration) {
        // Decompiler metadata spells an unknown model as `default`; C++ has no such calling-convention keyword.
        const auto marker = declaration.find(" default ");
        if (marker != std::string::npos)
            declaration.replace(marker, std::string_view{" default "}.size(), " ");
        return declaration;
    }

    /// Renders function and parameter documentation as stable single-line generated comments.
    /// @param signature Function signature to assign or inspect.
    [[nodiscard]] static std::string function_comment_text(const core::FunctionSignature& signature) {
        /// Replaces source line breaks so one model comment always occupies one generated line.
        const auto single_line = [](std::string_view value) {
            std::string result{value};
            for (auto& character : result)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return result;
        };
        std::string result;
        if (!signature.comment.empty())
            result += "// Function comment: " + single_line(signature.comment) + "\n";
        for (const auto& parameter : signature.parameters)
            if (!parameter.comment.empty())
                result += "// Parameter comment (" + parameter.name + "): " + single_line(parameter.comment) + "\n";
        return result;
    }
};

} // namespace recode::services::source_materialization
