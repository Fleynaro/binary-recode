// Module purpose: Renders deterministic canonical C++ text for generated types, globals, and function declarations.
// It separates source formatting from RPC routing and project ownership, while keeping generated function headers
// compilable and read-only for consumers such as runtime patches.
export module recode.runtime.rpc.service.source.text_builder;

import recode.core;
import recode.runtime.rpc.service.source.generated_global_symbol;
import recode.runtime.rpc.service.source.type_rendering;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;

/// Supplies short-lived canonical type lookups and rendering callbacks to generated text algorithms.
struct GeneratedSourceTextContext final {
    /// Generated files that contain projected data type declarations.
    std::vector<core::DataTypeFileBinding> data_type_files;
    /// Fast identity-to-header lookup built once so one-header-per-type projects do not scan the full catalog per edge.
    std::unordered_map<std::string, std::string> type_file_paths_by_id;
    /// Callback that resolves a data-type identity to a descriptor borrowed from the active query snapshot.
    /// Returned pointers stay valid only while the snapshot or renderer-owned lookup cache remains alive.
    std::function<const core::DataTypeDescriptor*(std::string_view)> find_type;
    /// Callback that resolves the source-language spelling of a data type.
    std::function<std::string(std::string_view)> source_type_spelling;
    /// Callback that builds a declaration for the selected data type.
    std::function<std::string(std::string_view, std::string)> source_type_declaration;
    /// Callback that resolves one type's generated header through its stable file identity.
    std::function<std::optional<std::string>(std::string_view)> find_type_file_path;
    /// Callback that identifies selected string data by address so it stays a literal instead of a global declaration.
    std::function<bool(std::string_view, std::uint64_t)> is_string_data_at_address;
};

/// Produces deterministic C++ text for canonical type files and generated global declarations.
class GeneratedSourceTextBuilder final {
public:
    /// Builds the dependency index shared by a generated-source rendering pass.
    /// @param bindings Canonical type-file bindings whose members each point at their owning generated header.
    /// @return Owning map from stable data-type identity to project-relative header path.
    [[nodiscard]] static std::unordered_map<std::string, std::string> index_type_file_paths(
        std::span<const core::DataTypeFileBinding> bindings) {
        std::size_t membership_count{};
        for (const auto& binding : bindings)
            membership_count += binding.type_ids.size();
        std::unordered_map<std::string, std::string> paths;
        paths.reserve(membership_count);
        for (const auto& binding : bindings)
            for (const auto& type_id : binding.type_ids)
                paths.try_emplace(type_id, binding.relative_path);
        return paths;
    }

    /// Resolves a type's generated header in constant time, with a small-fixture fallback for direct builder callers.
    /// @param context Rendering context containing bindings and an optional prebuilt identity index.
    /// @param type_id Stable canonical data-type identity to locate.
    /// @return Project-relative path when the type owns a generated header, or an empty optional otherwise.
    [[nodiscard]] static std::optional<std::string> type_file_path(
        const GeneratedSourceTextContext& context, std::string_view type_id) {
        if (!context.type_file_paths_by_id.empty()) {
            const auto found = context.type_file_paths_by_id.find(std::string{type_id});
            if (found != context.type_file_paths_by_id.end())
                return found->second;
        }
        if (context.find_type_file_path)
            if (const auto path = context.find_type_file_path(type_id))
                return path;
        for (const auto& binding : context.data_type_files)
            if (std::ranges::find(binding.type_ids, type_id) != binding.type_ids.end())
                return binding.relative_path;
        return std::nullopt;
    }

