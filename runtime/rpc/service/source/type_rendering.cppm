// Module purpose: This module maps canonical data-type descriptors to source-language declarations so generated headers
// reflect the shared type model.
export module recode.runtime.rpc.service.source.type_rendering;

import recode.core;
import std;

export namespace recode::runtime::rpc::service::source {

namespace core = recode::core;

/// Provides stateless type-name and C++ declarator algorithms over caller-owned canonical descriptors.
/// Resolver callbacks are borrowed only for one call, so the renderer owns no project or cache lifetime.
class TypeRendering final {
public:
    /// Returns the C++ name of a declaration with its namespace path attached.
    /// @param type Canonical type descriptor whose namespace and identifier form one source name.
    [[nodiscard]] static std::string qualified_name(const core::DataTypeDescriptor& type) {
        return type.namespace_name.empty() ? type.name : type.namespace_name + "::" + type.name;
    }

    /// Maps a canonical data type kind to the stable frontend wire category.
    /// @param kind Data-type category represented by the wire spelling.
    [[nodiscard]] static std::string wire_kind(core::DataTypeKind kind) {
        switch (kind) {
            case core::DataTypeKind::void_type:
            case core::DataTypeKind::boolean:
            case core::DataTypeKind::signed_integer:
            case core::DataTypeKind::unsigned_integer:
            case core::DataTypeKind::floating_point:
                return "primitive";
            case core::DataTypeKind::pointer:
                return "pointer";
            case core::DataTypeKind::array:
                return "array";
            case core::DataTypeKind::structure:
                return "struct";
            case core::DataTypeKind::union_type:
                return "union";
            case core::DataTypeKind::typedef_type:
                return "typedef";
            case core::DataTypeKind::enumeration:
                return "enum";
            case core::DataTypeKind::function_definition:
                return "function-signature";
            case core::DataTypeKind::unknown:
                return "unknown";
        }
        return "unknown";
    }

    /// Parses a frontend wire spelling and returns no value for unsupported categories.
    /// @param value Frontend wire spelling of a data-type category.
    [[nodiscard]] static std::optional<core::DataTypeKind> parse_wire_kind(std::string_view value) {
        static const std::map<std::string_view, core::DataTypeKind> kinds{
            {"primitive", core::DataTypeKind::unsigned_integer},
            {"unknown", core::DataTypeKind::unknown},
            {"void", core::DataTypeKind::void_type},
            {"boolean", core::DataTypeKind::boolean},
            {"signed_integer", core::DataTypeKind::signed_integer},
            {"unsigned_integer", core::DataTypeKind::unsigned_integer},
            {"floating_point", core::DataTypeKind::floating_point},
            {"pointer", core::DataTypeKind::pointer},
            {"array", core::DataTypeKind::array},
            {"struct", core::DataTypeKind::structure},
            {"structure", core::DataTypeKind::structure},
            {"union", core::DataTypeKind::union_type},
            {"typedef", core::DataTypeKind::typedef_type},
            {"enum", core::DataTypeKind::enumeration},
            {"enumeration", core::DataTypeKind::enumeration},
            {"function-signature", core::DataTypeKind::function_definition},
            {"function_definition", core::DataTypeKind::function_definition},
        };
        const auto iterator = kinds.find(value);
        return iterator == kinds.end() ? std::nullopt : std::optional{iterator->second};
    }

    /// Finds a whole identifier token so generated-source maps never select a substring of a larger name.
    /// @param line Source line or log line to process.
    /// @param token Cancellation token or authentication token associated with the operation.
    /// @param start The start input used to identify or retrieve the requested value.
    [[nodiscard]] static std::optional<std::size_t> find_identifier(std::string_view line, std::string_view token,
                                                                    std::size_t start = 0U) {
        if (token.empty())
            return std::nullopt;
        const auto is_identifier_character = [](char value) {
            return std::isalnum(static_cast<unsigned char>(value)) || value == '_';
        };
        for (auto position = line.find(token, start); position != std::string_view::npos;
             position = line.find(token, position + 1U)) {
            const bool starts_identifier = position == 0U || !is_identifier_character(line[position - 1U]);
            const auto end = position + token.size();
            const bool ends_identifier = end == line.size() || !is_identifier_character(line[end]);
            if (starts_identifier && ends_identifier)
                return position;
        }
        return std::nullopt;
    }