    /// Renders canonical descriptors into the generated type header for one bound file.
    /// @param types Data type descriptors to validate or render.
    /// @param relative_path Project-relative path to use for the generated file.
    /// @param context Generation options and project facts used to build source artifacts.
    [[nodiscard]] static std::string render_type_file(std::span<const core::DataTypeDescriptor> types,
                                                      std::string_view relative_path,
                                                      const GeneratedSourceTextContext& context) {
        /// Keeps user-provided type comments on one generated source line.
        const auto comment = [](std::string value) {
            for (auto& character : value)
                if (character == '\r' || character == '\n')
                    character = ' ';
            return value;
        };
        std::set<std::string> dependencies;
        /// Resolves wrapper types recursively so only emitted declarations become header dependencies.
        const std::function<void(std::string_view)> add_dependency = [&](std::string_view id) {
            const auto type = context.find_type(id);
            if (!type)
                return;
            if (type->kind == core::DataTypeKind::pointer || type->kind == core::DataTypeKind::array) {
                add_dependency(type->element_type);
                return;
            }
            dependencies.insert(type->id);
        };
        for (const auto& type : types) {
            if (!type.element_type.empty())
                add_dependency(type.element_type);
            for (const auto& field : type.fields)
                add_dependency(field.type_id);
            if (type.function_signature) {
                add_dependency(type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters)
                    add_dependency(parameter.type_id);
            }
        }

        std::map<std::string, const core::DataTypeDescriptor*> declarations_by_id;
        for (const auto& type : types)
            declarations_by_id.emplace(type.id, &type);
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
            /// Adds named definitions required to spell one field, retaining indirection as a forward-declaration edge.
            const std::function<void(std::string_view)> add_definition_dependency = [&](std::string_view id) {
                const auto dependency = context.find_type(id);
                if (!dependency)
                    return;
                if (dependency->kind == core::DataTypeKind::pointer)
                    return;
                if (dependency->kind == core::DataTypeKind::array) {
                    add_definition_dependency(dependency->element_type);
                    return;
                }
                if (dependency->id != type.id && declarations_by_id.contains(dependency->id))
                    direct_dependencies.insert(dependency->id);
            };
            if (!type.element_type.empty())
                add_definition_dependency(type.element_type);
            for (const auto& field : type.fields)
                add_definition_dependency(field.type_id);
            if (type.function_signature) {
                add_definition_dependency(type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters)
                    add_definition_dependency(parameter.type_id);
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
        stable_input_order.reserve(types.size());
        for (const auto& type : types)
            stable_input_order.push_back(&type);
        std::ranges::stable_sort(stable_input_order, [](const auto* left, const auto* right) {
            return left->id < right->id;
        });
        for (const auto* type : stable_input_order)
            visit_type(visit_type, *type);

        /// Opens every namespace component so nested definitions also work when their parent has no prior declaration.
        const auto open_namespace = [](std::string_view qualified_namespace) {
            std::string result;
            std::size_t begin = 0U;
            while (begin < qualified_namespace.size()) {
                const auto separator = qualified_namespace.find("::", begin);
                const auto end = separator == std::string_view::npos ? qualified_namespace.size() : separator;
                result += "namespace " + TypeRendering::source_identifier(qualified_namespace.substr(begin, end - begin)) +
                          " {\n";
                if (separator == std::string_view::npos)
                    break;
                begin = separator + 2U;
            }
            return result;
        };
        /// Closes the namespace components opened by `open_namespace` in reverse order.
        const auto close_namespace = [](std::string_view qualified_namespace) {
            std::vector<std::string_view> components;
            std::size_t begin = 0U;
            while (begin < qualified_namespace.size()) {
                const auto separator = qualified_namespace.find("::", begin);
                const auto end = separator == std::string_view::npos ? qualified_namespace.size() : separator;
                components.push_back(qualified_namespace.substr(begin, end - begin));
                if (separator == std::string_view::npos)
                    break;
                begin = separator + 2U;
            }
            std::string result;
            for (auto component = components.rbegin(); component != components.rend(); ++component)
                result += "} // namespace " + std::string{*component} + "\n";
            return result;
        };

        std::string result =
            "// Generated by ReCode C++23 type projection.\n#pragma once\n\n#include <cstddef>\n#include <cstdint>\n";
        // These declarations let independently generated headers refer to one another through pointers without
        // requiring a complete object layout at include time.
        for (const auto* type : ordered_types) {
            if (type->kind != core::DataTypeKind::structure && type->kind != core::DataTypeKind::union_type &&
                type->kind != core::DataTypeKind::enumeration)
                continue;
            const auto type_namespace = TypeRendering::source_namespace_name(type->namespace_name);
            const auto type_name = TypeRendering::source_name(*type);
            if (!type_namespace.empty())
                result += open_namespace(type_namespace);
            if (type->kind == core::DataTypeKind::structure)
                result += "struct " + type_name + ";\n";
            else if (type->kind == core::DataTypeKind::union_type)
                result += "union " + type_name + ";\n";
            else {
                const auto underlying = type->signed_value ? "int" : "uint";
                result += "enum class " + type_name + " : std::" + underlying +
                          std::to_string(type->size * 8U) + "_t;\n";
            }
            if (!type_namespace.empty())
                result += close_namespace(type_namespace);
        }
        std::set<std::string> include_paths;
        for (const auto& dependency_id : dependencies)
            if (const auto path = type_file_path(context, dependency_id); path && *path != relative_path)
                include_paths.emplace(std::filesystem::path(*path).generic_string());
        for (const auto& include_path : include_paths)
            result += "\n#include \"" + include_path + "\"";
        result += "\n\n";
        std::set<std::string> emitted_source_declarations;
        for (const auto* type_pointer : ordered_types) {
            const auto& type = *type_pointer;
            if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array) {
                // Pointer and array descriptors are real Ghidra catalog entries, but C++ expresses them as declarators;
                // keeping a small annotated header makes their indexed source path resolve to a real project file.
                result += "// <recode-type id=\"" + type.id + "\">\n// Ghidra " +
                          std::string{type.kind == core::DataTypeKind::pointer ? "pointer" : "array"} +
                          " type wrapper for " +
                          (type.element_type.empty() ? std::string{"an unresolved element"} : type.element_type) +
                          ".\n// </recode-type>\n\n";
                continue;
            }
            const auto type_namespace = TypeRendering::source_namespace_name(type.namespace_name);
            const auto type_name = TypeRendering::source_name(type);
            const auto declaration_key = type_namespace.empty() ? type_name : type_namespace + "::" + type_name;
            if (!emitted_source_declarations.emplace(declaration_key).second)
                continue;
            // `bool` is a C++ built-in; emitting `using bool = bool` would make the whole imported header ill-formed.
            if (type.kind == core::DataTypeKind::boolean && type_name == "bool")
                continue;
            if (!type.comment.empty())
                result += "// " + comment(type.comment) + "\n";
            result += "// <recode-type id=\"" + type.id + "\">\n";
            // Namespace blocks keep the declaration identifier itself valid C++ while preserving its PDB scope.
            if (!type_namespace.empty())
                result += open_namespace(type_namespace);
            switch (type.kind) {
                case core::DataTypeKind::structure:
                case core::DataTypeKind::union_type: {
                    const bool is_structure = type.kind == core::DataTypeKind::structure;
                    result += "#pragma pack(push, 1)\n";
                    result += is_structure ? "struct " : "union ";
                    if (type.alignment != 0)
                        result += "alignas(" + std::to_string(type.alignment) + ") ";
                    result += type_name + " {\n";
                    std::vector<const core::DataTypeField*> ordered_fields;
                    ordered_fields.reserve(type.fields.size());
                    for (const auto& field : type.fields)
                        ordered_fields.push_back(&field);
                    std::ranges::stable_sort(ordered_fields, [](const auto* left, const auto* right) {
                        return left->offset < right->offset ||
                               (left->offset == right->offset && left->ordinal < right->ordinal);
                    });
                    // Synthetic byte arrays fill exact gaps without entering the persisted type descriptor.
                    std::set<std::string> occupied_names;
                    for (const auto* field : ordered_fields)
                        occupied_names.insert(field->name);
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
                    std::uint64_t cursor = 0;
                    std::size_t index = 0;
                    while (index < ordered_fields.size()) {
                        const auto* field = ordered_fields[index];
                        if (is_structure && field->offset > cursor) {
                            emit_padding(static_cast<std::uint64_t>(field->offset) - cursor, "layout gap");
                            cursor = field->offset;
                        }
                        if (is_structure && field->bit_size != 0) {
                            const auto storage_offset = field->offset;
                            const auto storage_length = field->length;
                            const auto storage_type = field->type_id;
                            std::vector<const core::DataTypeField*> storage_fields;
                            do {
                                storage_fields.push_back(ordered_fields[index]);
                                ++index;
                            } while (index < ordered_fields.size() && ordered_fields[index]->bit_size != 0 &&
                                     ordered_fields[index]->offset == storage_offset &&
                                     ordered_fields[index]->length == storage_length &&
                                     ordered_fields[index]->type_id == storage_type);
                            std::ranges::stable_sort(storage_fields, [](const auto* left, const auto* right) {
                                return left->bit_offset < right->bit_offset ||
                                       (left->bit_offset == right->bit_offset && left->ordinal < right->ordinal);
                            });
                            std::uint64_t bit_cursor = 0;
                            for (const auto* bit_field : storage_fields) {
                                const auto referenced = context.find_type(bit_field->type_id);
                                const auto field_type =
                                    referenced ? context.source_type_spelling(bit_field->type_id) : std::string{"void"};
                                if (bit_field->bit_offset > bit_cursor)
                                    result +=
                                        "    " + field_type + " : " +
                                        std::to_string(static_cast<std::uint64_t>(bit_field->bit_offset) - bit_cursor) +
                                        "; // synthetic bit padding\n";
                                result += "    " + field_type + " " + bit_field->name + " : " +
                                          std::to_string(bit_field->bit_size) + "; // offset " +
                                          std::to_string(bit_field->offset) + " | bit offset " +
                                          std::to_string(bit_field->bit_offset) + " | " +
                                          (bit_field->comment.empty() ? "No comment" : comment(bit_field->comment)) +
                                          "\n";
                                bit_cursor = static_cast<std::uint64_t>(bit_field->bit_offset) + bit_field->bit_size;
                            }
                            cursor = std::max(cursor, static_cast<std::uint64_t>(storage_offset) + storage_length);
                            continue;
                        }
                        const auto referenced = context.find_type(field->type_id);
                        const auto field_declaration =
                            referenced ? context.source_type_declaration(field->type_id, field->name)
                                       : "void " + field->name;
                        result += "    " + field_declaration + "; // offset " + std::to_string(field->offset) + " | " +
                                  (field->comment.empty() ? "No comment" : comment(field->comment)) + "\n";
                        if (is_structure)
                            cursor = std::max(cursor, static_cast<std::uint64_t>(field->offset) + field->length);
                        ++index;
                    }
                    if (is_structure && type.size > cursor)
                        emit_padding(static_cast<std::uint64_t>(type.size) - cursor, "trailing layout gap");
                    if (!is_structure) {
                        std::uint64_t largest_member = 0;
                        for (const auto* field : ordered_fields)
                            largest_member = std::max<std::uint64_t>(largest_member, field->length);
                        if (type.size > largest_member)
                            // Union members overlap at byte zero, so a backing byte-array member must span the
                            // complete declared extent rather than only the difference from the largest field.
                            emit_padding(type.size, "union storage extent");
                    }
                    result += "};\n#pragma pack(pop)\n";
                    if (type.size != 0)
                        result += "static_assert(sizeof(" + type_name + ") == " + std::to_string(type.size) +
                                  ", \"ReCode type size mismatch: " + type_name + "\");\n";
                    if (type.alignment != 0)
                        result += "static_assert(alignof(" + type_name + ") == " + std::to_string(type.alignment) +
                                  ", \"ReCode type alignment mismatch: " + type_name + "\");\n";
                    for (const auto& field : type.fields)
                        if (field.bit_size == 0)
                            result += "static_assert(offsetof(" + type_name + ", " + field.name +
                                      ") == " + std::to_string(field.offset) +
                                      ", \"ReCode field offset mismatch: " + field.name + "\");\n";
                    break;
                }
                case core::DataTypeKind::enumeration: {
                    const auto signed_type = type.signed_value ? "int" : "uint";
                    const auto width = type.size * 8U;
                    result += "enum class " + type_name + " : std::" + signed_type + std::to_string(width) + "_t {\n";
                    for (const auto& value : type.enum_values)
                        result += "    " + value.name + " = " + std::to_string(value.value) + "," + " // " +
                                  (value.comment.empty() ? "No comment" : comment(value.comment)) + "\n";
                    result += "};\n";
                    if (type.size != 0)
                        result += "static_assert(sizeof(" + type_name + ") == " + std::to_string(type.size) +
                                  ", \"ReCode enum size mismatch: " + type_name + "\");\n";
                    if (type.alignment != 0)
                        result += "static_assert(alignof(" + type_name + ") == " + std::to_string(type.alignment) +
                                  ", \"ReCode enum alignment mismatch: " + type_name + "\");\n";
                    break;
                }
                case core::DataTypeKind::typedef_type:
                    result += "using " + type_name + " = " + context.source_type_spelling(type.element_type) + ";\n";
                    break;
                case core::DataTypeKind::function_definition:
                    if (!type.function_signature) {
                        const auto function_spelling = type.source_archive && *type.source_archive == "ghidra.gzf"
                                                           ? std::string{"void()"}
                                                           : std::string{"void(*)()"};
                        result += "using " + type_name + " = " + function_spelling + ";\n";
                        break;
                    }
                    for (const auto& parameter : type.function_signature->parameters)
                        result += "// Parameter " + parameter.name + ": " +
                                  (parameter.comment.empty() ? "No comment" : comment(parameter.comment)) + "\n";
                    if (type.source_archive && *type.source_archive == "ghidra.gzf") {
                        const auto function_type = context.source_type_declaration(type.id, std::string{});
                        result += "using " + type_name + " = " + function_type + ";\n";
                        break;
                    }
                    result += "using " + type_name + " = " +
                              context.source_type_spelling(type.function_signature->return_type) + "(*) (";
                    for (std::size_t index = 0; index < type.function_signature->parameters.size(); ++index) {
                        if (index != 0)
                            result += ", ";
                        const auto& parameter = type.function_signature->parameters[index];
                        result += context.source_type_spelling(parameter.type_id) + " " + parameter.name;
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
                    else {
                        const auto width = std::min<std::uint32_t>(64, std::max<std::uint32_t>(8, type.size * 8));
                        const auto integer_type = type.kind == core::DataTypeKind::signed_integer ? "int" : "uint";
                        result += "using " + type_name + " = std::" + integer_type + std::to_string(width) + "_t;\n";
                    }
                    break;
            }
            result += "// </recode-type>\n\n";
            if (!type_namespace.empty())
                result += close_namespace(type_namespace) + "\n";
        }
        // The decompiler emits `code **` for indirect calls with no recovered prototype. A plain function type keeps
        // its existing `(**(code **)slot)()` expressions valid C++ while preserving the x64 RAX result width.
        // Emit this compatibility declaration only in the primitive header and only when no canonical `code` type
        // already owns the spelling, so a user-provided declaration is never duplicated.
        const bool has_uint8_primitive = std::ranges::any_of(
            types, [](const auto& type) { return type.id == "type.uint8" && type.name == "uint8"; });
        const bool already_declares_code =
            std::ranges::any_of(types, [](const auto& type) { return type.name == "code"; });
        if (relative_path == "types/primitives.h" && has_uint8_primitive && !already_declares_code)
            result += "// Unprototyped decompiler function type used by indirect calls.\nusing code = uint8(...);\n";
        return result;
    }

    /// Renders stable non-string global declarations and their canonical type-header dependencies.
    /// @param symbols Symbols to resolve, index, or include in the result.
    /// @param context Generation options and project facts used to build source artifacts.
    /// @param global_type_overrides Session-local type selections applied by stable symbol identity.
    /// @param renamed_symbol_id Optional symbol whose process-local name override is applied without copying the map.
    /// @param renamed_symbol_name Effective spelling for `renamed_symbol_id` when supplied.
    [[nodiscard]] static std::string render_global_file(const std::map<std::string, GeneratedGlobalSymbol>& symbols,
                                                        const GeneratedSourceTextContext& context,
                                                        const std::map<std::string, std::string>& global_type_overrides = {},
                                                        std::string_view renamed_symbol_id = {},
                                                        std::string_view renamed_symbol_name = {}) {
        // Persisted string facts are authoritative; imported C-string type names cover older unmarked string objects.
        const auto is_string_data_symbol = [&](const GeneratedGlobalSymbol& symbol) {
            if (context.is_string_data_at_address &&
                context.is_string_data_at_address(symbol.space, symbol.address))
                return true;
            const auto override = global_type_overrides.find(symbol.id);
            const auto type_id = override == global_type_overrides.end() ? std::string_view{symbol.type_id}
                                                                          : std::string_view{override->second};
            if (type_id.empty() || !context.find_type)
                return false;
            const auto* type = context.find_type(type_id);
            return type != nullptr && TypeRendering::is_string_type_name(type->name);
        };
        std::string result = "// Generated by ReCode C++23 global projection.\n#pragma once\n";
        std::set<std::string> dependencies;
        const auto& type_files = context.data_type_files;
        const auto primitive_file =
            std::ranges::find(type_files, "type-file.primitives", &core::DataTypeFileBinding::id);
        const bool has_primitive_file = primitive_file != type_files.end();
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
                if (const auto path = type_file_path(context, type->id))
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
            if (is_string_data_symbol(symbol))
                continue;
            const auto override = global_type_overrides.find(symbol_id);
            const auto type_id = override == global_type_overrides.end() ? std::string_view{symbol.type_id}
                                                                          : std::string_view{override->second};
            if (!type_id.empty()) {
                std::set<std::string> visited;
                add_dependency(type_id, visited);
            }
        }
        for (const auto& include_path : dependencies)
            result += "#include \"" + include_path + "\"\n";
        if (!dependencies.empty())
            result.push_back('\n');

        std::vector<const GeneratedGlobalSymbol*> ordered_symbols;
        ordered_symbols.reserve(symbols.size());
        for (const auto& [unused, symbol] : symbols) {
            static_cast<void>(unused);
            if (!is_string_data_symbol(symbol))
                ordered_symbols.push_back(&symbol);
        }
        /// Orders declarations by address so output is stable regardless of function discovery order.
        const auto effective_name = [renamed_symbol_id, renamed_symbol_name](const auto* symbol) {
            return symbol->id == renamed_symbol_id ? renamed_symbol_name : std::string_view{symbol->name};
        };
        std::ranges::sort(ordered_symbols, [&](const auto* left, const auto* right) {
            return std::tuple{std::string_view{left->space}, left->address, effective_name(left)} <
                   std::tuple{std::string_view{right->space}, right->address, effective_name(right)};
        });
        for (const auto* symbol : ordered_symbols) {
            const auto& name = effective_name(symbol);
            result += "// <recode-global id=\"" + symbol->id + "\">\nextern ";
            const auto override = global_type_overrides.find(symbol->id);
            const auto type_id = override == global_type_overrides.end() ? std::string_view{symbol->type_id}
                                                                          : std::string_view{override->second};
            const auto* type = type_id.empty() ? nullptr : context.find_type(type_id);
            if (type && type->kind == core::DataTypeKind::array) {
                result += context.source_type_spelling(type->element_type) + " " + std::string{name} + "[" +
                          std::to_string(type->element_count) + "]";
            } else if (type && type->kind != core::DataTypeKind::void_type &&
                       type->kind != core::DataTypeKind::unknown) {
                result += context.source_type_spelling(type_id) + " " + std::string{name};
            } else if (symbol->size == 1 || symbol->size == 2 || symbol->size == 4 || symbol->size == 8) {
                const auto width = symbol->size * 8U;
                result += has_primitive_file ? "uint" + std::to_string(symbol->size) + " " + std::string{name}
                                             : "std::uint" + std::to_string(width) + "_t " + std::string{name};
            } else {
                const auto byte_type = has_primitive_file ? "uint1 " : "std::uint8_t ";
                result += byte_type + std::string{name} + "[" + std::to_string(std::max(1U, symbol->size)) + "]";
            }
            result += ";\n// </recode-global>\n\n";
        }
        return result;
    }

    /// Resolves canonical function and declaration types to generated header dependencies.
    /// @param function Function identity or snapshot to process.
    /// @param source Source text to inspect or transform.
    /// @param context Generation options and project facts used to build source artifacts.
    [[nodiscard]] static std::vector<std::string>
    function_type_header_includes(const core::FunctionSnapshot& function, std::string_view source,
                                  const GeneratedSourceTextContext& context) {
        if (context.data_type_files.empty() && context.type_file_paths_by_id.empty() &&
            !context.find_type_file_path)
            return {};

        std::set<std::string> referenced_types;
        if (function.signature) {
            referenced_types.insert(function.signature->return_type.value());
            for (const auto& parameter : function.signature->parameters)
                referenced_types.insert(parameter.type.value());
        }
        for (const auto& variable : function.variables)
            referenced_types.insert(variable.type.value());

        const auto& bindings = context.data_type_files;
        std::set<std::string> include_paths;
        const auto source_declaration = source.substr(0, source.find('{'));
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
            if (!type || type->kind == core::DataTypeKind::void_type || type->kind == core::DataTypeKind::pointer ||
                type->kind == core::DataTypeKind::array)
                continue;

            if (const auto path = type_file_path(context, type->id))
                include_paths.insert(std::filesystem::path(*path).generic_string());
        }