    /// Resolves an ID to its readable base spelling, expanding pointer and array wrappers recursively.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @return The base spelling and wrapper suffixes used by generated declarations.
    template <typename Resolver>
    [[nodiscard]] static std::string source_spelling(std::string_view id, const Resolver& resolver) {
        std::set<std::string> active;
        const auto spelling = [&](const auto& self, std::string_view current_id) -> std::string {
            const auto type = resolver(current_id);
            if (!type)
                return std::string{current_id};
            if (!active.insert(type->id).second)
                return qualified_name(*type);
            std::string result;
            if (type->kind == core::DataTypeKind::pointer)
                result = self(self, type->element_type) + "*";
            else if (type->kind == core::DataTypeKind::array)
                result = self(self, type->element_type) + "[" + std::to_string(type->element_count) + "]";
            else
                result = qualified_name(*type);
            active.erase(type->id);
            return result;
        };
        return spelling(spelling, id);
    }

    /// Produces a C++ declarator while respecting pointer/array precedence and recursive type graphs.
    /// @param id Stable type identity to resolve.
    /// @param declarator Name or abstract declarator inserted into the C++ declaration.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @return A C++ type declaration such as `uint32_t values[4]` or `uint32_t (*pointer)[4]`.
    template <typename Resolver>
    [[nodiscard]] static std::string source_declaration(std::string_view id, std::string declarator,
                                                        const Resolver& resolver) {
        std::set<std::string> active;
        const auto declare = [&](const auto& self, std::string_view current_id,
                                 std::string current_declarator) -> std::string {
            const auto type = resolver(current_id);
            if (!type)
                return std::string{current_id} + " " + current_declarator;
            if (!active.insert(type->id).second)
                return qualified_name(*type) + " " + current_declarator;

            std::string result;
            if (type->kind == core::DataTypeKind::pointer) {
                const auto target = resolver(type->element_type);
                // Parentheses are needed because array binding has higher precedence than pointer binding.
                current_declarator = target && target->kind == core::DataTypeKind::array
                                         ? "(*" + current_declarator + ")"
                                         : "*" + current_declarator;
                result = self(self, type->element_type, std::move(current_declarator));
            } else if (type->kind == core::DataTypeKind::array) {
                current_declarator += "[" + std::to_string(type->element_count) + "]";
                result = self(self, type->element_type, std::move(current_declarator));
            } else {
                result = qualified_name(*type) + " " + current_declarator;
            }

            active.erase(type->id);
            return result;
        };
        return declare(declare, id, std::move(declarator));
    }

    /// Resolves an ID to the complete display spelling and preserves pointer/array kinds for precedence.
    /// @param id Stable type identity to resolve.
    /// @param resolver Borrowed lookup that returns a descriptor copy or no value for an unknown ID.
    /// @return The complete user-facing spelling, or the input ID when resolution fails.
    template <typename Resolver>
    [[nodiscard]] static std::string display_name(std::string_view id, const Resolver& resolver) {
        std::set<std::string> active;
        const auto spelling = [&](const auto& self,
                                  std::string_view current_id) -> std::pair<std::string, core::DataTypeKind> {
            const auto type = resolver(current_id);
            if (!type)
                return {std::string{current_id}, core::DataTypeKind::unknown};
            if (!active.insert(type->id).second)
                return {qualified_name(*type), type->kind};
            std::pair<std::string, core::DataTypeKind> result;
            if (type->kind == core::DataTypeKind::pointer) {
                const auto target = self(self, type->element_type);
                result = {target.second == core::DataTypeKind::array ? "(" + target.first + ")*" : target.first + "*",
                          type->kind};
            } else if (type->kind == core::DataTypeKind::array) {
                const auto element = self(self, type->element_type);
                const auto suffix = "[" + std::to_string(type->element_count) + "]";
                result = {element.second == core::DataTypeKind::pointer ? "(" + element.first + ")" + suffix
                                                                        : element.first + suffix,
                          type->kind};
            } else {
                result = {qualified_name(*type), type->kind};
            }
            active.erase(type->id);
            return result;
        };
        return spelling(spelling, id).first;
    }
};

} // namespace recode::runtime::rpc::service::source