        const auto primitive_binding = std::ranges::find(bindings, "type-file.primitives",
                                                          &core::DataTypeFileBinding::id);
        if (primitive_binding != bindings.end()) {
            const auto& binding = *primitive_binding;
            const bool used_in_declaration = std::ranges::any_of(binding.type_ids, [&](const auto& type_id) {
                const auto type = context.find_type(type_id);
                return type && contains_identifier(source_declaration, type->name);
            });
            if (used_in_declaration)
                include_paths.insert(std::filesystem::path(binding.relative_path).generic_string());
        }

        return {include_paths.begin(), include_paths.end()};
    }

    /// Renders simple pointer types in the generated declaration style `Target* value` while preserving complex
    /// array and function-pointer precedence from the shared declarator builder.
    /// @param type_id Canonical type identity requested by the prototype.
    /// @param declarator Parameter name or function name to place after the pointer spelling.
    /// @param context Type lookup and spelling callbacks for the active project.
    /// @return A readable pointer declaration or the general declarator result for a complex type.
    [[nodiscard]] static std::string render_signature_type_declaration(std::string_view type_id, std::string declarator,
                                                                       const GeneratedSourceTextContext& context) {
        if (!context.source_type_declaration || !context.find_type)
            return {};
        const auto root = context.find_type(type_id);
        if (!root || root->kind != core::DataTypeKind::pointer)
            return context.source_type_declaration(type_id, std::move(declarator));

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
            simple_pointee = pointee->kind != core::DataTypeKind::array &&
                             pointee->kind != core::DataTypeKind::function_definition;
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
    [[nodiscard]] static std::string render_function_declaration(
        const core::FunctionSnapshot& function, std::string_view source,
        const std::optional<core::FunctionSignature>& signature, const GeneratedSourceTextContext& context) {
        const auto open_brace = source.find('{');
        if (open_brace == std::string_view::npos)
            return {};
        auto declaration_end = open_brace;
        while (declaration_end != 0U && std::isspace(static_cast<unsigned char>(source[declaration_end - 1U])))
            --declaration_end;
        const auto last_line_break = source.rfind('\n', declaration_end - 1U);
        auto declaration_start = last_line_break == std::string_view::npos ? 0U : last_line_break + 1U;
        while (declaration_start != 0U) {
            const auto previous_line_end = declaration_start - 1U;
            if (previous_line_end == 0U)
                break;
            const auto previous_line_break = source.rfind('\n', previous_line_end - 1U);
            const auto previous_line_start = previous_line_break == std::string_view::npos ? 0U : previous_line_break + 1U;
            const auto previous_line = source.substr(previous_line_start, previous_line_end - previous_line_start);
            const auto first = previous_line.find_first_not_of(" \t\r");
            if (first == std::string_view::npos || previous_line.substr(first).starts_with("//") ||
                previous_line.substr(first).starts_with("/*") || previous_line.substr(first).starts_with("*"))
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
                return omit_unknown_calling_convention(std::move(declaration));

            // Locate the native spelling first because the canonical project name may differ from the emitted token.
            std::string native_name;
            std::size_t native_name_start = std::string::npos;
            std::size_t native_name_end = open_parenthesis;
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
                    return omit_unknown_calling_convention(std::move(declaration));
                native_name = declaration.substr(native_name_start, native_name_end - native_name_start);
            }

            // A snapshot FUN_<address> label is only a fallback; do not erase a better name already known natively.
            const bool has_project_name =
                !function.name.empty() && function.name != std::format("FUN_{:X}", function.key.entry.offset);
            const std::string function_name = has_project_name ? function.name : native_name;
            if (!signature || !context.source_type_declaration) {
                // Keep native ABI text when no project prototype exists, but still render a known function identity.
                if (has_project_name && native_name != function.name)
                    declaration.replace(native_name_start, native_name_end - native_name_start, function.name);
                return omit_unknown_calling_convention(std::move(declaration));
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
                for (const auto candidate : {std::string_view{"__cdecl"}, std::string_view{"__stdcall"},
                                             std::string_view{"__fastcall"}, std::string_view{"__thiscall"},
                                             std::string_view{"__vectorcall"}})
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

            auto result = render_signature_type_declaration(signature->return_type.value(), function_name, context);
            if (result.empty()) {
                // A missing type descriptor must not undo the name correction that remains possible from source text.
                if (has_project_name && native_name != function.name)
                    declaration.replace(native_name_start, native_name_end - native_name_start, function.name);
                return omit_unknown_calling_convention(std::move(declaration));
            }
            if (!convention.empty()) {
                const auto rendered_name = result.rfind(function_name);
                if (rendered_name != std::string::npos)
                    result.insert(rendered_name, convention + " ");
            }
            result.insert(0U, declaration_prefix);
            result.push_back('(');
            for (std::size_t index = 0U; index < signature->parameters.size(); ++index) {
                if (index != 0U)
                    result += ", ";
                const auto& parameter = signature->parameters[index];
                result += render_signature_type_declaration(parameter.type.value(), parameter.name, context);
            }
            if (signature->variadic) {
                if (!signature->parameters.empty())
                    result += ", ";
                result += "...";
            } else if (signature->parameters.empty()) {
                result += "void";
            }
            result.push_back(')');
            return result;
        }
        return {};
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
                                                            const GeneratedSourceTextContext& context) {
        const auto type_includes = function_type_header_includes(function, source, context);
        std::string header = "#pragma once\n\n";
        for (const auto& include_path : type_includes)
            header += "#include \"" + include_path + "\"\n";
        if (!type_includes.empty())
            header.push_back('\n');

        const auto declaration = render_function_declaration(function, source, signature, context);
        if (!declaration.empty())
            return header + (signature ? function_comment_text(*signature) : std::string{}) + declaration + ";\n";
        return header + (signature ? function_comment_text(*signature) : std::string{}) + "void " + function.name +
               "();\n";
    }

private:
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

} // namespace recode::runtime::rpc::service::source
