// Module purpose: Implements bounded per-file materialization and typed source-map assembly.
// Runtime supplies revision-pinned inputs and remains responsible for scheduling, storage, and publication.
export module recode.services.source_materialization.materialization_service;

import recode.core;
import recode.services.source_materialization.source_map_builder;
import recode.services.source_materialization.function_source_map_builder;
import recode.services.source_materialization.function_signature_recovery;
import recode.services.source_materialization.global_symbol_merger;
import recode.services.source_materialization.global_symbol_resolver;
import recode.services.source_materialization.global_symbol_policy;
import recode.services.source_materialization.global_initializer_planner;
import recode.services.source_materialization.global_shard_ownership;
import recode.services.source_materialization.global_shard_planner;
import recode.services.source_materialization.high_pcode_projector;
import recode.services.source_materialization.source_text_rewriter;
import recode.services.source_materialization.structure_method_planner;
import recode.services.source_materialization.text_builder;
import recode.services.source_materialization.type_rendering;
import recode.source_materialization.msvc_name_mangler;
import recode.observability.telemetry;
import std;

namespace telemetry = recode::observability::telemetry;

namespace {

/// Checks a source type spelling before it is interpolated into an address-backed pointer declaration.
/// @param spelling Bounded native or project type spelling supplied for one semantically verified pointer value.
/// @return True only when the text is a single safe type-id without declarator injection or unbalanced templates.
[[nodiscard]] bool is_safe_pointer_type_spelling(std::string_view spelling) {
    if (spelling.empty() || spelling.size() > 4096U)
        return false;
    std::size_t template_depth{};
    for (const auto character : spelling) {
        const auto byte = static_cast<unsigned char>(character);
        if (std::isalnum(byte) != 0 || character == '_' || character == ':' || character == '*' ||
            character == ' ' || character == '\t' || character == ',')
            continue;
        if (character == '<') {
            ++template_depth;
            continue;
        }
        if (character == '>') {
            if (template_depth == 0U)
                return false;
            --template_depth;
            continue;
        }
        return false;
    }
    return template_depth == 0U && spelling.find_first_not_of(" \t") != std::string_view::npos;
}

/// Identifies a declaration marker that lets grouped files deduplicate verified pointer fallbacks at file scope.
constexpr std::string_view verified_pointer_fallback_comment{" // ReCode verified native pointer fallback"};
/// Identifies initialized image bytes when collecting declarations from member translation units.
constexpr std::string_view verified_byte_storage_comment{" // ReCode verified native byte storage"};

} // namespace

namespace recode::services::source_materialization {

namespace core = recode::core;

/// Project-wide function count above which generated function files receive address-prefix folders.
export inline constexpr std::size_t default_function_directory_member_limit{1000U};

/// Returns the stable Ghidra-style basename derived only from a function entry address.
export [[nodiscard]] std::string function_source_name(const core::FunctionSnapshot& function) {
    std::ostringstream address;
    address << std::hex << std::uppercase << function.key.entry.offset;
    return "FUN_" + address.str();
}

/// Computes the stable paired function paths shared by artifact generation, mutation planning, and source views.
export [[nodiscard]] core::Result<core::SourceMaterializationFunctionSourcePaths>
function_source_paths(const core::FunctionSnapshot& function, std::size_t function_count) {
    const auto name = function_source_name(function);
    std::filesystem::path suffix;
    if (function_count > default_function_directory_member_limit) {
        const std::string_view address_suffix{name.data() + 4U, name.size() - 4U};
        for (std::size_t length = 2U; length < address_suffix.size(); length += 2U)
            suffix /= "FUN_" + std::string{address_suffix.substr(0U, length)};
    }
    suffix /= name;
    suffix /= name + ".cpp";
    const auto namespace_identity = function.namespace_id.empty()
                                        ? (function.namespace_name.empty() ? std::string{"<global>"}
                                                                          : function.namespace_name)
                                        : function.namespace_id.value();
    const auto namespace_components = core::generated_source_namespace_path(function.namespace_name);
    const auto implementation = core::generated_source_namespaced_relative_path(
        function.undefined ? "functions/undefined" : "functions", namespace_components, suffix, namespace_identity);
    auto declaration = implementation;
    declaration.replace_extension(".h");
    return core::SourceMaterializationFunctionSourcePaths{implementation.generic_string(),
                                                          declaration.generic_string()};
}

namespace {

/// Resolves narrow member-access expressions against the types already selected for one function.
/// Both ordinary and grouped source composition use it; unresolved expressions never imply an integer or pointer.
class FunctionExpressionTypes final {
public:
    /// @param find_type Borrowed, bounded descriptor lookup, valid for this composition only.
    /// @param target_pointer_size Native pointer width for this source target, or zero when unknown.
    /// @param source_namespace Exact emitted namespace of the free function, for unqualified global lookup.
    explicit FunctionExpressionTypes(
        const std::function<const core::DataTypeDescriptor*(std::string_view)>& find_type,
        std::size_t target_pointer_size = 0U, std::string_view source_namespace = {})
        : find_type_{find_type}, target_pointer_size_{target_pointer_size},
          source_namespace_{normalize_name(source_namespace)} {}

    /// Records one visible source root without doing lookups for unused names.
    /// @param name Exact emitted identifier, including its namespace for qualified globals.
    /// @param type Stable identity or, for grouped native locals only, an unambiguous source type spelling.
    /// @param array_rank Declarator array rank when the source parser reported it separately from the element type.
    void add(std::string_view name, std::string_view type, std::size_t array_rank = 0U) {
        if (!name.empty() && !type.empty())
            roots_.try_emplace(std::string{normalize_name(name)}, Root{std::string{type}, array_rank});
    }

    /// Retains a verified global identity even when this function has no type descriptor for it.
    void add_global(std::string_view name, std::string_view type) {
        if (!name.empty())
            global_names_.emplace(normalize_name(name));
        add(name, type);
    }

    /// Match the actual emitted global identity, never a leaf in an unrelated namespace.
    /// The assignment scanner separately rejects local declarations that shadow a global.
    [[nodiscard]] bool is_global(std::string_view name) const {
        name = trim(name);
        const auto key = normalize_name(name);
        if (global_names_.contains(key))
            return true;
        return !source_namespace_.empty() && name == key && !key.empty() &&
               key.find("::") == std::string_view::npos &&
               global_names_.contains(source_namespace_ + "::" + std::string{key});
    }

    /// Looks up a field only along a chain of named members and indexed array/pointer expressions.
    /// @param operand Receiver expression, without the final member operator.
    /// @param member Exact source spelling of the final field.
    /// @param pointer True when the final access uses `->` rather than `.`.
    /// @return Borrowed field descriptor, or null when the owner or access form cannot be proved.
    [[nodiscard]] const core::DataTypeField* member_of(std::string_view operand, std::string_view member,
                                                       bool pointer) const {
        operand = trim(operand);
        const auto path_separator = operand.find_first_of(".[-");
        auto type = root_type(operand.substr(0U, path_separator));
        operand = path_separator == std::string_view::npos ? std::string_view{} : operand.substr(path_separator);
        for (std::size_t depth{}; type.descriptor && !operand.empty() && depth < 32U; ++depth) {
            if (operand.starts_with('[')) {
                std::size_t nesting{1U};
                std::size_t cursor{1U};
                for (; cursor < operand.size(); ++cursor) {
                    if (operand[cursor] == '[')
                        ++nesting;
                    else if (operand[cursor] == ']' && --nesting == 0U)
                        break;
                    else if (operand[cursor] == '\'' || operand[cursor] == '"')
                        return nullptr;
                }
                if (cursor == operand.size())
                    return nullptr;
                operand = trim(operand.substr(cursor + 1U));
                type = indirect(type, true);
                continue;
            }
            if (operand.starts_with("->")) {
                type = indirect(type, false);
                operand = trim(operand.substr(2U));
            } else if (operand.starts_with('.')) {
                operand = trim(operand.substr(1U));
            } else {
                return nullptr;
            }
            const auto separator = operand.find_first_of(".[-");
            const auto* selected = field(type, operand.substr(0U, separator));
            if (selected == nullptr)
                return nullptr;
            type = {resolve_alias(selected->type_id)};
            operand = separator == std::string_view::npos ? std::string_view{} : operand.substr(separator);
        }
        return operand.empty() ? field(pointer ? indirect(type, false) : type, member) : nullptr;
    }

    /// @param expression Complete candidate operand at a conversion site.
    /// @return True only for a proven integral or enumeration field; arithmetic is handled by the caller.
    [[nodiscard]] bool is_integral_member(std::string_view expression) const {
        expression = trim(expression);
        // Only balanced outer grouping is peeled; an interior cast or arithmetic expression is not a typed path.
        while (expression.size() >= 2U && expression.front() == '(' && expression.back() == ')') {
            std::size_t depth{1U};
            std::size_t cursor{1U};
            for (; cursor < expression.size(); ++cursor) {
                if (expression[cursor] == '(')
                    ++depth;
                else if (expression[cursor] == ')' && --depth == 0U)
                    break;
            }
            if (cursor + 1U != expression.size())
                break;
            expression = trim(expression.substr(1U, expression.size() - 2U));
        }
        std::size_t parentheses{};
        std::size_t brackets{};
        std::size_t separator = std::string_view::npos;
        bool pointer{};
        for (std::size_t cursor{}; cursor < expression.size(); ++cursor) {
            if (expression[cursor] == '(') ++parentheses;
            else if (expression[cursor] == ')' && parentheses != 0U) --parentheses;
            else if (expression[cursor] == '[') ++brackets;
            else if (expression[cursor] == ']' && brackets != 0U) --brackets;
            else if (parentheses == 0U && brackets == 0U && expression[cursor] == '.') {
                separator = cursor;
                pointer = false;
            } else if (parentheses == 0U && brackets == 0U && expression.substr(cursor).starts_with("->")) {
                separator = cursor++;
                pointer = true;
            }
        }
        if (separator == std::string_view::npos) {
            const auto root = root_type(expression);
            return root.pointer_depth == 0U && root.array_rank == 0U && root.descriptor &&
                   (root.descriptor->kind == core::DataTypeKind::boolean ||
                    root.descriptor->kind == core::DataTypeKind::signed_integer ||
                    root.descriptor->kind == core::DataTypeKind::unsigned_integer ||
                    root.descriptor->kind == core::DataTypeKind::enumeration ||
                    is_unknown_byte_operand(expression));
        }
        const auto name = trim(expression.substr(separator + (pointer ? 2U : 1U)));
        if (name.empty() || !std::ranges::all_of(name, [](unsigned char character) {
                return std::isalnum(character) != 0 || character == '_';
            }))
            return false;
        const auto* selected = member_of(expression.substr(0U, separator), name, pointer);
        const auto* type = selected ? resolve_alias(selected->type_id) : nullptr;
        return type && (type->kind == core::DataTypeKind::boolean || type->kind == core::DataTypeKind::signed_integer ||
                        type->kind == core::DataTypeKind::unsigned_integer ||
                        type->kind == core::DataTypeKind::enumeration);
    }

    /// Records a callable result separately from a variable root; ambiguous names carry no type evidence.
    void add_call_result(std::string_view name, std::string_view type_id) {
        if (name.empty() || type_id.empty())
            return;
        auto key = normalize_call_name(name);
        const auto [found, inserted] = call_results_.try_emplace(std::move(key), type_id);
        if (!inserted && found->second != type_id)
            found->second.clear();
    }

    /// An unknown byte scalar has an explicit representation-preserving conversion to pointer types.
    [[nodiscard]] bool is_unknown_byte_operand(std::string_view expression) const {
        expression = trim(expression);
        // A cast inserted during ABI repair can itself produce an unknown-byte wrapper. A subsequent
        // pointer conversion must invoke that wrapper's explicit operator, not reinterpret_cast the class.
        if (const auto cast = SourceTextRewriter::complete_named_cast_result_type(expression);
            !cast.empty() && is_unknown_byte_type(cast))
            return true;
        // A native LOAD through an explicit scalar pointer proves the loaded value type,
        // even when its address is an arithmetic expression rather than a variable root.
        if (expression.starts_with('*')) {
            const auto address = trim(expression.substr(1U));
            if (address.starts_with('(')) {
                const auto close = address.find(')');
                if (close != std::string_view::npos) {
                    auto type = trim(address.substr(1U, close - 1U));
                    const auto operand = trim(address.substr(close + 1U));
                    if (type.ends_with('*') && !operand.empty()) {
                        type = trim(type.substr(0U, type.size() - 1U));
                        bool complete_address = std::ranges::all_of(operand, [](unsigned char ch) {
                            return std::isalnum(ch) != 0 || ch == '_' || ch == ':';
                        });
                        if (operand.starts_with('(')) {
                            std::size_t depth{};
                            for (std::size_t i{}; i < operand.size(); ++i) {
                                if (operand[i] == '(') ++depth;
                                else if (operand[i] == ')' && --depth == 0U) {
                                    complete_address = i + 1U == operand.size();
                                    break;
                                }
                            }
                        }
                        if (complete_address && is_unknown_byte_type(type))
                            return true;
                    }
                }
            }
        }
        auto root = root_type(expression);
        if (!root.descriptor && root.pointer_depth == 0U && root.array_rank == 0U) {
            // Recognize a complete direct call expression, not a call embedded in larger arithmetic.
            expression = trim(expression);
            const auto open = expression.find('(');
            if (open != std::string_view::npos && expression.ends_with(')')) {
                const auto name = trim(expression.substr(0U, open));
                if (!name.empty() && std::ranges::all_of(name, [](unsigned char ch) {
                        return std::isalnum(ch) != 0 || ch == '_' || ch == ':';
                    })) {
                    std::size_t depth{};
                    std::size_t cursor = open;
                    for (; cursor < expression.size(); ++cursor) {
                        if (expression[cursor] == '(') ++depth;
                        else if (expression[cursor] == ')' && --depth == 0U) break;
                        else if (expression[cursor] == '"' || expression[cursor] == '\'') break;
                    }
                    if (cursor + 1U == expression.size()) {
                        if (const auto found = call_results_.find(normalize_call_name(name)); found != call_results_.end())
                            root.descriptor = resolve_alias(found->second);
                    }
                }
            }
        }
        return root.pointer_depth == 0U && root.array_rank == 0U && root.descriptor &&
               root.descriptor->kind == core::DataTypeKind::unknown && root.descriptor->size != 0U &&
               target_pointer_size_ != 0U && root.descriptor->size <= target_pointer_size_;
    }

    [[nodiscard]] bool is_pointer_cast_type(std::string_view spelling) const {
        spelling = trim(spelling);
        if (spelling.starts_with("decltype(") && spelling.ends_with(')'))
            return is_pointer(spelling.substr(9U, spelling.size() - 10U));
        if (spelling.ends_with('*') || is_pointer_alias(spelling))
            return true;
        // Abstract function-pointer declarators include the parenthesized star before the argument list.
        std::string compact;
        for (const unsigned char ch : spelling)
            if (!std::isspace(ch))
                compact += static_cast<char>(ch);
        return compact.find("(*)(") != std::string::npos;
    }

    /// @param name Exact candidate store target, already verified to be a simple declared variable.
    /// @return True for a non-array pointer type, including a pointer alias.
    [[nodiscard]] bool is_pointer(std::string_view name) const {
        name = trim(name);
        const bool address_of = name.starts_with('&');
        if (address_of)
            name = trim(name.substr(1U));
        const auto type = root_type(name);
        if (address_of && (type.descriptor || type.pointer_depth != 0U || type.array_rank != 0U))
            return true;
        if (type.array_rank == 0U && (type.pointer_depth != 0U ||
            (type.descriptor && type.descriptor->kind == core::DataTypeKind::pointer)))
            return true;
        // A pointer-valued field or the address of a typed field may be stored as an integer word.
        // Resolve the entire field path; a matching leaf name alone is not type evidence.
        const auto dot = name.rfind('.');
        const auto arrow = name.rfind("->");
        const bool through_pointer = arrow != std::string_view::npos &&
            (dot == std::string_view::npos || arrow > dot);
        const auto separator = through_pointer ? arrow : dot;
        if (separator == std::string_view::npos)
            return false;
        const auto member = trim(name.substr(separator + (through_pointer ? 2U : 1U)));
        if (member.empty() || !std::ranges::all_of(member, [](unsigned char ch) {
                return std::isalnum(ch) != 0 || ch == '_';
            }))
            return false;
        const auto* selected = member_of(name.substr(0U, separator), member, through_pointer);
        if (!selected || selected->bit_size != 0U)
            return false;
        if (address_of)
            return true;
        const auto* field_type = resolve_alias(selected->type_id);
        return field_type && field_type->kind == core::DataTypeKind::pointer;
    }

    /// A pointer-width scalar storage cell may receive an address without truncating it.
    [[nodiscard]] bool is_pointer_width_integer(std::string_view expression) const {
        const auto is_address_scalar = [&](const core::DataTypeDescriptor* type) {
            return target_pointer_size_ != 0U && type && type->size == target_pointer_size_ &&
                   (type->kind == core::DataTypeKind::signed_integer ||
                    type->kind == core::DataTypeKind::unsigned_integer ||
                    type->kind == core::DataTypeKind::unknown);
        };
        const auto root = root_type(expression);
        if (root.pointer_depth == 0U && root.array_rank == 0U && is_address_scalar(root.descriptor))
            return true;
        // A generated primitive fallback is an exact type identity, not an inferred type from
        // a variable's name. Small function-local descriptor closures need not carry this builtin.
        if (!root.descriptor && root.pointer_depth == 0U && root.array_rank == 0U &&
            target_pointer_size_ != 0U) {
            const auto* declared = find_root(expression);
            if (declared && declared->array_rank == 0U) {
                const auto width = std::to_string(target_pointer_size_);
                const auto& spelling = declared->type;
                if (spelling == "type.uint" + width || spelling == "type.int" + width ||
                    spelling == "uint" + width || spelling == "int" + width)
                    return true;
            }
        }
        // Resolve a complete member lvalue using the same bounded traversal as pointer-field repair.
        const auto dot = expression.rfind('.');
        const auto arrow = expression.rfind("->");
        const bool through_pointer = arrow != std::string_view::npos &&
            (dot == std::string_view::npos || arrow > dot);
        const auto separator = through_pointer ? arrow : dot;
        if (separator == std::string_view::npos)
            return false;
        const auto member = trim(expression.substr(separator + (through_pointer ? 2U : 1U)));
        if (member.empty() || !std::ranges::all_of(member, [](unsigned char ch) {
                return std::isalnum(ch) != 0 || ch == '_';
            }))
            return false;
        const auto* selected = member_of(expression.substr(0U, separator), member, through_pointer);
        return selected && selected->bit_size == 0U && is_address_scalar(resolve_alias(selected->type_id));
    }

    /// @param spelling Exact emitted typedef name, not a guessed type inferred from an identifier's prefix.
    /// @return True if the bounded context resolves the spelling to a pointer type.
    [[nodiscard]] bool is_pointer_alias(std::string_view spelling) const {
        const auto* type = resolve_alias(normalize_name(spelling));
        return type && type->kind == core::DataTypeKind::pointer;
    }

    /// @param spelling Complete emitted type-id used as the target of a native cast.
    /// @return True for a generated unknown-width byte wrapper whose constructor preserves the source bytes.
    [[nodiscard]] bool is_unknown_byte_type(std::string_view spelling) const {
        spelling = trim(spelling);
        while (spelling.starts_with("::"))
            spelling.remove_prefix(2U);
        if (spelling.starts_with("decltype(") && spelling.ends_with(')'))
            return is_unknown_byte_operand(spelling.substr(9U, spelling.size() - 10U));
        if (spelling.starts_with("re::unknown_bytes<") && spelling.ends_with('>'))
            return true;
        if (spelling.find_first_of("*&[]()") != std::string_view::npos)
            return false;
        if (const auto* type = resolve_alias(spelling); type != nullptr)
            return type->kind == core::DataTypeKind::unknown;
        if (find_type_ && spelling.find("::") == std::string_view::npos) {
            const auto identity = "type." + std::string{spelling};
            if (const auto* type = resolve_alias(identity); type != nullptr)
                return type->kind == core::DataTypeKind::unknown;
        }
        // Builtin unknown-width aliases are part of every generated project even when a small function closure
        // omitted their descriptors from the request-local type snapshot.
        constexpr std::string_view prefix{"undefined"};
        if (!spelling.starts_with(prefix))
            return false;
        const auto width = spelling.substr(prefix.size());
        return width.empty() || std::ranges::all_of(width, [](unsigned char character) {
            return std::isdigit(character) != 0;
        });
    }

    /// Resolves a complete native byte slice assigned to a pointer field, never to an integral field or bitfield.
    /// @param receiver Root identifier for the selected field.
    /// @param member Emitted member name used after `.` or `->`.
    /// @param through_pointer Whether member access dereferences the root.
    /// @param width Native byte width of the slice; it must equal the verified pointer width.
    /// @return A cast type naming the actual field type, or empty when the layout cannot prove the match.
    [[nodiscard]] std::string pointer_field_cast(std::string_view receiver, std::string_view member,
                                                bool through_pointer, std::size_t width) const {
        const auto* field = member_of(receiver, member, through_pointer);
        if (field == nullptr || field->bit_size != 0U)
            return {};
        const auto* type = resolve_alias(field->type_id);
        if (!type || type->kind != core::DataTypeKind::pointer)
            return {};
        // The generated declaration has the compiler's pointer width, even if an imported wrapper records a
        // different width or none. Without a target ABI, only explicitly recovered storage can prove a full slice.
        const auto pointer_width = target_pointer_size_ != 0U ? target_pointer_size_
                                 : type->size != 0U ? type->size : field->length;
        if (pointer_width == 0U || pointer_width != width)
            return {};
        return "decltype(" + std::string{receiver} + (through_pointer ? "->" : ".") + std::string{member} + ")";
    }

private:
    /// Stores one known declaration's type without querying or owning the descriptor graph.
    struct Root final {
        /// Stable ID or complete source spelling for resolving the declared type.
        std::string type;
        /// Array suffixes supplied separately by simple local declaration recovery.
        std::size_t array_rank{};
    };

    /// Tracks remaining indirection while walking a named expression path.
    struct ExpressionType final {
        /// Canonical base or wrapper type supplied by the owning type graph.
        const core::DataTypeDescriptor* descriptor{};
        /// Pointer levels parsed from source that are not already represented by the descriptor.
        std::size_t pointer_depth{};
        /// Array levels parsed from source that are not already represented by the descriptor.
        std::size_t array_rank{};
    };

    /// @param spelling Text from an emitted expression or declarator.
    /// @return The same text without surrounding whitespace.
    [[nodiscard]] static std::string_view trim(std::string_view spelling) {
        const auto first = spelling.find_first_not_of(" \t\r\n");
        return first == std::string_view::npos ? std::string_view{}
            : spelling.substr(first, spelling.find_last_not_of(" \t\r\n") - first + 1U);
    }

    /// @param name Emitted identifier or qualified path, possibly rooted with `::`.
    /// @return A key that keeps the namespace path and ignores the optional leading global qualifier.
    [[nodiscard]] static std::string_view normalize_name(std::string_view name) {
        name = trim(name);
        return name.starts_with("::") ? name.substr(2U) : name;
    }

    [[nodiscard]] static std::string normalize_call_name(std::string_view spelling) {
        std::string name{normalize_name(spelling)};
        if (name.starts_with("FUN_") && name.size() > 4U &&
            std::ranges::all_of(std::string_view{name}.substr(4U), [](unsigned char ch) {
                return std::isxdigit(ch) != 0;
            }))
            std::transform(name.begin() + 4, name.end(), name.begin() + 4, [](unsigned char ch) {
                return static_cast<char>(std::toupper(ch));
            });
        return name;
    }

    std::map<std::string, std::string, std::less<>> call_results_;

    /// @param id Identity or uniquely resolvable spelling from the bounded function context.
    /// @return Final descriptor after expanding aliases; missing and cyclic paths produce no evidence.
    [[nodiscard]] const core::DataTypeDescriptor* resolve_alias(std::string_view id) const {
        if (!find_type_)
            return nullptr;
        for (std::size_t depth{}; !id.empty() && depth < 32U; ++depth) {
            const auto* type = find_type_(id);
            if (!type || type->kind != core::DataTypeKind::typedef_type)
                return type;
            id = type->element_type;
        }
        return nullptr;
    }

    /// Resolve a short name only in the function's own emitted namespace. Local roots take
    /// precedence, and an explicitly qualified expression must never fall back to a different global.
    /// Do not guess by matching the leaf of a global in an unrelated namespace.
    [[nodiscard]] const Root* find_root(std::string_view name) const {
        name = trim(name);
        const auto key = normalize_name(name);
        if (const auto exact = roots_.find(key); exact != roots_.end())
            return &exact->second;
        if (source_namespace_.empty() || name != key || key.empty() ||
            key.find("::") != std::string_view::npos ||
            !std::ranges::all_of(key, [](unsigned char ch) { return std::isalnum(ch) || ch == '_'; }))
            return nullptr;
        const auto scoped = roots_.find(source_namespace_ + "::" + std::string{key});
        return scoped == roots_.end() ? nullptr : &scoped->second;
    }

    /// @param name Exact source root, extracted before any member or subscript.
    /// @return Proven type with separate source-level wrappers when the spelling is structural.
    [[nodiscard]] ExpressionType root_type(std::string_view name) const {
        const auto* root = find_root(name);
        if (!root)
            return {};
        auto spelling = std::string_view{root->type};
        std::size_t pointer_depth{};
        auto array_rank = root->array_rank;
        while (!(spelling = trim(spelling)).empty()) {
            if (spelling.ends_with(']')) {
                const auto opening = spelling.rfind('[');
                if (opening == std::string_view::npos ||
                    !std::ranges::all_of(spelling.substr(opening + 1U, spelling.size() - opening - 2U),
                                         [](unsigned char character) { return std::isdigit(character) != 0; }))
                    return {};
                spelling = spelling.substr(0U, opening);
                ++array_rank;
            } else if (spelling.ends_with('*')) {
                spelling.remove_suffix(1U);
                ++pointer_depth;
            } else {
                break;
            }
        }
        return {resolve_alias(spelling), pointer_depth, array_rank};
    }

    /// @param type Type of the receiver before one subscript or dereference.
    /// @param array_allowed True for a subscript; `->` cannot consume an array dimension in this narrow parser.
    /// @return Type of the selected element, or an unknown type for an invalid traversal.
    [[nodiscard]] ExpressionType indirect(ExpressionType type, bool array_allowed) const {
        if (type.array_rank != 0U) {
            if (!array_allowed)
                return {};
            --type.array_rank;
            return type;
        }
        if (type.pointer_depth != 0U) {
            --type.pointer_depth;
            return type;
        }
        if (type.descriptor && (type.descriptor->kind == core::DataTypeKind::pointer ||
                                (array_allowed && type.descriptor->kind == core::DataTypeKind::array)))
            return {resolve_alias(type.descriptor->element_type)};
        return {};
    }

    /// @param owner Type remaining after all required dereferences and subscripts.
    /// @param member Exact emitted member name, without punctuation.
    /// @return Borrowed field descriptor, or null if the receiver is not an aggregate with this field.
    [[nodiscard]] static const core::DataTypeField* field(ExpressionType owner, std::string_view member) {
        if (owner.pointer_depth != 0U || owner.array_rank != 0U || !owner.descriptor)
            return nullptr;
        const auto& fields = owner.descriptor->fields;
        member = trim(member);
        const auto found = std::ranges::find(fields, member, &core::DataTypeField::name);
        if (found != fields.end())
            return &*found;

        // Native decompilation can retain a synthetic field_0xN spelling after a project field is renamed.
        // Resolve that old spelling by layout so the renderer can emit the current field name and keep navigation
        // attached to the same descriptor identity.
        constexpr std::string_view synthetic_prefix{"field_0x"};
        if (!member.starts_with(synthetic_prefix) || member.size() == synthetic_prefix.size())
            return nullptr;
        std::uint32_t offset{};
        const auto digits = member.substr(synthetic_prefix.size());
        const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), offset, 16);
        if (error != std::errc{} || end != digits.data() + digits.size())
            return nullptr;
        const core::DataTypeField* selected{};
        for (const auto& candidate : fields) {
            if (candidate.offset != offset)
                continue;
            if (selected != nullptr)
                return nullptr;
            selected = &candidate;
        }
        return selected;
    }

    /// Borrowed identity lookup; no ownership of the project's descriptor cache.
    const std::function<const core::DataTypeDescriptor*(std::string_view)>& find_type_;
    /// Known native pointer width; zero disables unknown-extent pointer repairs.
    std::size_t target_pointer_size_{};
    /// Emitted namespace, not an archive-era or unqualified symbol name.
    std::string source_namespace_;
    /// Only names from selected parameters, locals, and resolved globals; released after this function.
    std::map<std::string, Root, std::less<>> roots_;
    std::set<std::string, std::less<>> global_names_;
};

} // namespace

/// Materializes one bounded generated C++ file from a caller-captured domain snapshot.
/// The implementation owns no project, SQLite, task queue, RPC, or filesystem lifetime.
export class SourceMaterializationService final : public core::contracts::ISourceMaterializationService {
public:
    /// Delegates function file layout to the same pure path policy used by RPC repository adapters.
    [[nodiscard]] core::Result<core::SourceMaterializationFunctionSourcePaths>
    function_source_paths(const core::FunctionSnapshot& function,
                          std::size_t project_function_count) const override {
        return recode::services::source_materialization::function_source_paths(function,
                                                                               project_function_count);
    }

    /// Rebuilds a function-only generated file from stable member blocks and selected replacements.
    [[nodiscard]] core::Result<std::string> compose_function_file_blocks(
        const core::GeneratedSourceFile& file, std::string_view existing_content,
        std::span<const core::GeneratedSourceFileMember> ordered_members,
        const std::map<std::string, std::string, std::less<>>& replacement_blocks) const override {
        constexpr std::size_t maximum_existing_bytes{64U * 1024U * 1024U};
        constexpr std::size_t maximum_composed_bytes{72U * 1024U * 1024U};
        constexpr std::size_t maximum_members{9000U};
        constexpr std::string_view marker_prefix{"// <recode-function id=\""};
        constexpr std::string_view marker_suffix{"\">"};
        constexpr std::string_view marker_end{"// </recode-function>"};
        const auto fail = [](core::DiagnosticCode code, std::string message)
            -> core::Result<std::string> {
            return std::unexpected(core::Error::make(code, std::move(message)));
        };
        if ((file.kind != core::GeneratedSourceFileKind::header &&
             file.kind != core::GeneratedSourceFileKind::implementation) ||
            file.members.empty() || file.members.size() > maximum_members ||
            ordered_members.size() != file.members.size())
            return fail(core::DiagnosticCode::invalid_argument,
                        "Function file composition requires a bounded, role-compatible member layout");
        if (existing_content.size() > maximum_existing_bytes)
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Existing function file exceeds the 64 MiB composition input budget");

        const auto expected_role = file.kind == core::GeneratedSourceFileKind::header
                                       ? core::GeneratedSourceEntityRole::declaration
                                       : core::GeneratedSourceEntityRole::definition;
        std::unordered_set<std::string_view> expected_ids;
        expected_ids.reserve(file.members.size());
        for (const auto& member : file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::function || member.entity_id.empty() ||
                member.role != expected_role || !expected_ids.emplace(member.entity_id).second)
                return fail(core::DiagnosticCode::invalid_argument,
                            "Function file composition contains an invalid or duplicate member");
        }
        std::unordered_set<std::string_view> ordered_ids;
        ordered_ids.reserve(ordered_members.size());
        for (const auto& member : ordered_members)
            if (member.entity_kind != core::GeneratedSourceEntityKind::function ||
                member.role != expected_role || !expected_ids.contains(member.entity_id) ||
                !ordered_ids.emplace(member.entity_id).second)
                return fail(core::DiagnosticCode::invalid_argument,
                            "Function file composition order does not match its member layout");

        std::map<std::string, std::string, std::less<>> blocks;
        std::size_t cursor{};
        while (cursor < existing_content.size()) {
            const auto line_end = existing_content.find('\n', cursor);
            const auto end = line_end == std::string_view::npos ? existing_content.size() : line_end;
            const auto line = existing_content.substr(cursor, end - cursor);
            const auto marker = line.find(marker_prefix);
            if (marker == std::string_view::npos) {
                cursor = line_end == std::string_view::npos ? existing_content.size() : line_end + 1U;
                continue;
            }
            const auto id_start = marker + marker_prefix.size();
            const auto id_end = line.find(marker_suffix, id_start);
            if (id_end == std::string_view::npos || id_end == id_start)
                return fail(core::DiagnosticCode::conflict,
                            "Generated function file contains a malformed function marker");
            const std::string id{line.substr(id_start, id_end - id_start)};
            const auto body_start = line_end == std::string_view::npos ? existing_content.size() : line_end + 1U;
            const auto close_start = existing_content.find(marker_end, body_start);
            if (close_start == std::string_view::npos)
                return fail(core::DiagnosticCode::conflict,
                            "Generated function file contains an unclosed function marker");
            auto body_end = close_start;
            if (body_end > body_start && existing_content[body_end - 1U] == '\n')
                --body_end;
            if (!blocks.emplace(id, std::string{existing_content.substr(body_start, body_end - body_start)}).second)
                return fail(core::DiagnosticCode::conflict,
                            "Generated function file contains duplicate function markers");
            const auto close_line_end = existing_content.find('\n', close_start);
            cursor = close_line_end == std::string_view::npos ? existing_content.size() : close_line_end + 1U;
        }
        if (blocks.empty() && !existing_content.empty())
            return fail(core::DiagnosticCode::conflict,
                        "Generated function file has content without current member markers");

        std::size_t replacement_bytes{};
        for (const auto& [identity, content] : replacement_blocks) {
            if (identity.empty() || content.empty())
                return fail(core::DiagnosticCode::invalid_argument,
                            "A generated function block must have an identity and non-empty source");
            if (content.size() > maximum_composed_bytes - replacement_bytes)
                return fail(core::DiagnosticCode::resource_unavailable,
                            "Replacement function blocks exceed the 72 MiB composition budget");
            replacement_bytes += content.size();
            if (expected_ids.contains(identity))
                blocks.insert_or_assign(identity, content);
        }

        std::size_t output_bytes{};
        for (const auto& member : ordered_members) {
            const auto block = blocks.find(member.entity_id);
            if (block == blocks.end())
                return fail(core::DiagnosticCode::conflict,
                            "Generated function file is missing a current member block");
            const auto marker_overhead = marker_prefix.size() + member.entity_id.size() + marker_suffix.size() +
                                         marker_end.size() + 3U;
            const auto trailing_newline = block->second.ends_with('\n') ? 0U : 1U;
            if (block->second.size() > maximum_composed_bytes - output_bytes ||
                maximum_composed_bytes - output_bytes - block->second.size() < marker_overhead + trailing_newline)
                return fail(core::DiagnosticCode::resource_unavailable,
                            "Composed function file exceeds the 72 MiB output budget");
            output_bytes += marker_overhead + trailing_newline + block->second.size();
        }

        std::string rendered;
        rendered.reserve(output_bytes);
        for (const auto& member : ordered_members) {
            const auto& body = blocks.find(member.entity_id)->second;
            rendered += marker_prefix;
            rendered += member.entity_id;
            rendered += marker_suffix;
            rendered.push_back('\n');
            rendered += body;
            if (!rendered.ends_with('\n'))
                rendered.push_back('\n');
            rendered += marker_end;
            rendered += "\n\n";
        }
        return rendered;
    }

    /// Extracts selected global declaration blocks and their exact generation metadata from one bounded companion.
    [[nodiscard]] core::Result<core::SourceMaterializationGlobalDefinitionFragments>
    extract_global_definition_fragments(
        const core::SourceMaterializedFile& companion, std::span<const std::string> selected_global_ids,
        const std::map<std::string, std::string, std::less<>>& namespace_fallbacks,
        const core::SourceFileIdentity& declaration_file) const override {
        constexpr std::size_t maximum_companion_bytes{144U * 1024U * 1024U};
        constexpr std::size_t maximum_selected_globals{65'536U};
        constexpr std::size_t maximum_source_map_entries{250'000U};
        constexpr std::size_t maximum_dependency_entries{500'000U};
        constexpr std::size_t maximum_included_files{65'536U};
        constexpr std::size_t maximum_include_count{16'384U};
        constexpr std::size_t maximum_include_bytes{8U * 1024U * 1024U};
        constexpr std::size_t maximum_identity_bytes{4096U};
        constexpr std::string_view marker_prefix{"// <recode-global id=\""};
        constexpr std::string_view marker_suffix{"\">"};
        constexpr std::string_view marker_end{"// </recode-global>"};
        const auto fail = [](core::DiagnosticCode code, std::string message)
            -> core::Result<core::SourceMaterializationGlobalDefinitionFragments> {
            return std::unexpected(core::Error::make(code, std::move(message)));
        };
        if (companion.file_kind != core::GeneratedSourceFileKind::implementation || companion.file_id.empty() ||
            companion.relative_path.empty() || companion.generation == 0U ||
            companion.content.size() > maximum_companion_bytes || declaration_file.id.empty() ||
            declaration_file.id.size() > maximum_identity_bytes || selected_global_ids.size() > maximum_selected_globals)
            return fail(core::DiagnosticCode::invalid_argument,
                        "Global-definition fragment capture has an invalid file or exceeds its input budget");
        std::unordered_set<std::string_view> selected_ids;
        selected_ids.reserve(selected_global_ids.size());
        for (const auto& id : selected_global_ids)
            if (id.empty() || id.size() > maximum_identity_bytes || !selected_ids.emplace(id).second)
                return fail(core::DiagnosticCode::invalid_argument,
                            "Global-definition fragment capture contains an invalid or duplicate identity");
        for (const auto& [id, name_space] : namespace_fallbacks)
            if (id.empty() || id.size() > maximum_identity_bytes || name_space.size() > 64U * 1024U)
                return fail(core::DiagnosticCode::invalid_argument,
                            "Global-definition namespace fallback contains an invalid identity or path");

        core::SourceMaterializationGlobalDefinitionFragments result;
        result.declaration_file = declaration_file;
        result.project_revision = companion.project_revision;
        result.readiness = companion.readiness == core::SourceMaterializationReadiness::current
                               ? core::SourceMaterializationReadiness::current
                               : core::SourceMaterializationReadiness::partial;
        result.dependency_coverage = companion.dependency_coverage == core::SourceDependencyCoverage::complete
                                         ? core::SourceDependencyCoverage::complete
                                         : core::SourceDependencyCoverage::partial;

        std::unordered_set<std::string_view> seen_blocks;
        std::unordered_set<std::string_view> seen_includes;
        std::vector<std::string> namespace_components;
        std::unordered_map<std::string_view, std::vector<const core::SourceMapEntry*>> mappings_by_global;
        mappings_by_global.reserve(std::min(selected_ids.size(), companion.source_map.size()));
        std::size_t indexed_mapping_count{};
        std::size_t captured_include_bytes{};
        for (const auto& mapping : companion.source_map) {
            if (mapping.entity_kind != core::SourceMaterializationEntityKind::global ||
                !selected_ids.contains(mapping.entity_id))
                continue;
            if (++indexed_mapping_count > maximum_source_map_entries)
                return fail(core::DiagnosticCode::resource_unavailable,
                            "Global-definition companion source maps exceed their entry budget");
            mappings_by_global[mapping.entity_id].push_back(std::addressof(mapping));
        }
        std::size_t cursor{};
        std::uint32_t line_number{};
        while (cursor < companion.content.size()) {
            const auto line_end = companion.content.find('\n', cursor);
            const auto line_limit = line_end == std::string::npos ? companion.content.size() : line_end;
            auto line = std::string_view{companion.content}.substr(cursor, line_limit - cursor);
            while (!line.empty() && (line.front() == ' ' || line.front() == '\t'))
                line.remove_prefix(1U);

            if (line.starts_with(marker_prefix)) {
                const auto id_start = marker_prefix.size();
                const auto id_end = line.find(marker_suffix, id_start);
                if (id_end == std::string_view::npos || id_end == id_start)
                    return fail(core::DiagnosticCode::conflict,
                                "Generated global definition contains a malformed member marker");
                const std::string_view id = line.substr(id_start, id_end - id_start);
                if (selected_ids.contains(id)) {
                    const auto body_start =
                        line_end == std::string::npos ? companion.content.size() : line_end + 1U;
                    const auto close = companion.content.find(marker_end, body_start);
                    if (close == std::string::npos)
                        return fail(core::DiagnosticCode::conflict,
                                    "Generated global definition contains an unclosed selected member marker");
                    const auto close_line_end = companion.content.find('\n', close);
                    const auto block_end = close_line_end == std::string::npos
                                               ? companion.content.size()
                                               : close_line_end + 1U;
                    if (!seen_blocks.emplace(id).second)
                        return fail(core::DiagnosticCode::conflict,
                                    "Generated global definition contains duplicate selected member markers");
                    std::string name_space;
                    for (const auto& component : namespace_components) {
                        if (!name_space.empty())
                            name_space += "::";
                        name_space += component;
                    }
                    if (name_space.empty())
                        if (const auto fallback = namespace_fallbacks.find(id);
                            fallback != namespace_fallbacks.end())
                            name_space = fallback->second;

                    core::SourceMaterializationGlobalDefinitionBlock block;
                    block.global_id.assign(id);
                    block.source.assign(companion.content, cursor, block_end - cursor);
                    block.namespace_path = std::move(name_space);
                    block.source_start_line = line_number;
                    if (const auto mappings = mappings_by_global.find(id); mappings != mappings_by_global.end()) {
                        block.source_map.reserve(mappings->second.size());
                        for (const auto* mapping : mappings->second)
                            block.source_map.push_back(*mapping);
                    }
                    result.blocks.push_back(std::move(block));
                    const auto block_line_count = static_cast<std::uint64_t>(std::ranges::count(
                        std::string_view{companion.content}.substr(cursor, block_end - cursor), '\n'));
                    if (block_line_count > std::numeric_limits<std::uint32_t>::max() - line_number)
                        return fail(core::DiagnosticCode::resource_unavailable,
                                    "Global-definition companion has too many source lines");
                    line_number += static_cast<std::uint32_t>(block_line_count);
                    cursor = block_end;
                    continue;
                }
            }

            if (line.starts_with("namespace ") && line.ends_with(" {")) {
                namespace_components.emplace_back(line.substr(10U, line.size() - 12U));
            } else if (line.starts_with("} // namespace ")) {
                const auto component = line.substr(std::string_view{"} // namespace "}.size());
                if (const auto open = std::ranges::find(namespace_components, component);
                    open != namespace_components.end())
                    namespace_components.erase(open, namespace_components.end());
            } else if (line.starts_with("#include ")) {
                if (seen_includes.emplace(line).second) {
                    if (line.empty() || line.size() > maximum_include_bytes ||
                        line.size() > maximum_include_bytes - captured_include_bytes)
                        return fail(core::DiagnosticCode::resource_unavailable,
                                    "Global-definition include directives exceed their byte budget");
                    captured_include_bytes += line.size();
                    result.include_directives.emplace_back(line);
                    if (result.include_directives.size() > maximum_include_count)
                        return fail(core::DiagnosticCode::resource_unavailable,
                                    "Global-definition include directives exceed their count budget");
                }
            }
            cursor = line_end == std::string::npos ? companion.content.size() : line_end + 1U;
            if (line_end != std::string::npos) {
                if (line_number == std::numeric_limits<std::uint32_t>::max())
                    return fail(core::DiagnosticCode::resource_unavailable,
                                "Global-definition companion has too many source lines");
                ++line_number;
            }
        }

        if (companion.dependencies.size() > maximum_dependency_entries ||
            companion.included_source_files.size() > maximum_included_files ||
            companion.global_linkages.size() > maximum_selected_globals)
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Global-definition companion metadata exceeds its entry budget");
        result.dependencies = companion.dependencies;
        result.included_source_files = companion.included_source_files;
        if (std::ranges::find(result.included_source_files, declaration_file) == result.included_source_files.end()) {
            if (result.included_source_files.size() == maximum_included_files)
                return fail(core::DiagnosticCode::resource_unavailable,
                            "Global-definition companion file dependencies exceed their entry budget");
            result.included_source_files.push_back(declaration_file);
        }
        for (const auto& linkage : companion.global_linkages)
            if (selected_ids.contains(linkage.global_id))
                result.global_linkages.push_back(linkage);
        return result;
    }

    /// Combines selected global fragments into one bounded generation with aligned includes, maps, and ABI facts.
    [[nodiscard]] core::Result<core::SourceMaterializedFile> compose_global_definition_file(
        core::SourceMaterializationGlobalDefinitionCompositionRequest request) const override {
        constexpr std::size_t maximum_global_members{65'536U};
        constexpr std::size_t maximum_output_bytes{144U * 1024U * 1024U};
        constexpr std::size_t maximum_map_entries{250'000U};
        constexpr std::size_t maximum_dependency_entries{500'000U};
        constexpr std::size_t maximum_included_files{65'536U};
        constexpr std::size_t maximum_include_count{16'384U};
        constexpr std::size_t maximum_include_bytes{8U * 1024U * 1024U};
        const auto fail = [](core::DiagnosticCode code, std::string message)
            -> core::Result<core::SourceMaterializedFile> {
            return std::unexpected(core::Error::make(code, std::move(message)));
        };
        if (request.file.kind != core::GeneratedSourceFileKind::implementation || request.file.id.empty() ||
            request.file.relative_path.empty() || request.file_generation == 0U ||
            request.file.members.empty() || request.file.members.size() > maximum_global_members ||
            request.fragments.size() > maximum_global_members)
            return fail(core::DiagnosticCode::invalid_argument,
                        "Global-definition composition requires a bounded implementation layout and generation");
        std::unordered_set<std::string_view> selected_ids;
        selected_ids.reserve(request.file.members.size());
        for (const auto& member : request.file.members)
            if (member.entity_kind != core::GeneratedSourceEntityKind::global ||
                member.role != core::GeneratedSourceEntityRole::definition || member.entity_id.empty() ||
                !selected_ids.emplace(member.entity_id).second)
                return fail(core::DiagnosticCode::invalid_argument,
                            "Global-definition layout contains an invalid or duplicate member");

        std::map<std::string, core::SourceMaterializationGlobalDefinitionBlock, std::less<>> blocks;
        std::map<std::string, core::SourceMaterializationGlobalLinkage, std::less<>> linkages;
        std::set<std::string, std::less<>> includes;
        std::set<core::SourceEntityDependency> dependency_keys;
        std::set<core::SourceFileIdentity> included_file_keys;
        core::SourceMaterializationReadiness readiness{core::SourceMaterializationReadiness::current};
        core::SourceDependencyCoverage coverage{core::SourceDependencyCoverage::complete};
        std::size_t captured_block_bytes{};
        std::size_t captured_map_entries{};
        std::size_t include_bytes{};
        for (auto& fragment : request.fragments) {
            if (fragment.project_revision != request.project_revision || fragment.declaration_file.id.empty())
                return fail(core::DiagnosticCode::conflict,
                            "Global-definition fragments do not share the requested project revision");
            if (fragment.readiness != core::SourceMaterializationReadiness::current)
                readiness = core::SourceMaterializationReadiness::partial;
            if (fragment.dependency_coverage != core::SourceDependencyCoverage::complete)
                coverage = core::SourceDependencyCoverage::partial;
            for (const auto& include : fragment.include_directives) {
                if (include.empty() || include.size() > maximum_include_bytes ||
                    include.size() > maximum_include_bytes - include_bytes)
                    return fail(core::DiagnosticCode::resource_unavailable,
                                "Global-definition include directives exceed their byte budget");
                include_bytes += include.size();
                includes.emplace(include);
                if (includes.size() > maximum_include_count)
                    return fail(core::DiagnosticCode::resource_unavailable,
                                "Global-definition include directives exceed their count budget");
            }
            for (const auto& dependency : fragment.dependencies) {
                dependency_keys.emplace(dependency);
                if (dependency_keys.size() > maximum_dependency_entries)
                    return fail(core::DiagnosticCode::resource_unavailable,
                                "Global-definition dependencies exceed their entry budget");
            }
            for (const auto& included_file : fragment.included_source_files) {
                included_file_keys.emplace(included_file);
                if (included_file_keys.size() > maximum_included_files)
                    return fail(core::DiagnosticCode::resource_unavailable,
                                "Global-definition file dependencies exceed their entry budget");
            }
            for (auto& block : fragment.blocks) {
                if (!selected_ids.contains(block.global_id))
                    continue;
                if (block.source.empty() || block.namespace_path.size() > 64U * 1024U ||
                    block.source.size() > maximum_output_bytes - captured_block_bytes ||
                    block.source_map.size() > maximum_map_entries - captured_map_entries)
                    return fail(core::DiagnosticCode::resource_unavailable,
                                "Global-definition fragments exceed their source or map budget");
                captured_block_bytes += block.source.size();
                captured_map_entries += block.source_map.size();
                if (!blocks.emplace(block.global_id, std::move(block)).second)
                    return fail(core::DiagnosticCode::conflict,
                                "A global definition was captured from more than one declaration owner");
            }
            for (const auto& linkage : fragment.global_linkages) {
                if (!selected_ids.contains(linkage.global_id))
                    continue;
                const auto [found, inserted] = linkages.emplace(linkage.global_id, linkage);
                if (!inserted && (found->second.link_name != linkage.link_name ||
                                  found->second.qualified_name != linkage.qualified_name ||
                                  found->second.diagnostic != linkage.diagnostic))
                    return fail(core::DiagnosticCode::conflict,
                                "Generated global definitions disagree about their linker identity");
            }
        }

        std::vector<core::GeneratedSourceFileMember> ordered_members = request.file.members;
        if (request.file.order_mode == core::GeneratedSourceOrderMode::automatic && ordered_members.size() > 1U)
            std::ranges::stable_sort(ordered_members, [&](const auto& left, const auto& right) {
                const auto left_name = request.symbol_names.find(left.entity_id);
                const auto right_name = request.symbol_names.find(right.entity_id);
                const auto left_key = left_name == request.symbol_names.end()
                                          ? std::string_view{left.entity_id}
                                          : std::string_view{left_name->second};
                const auto right_key = right_name == request.symbol_names.end()
                                           ? std::string_view{right.entity_id}
                                           : std::string_view{right_name->second};
                return std::tie(left_key, left.entity_id) < std::tie(right_key, right.entity_id);
            });

        core::SourceMaterializedFile output;
        output.file_id = request.file.id;
        output.source_identity = {request.file.id};
        output.relative_path = request.file.relative_path;
        output.file_kind = core::GeneratedSourceFileKind::implementation;
        output.generation = request.file_generation;
        output.project_revision = request.project_revision;
        output.readiness = readiness;
        output.dependency_coverage = coverage;
        output.content = "// Generated by ReCode C++23 source projection.\n";
        std::uint64_t output_line_count{1U};
        for (const auto& include : includes) {
            if (include.size() > maximum_output_bytes - output.content.size())
                return fail(core::DiagnosticCode::resource_unavailable,
                            "Global-definition output exceeds its byte budget");
            output.content += include;
            output.content.push_back('\n');
            output_line_count += static_cast<std::uint64_t>(std::ranges::count(include, '\n')) + 1U;
        }
        if (!includes.empty()) {
            output.content.push_back('\n');
            ++output_line_count;
        }

        for (const auto& member : ordered_members) {
            const auto block = blocks.find(member.entity_id);
            if (block == blocks.end())
                return fail(core::DiagnosticCode::conflict,
                            "Generated global-definition file is missing a selected member");
            const auto open_namespace = TypeRendering::open_source_namespace(block->second.namespace_path);
            const auto close_namespace = TypeRendering::close_source_namespace(block->second.namespace_path);
            const auto block_line = output_line_count +
                                    static_cast<std::uint64_t>(std::ranges::count(open_namespace, '\n'));
            if (open_namespace.size() > maximum_output_bytes - output.content.size() ||
                block->second.source.size() > maximum_output_bytes - output.content.size() - open_namespace.size() ||
                close_namespace.size() >
                    maximum_output_bytes - output.content.size() - open_namespace.size() - block->second.source.size())
                return fail(core::DiagnosticCode::resource_unavailable,
                            "Global-definition output exceeds its byte budget");
            output.content += open_namespace;
            output.content += block->second.source;
            output.content += close_namespace;
            output_line_count += static_cast<std::uint64_t>(std::ranges::count(open_namespace, '\n')) +
                                 static_cast<std::uint64_t>(std::ranges::count(block->second.source, '\n')) +
                                 static_cast<std::uint64_t>(std::ranges::count(close_namespace, '\n'));
            const auto delta = static_cast<std::int64_t>(block_line) -
                               static_cast<std::int64_t>(block->second.source_start_line);
            for (auto mapping : block->second.source_map) {
                mapping.file_id = request.file.id;
                mapping.relative_path = request.file.relative_path;
                mapping.file_generation = request.file_generation;
                const auto shift = [delta](std::uint32_t line) {
                    const auto shifted = static_cast<std::int64_t>(line) + delta;
                    return static_cast<std::uint32_t>(std::clamp<std::int64_t>(
                        shifted, 0, std::numeric_limits<std::uint32_t>::max()));
                };
                mapping.start_line = shift(mapping.start_line);
                mapping.end_line = shift(mapping.end_line);
                output.source_map.push_back(std::move(mapping));
            }
        }
        if (output.source_map.size() > maximum_map_entries ||
            dependency_keys.size() > maximum_dependency_entries ||
            included_file_keys.size() > maximum_included_files)
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Global-definition output metadata exceeds its entry budget");
        output.dependencies.assign(dependency_keys.begin(), dependency_keys.end());
        output.included_source_files.assign(included_file_keys.begin(), included_file_keys.end());
        output.global_linkages.reserve(linkages.size());
        for (auto& [id, linkage] : linkages) {
            static_cast<void>(id);
            output.global_linkages.push_back(std::move(linkage));
        }
        output.content_digest = "sha256:" + core::sha256_digest_hex(output.content);
        return output;
    }

    /// Uses a runtime-owned provider to complete one bounded file input before calling the pure renderer.
    [[nodiscard]] core::Result<core::SourceMaterializationOutput>
    materialize(core::SourceMaterializationInput& input,
                const core::contracts::ISourceMaterializationInputProvider& provider,
                std::stop_token stop) const override {
        if (stop.stop_requested())
            return cancelled();
        if (const auto populated = provider.populate(input, stop); !populated)
            return std::unexpected(populated.error());
        if (stop.stop_requested())
            return cancelled();
        return materialize(static_cast<const core::SourceMaterializationInput&>(input), stop);
    }

    /// Reads one ordinal page through the runtime adapter after enforcing the service-level page budget.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapPage>>
    source_map_page(const core::contracts::ISourceMaterializationRuntimeAccess& runtime,
                    const core::SourceFileIdentity& identity,
                    std::span<const core::SourceMaterializationSourceMapEntity> entity_filter,
                    std::optional<std::uint64_t> after_ordinal, std::size_t limit) const override {
        if (identity.id.empty() || limit == 0U ||
            limit > core::contracts::maximum_source_materialization_map_page_size ||
            entity_filter.size() > core::contracts::maximum_source_materialization_map_filter_size)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map page identity or limit is invalid", {}});
        if (std::ranges::any_of(entity_filter, [](const auto& entity) {
                return (entity.entity_id.empty() && entity.owner_id.empty()) || entity.entity_id.size() > 4096U ||
                       entity.owner_id.size() > 4096U ||
                       static_cast<std::uint8_t>(entity.entity_kind) >
                           static_cast<std::uint8_t>(core::SourceMaterializationEntityKind::name_space);
            }))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map entity filter contains an invalid identity", {}});
        return runtime.source_file_source_map_page(identity, entity_filter, after_ordinal, limit);
    }

    /// Reads and validates one indexed page from the selected function artifact map.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationFunctionMapPage>>
    source_function_map_page(const core::contracts::ISourceMaterializationRuntimeAccess& runtime,
                             std::string_view function_identity,
                             core::SourceMaterializationFunctionMapKind map_kind,
                             std::optional<std::uint64_t> after_ordinal, std::size_t limit) const override {
        if (function_identity.empty() || function_identity.size() > 512U || limit == 0U ||
            limit > core::contracts::maximum_source_materialization_map_page_size ||
            static_cast<std::uint8_t>(map_kind) >
                static_cast<std::uint8_t>(core::SourceMaterializationFunctionMapKind::high_pcode) ||
            (after_ordinal && *after_ordinal >= core::contracts::maximum_source_materialization_owner_map_entries))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function source-map page identity or limit is invalid", {}});
        const auto page = runtime.source_function_map_page(function_identity, map_kind, after_ordinal, limit);
        if (!page || !page->has_value())
            return page;
        const auto& value = **page;
        if (value.function_identity != function_identity || value.map_kind != map_kind ||
            value.input_fingerprint.empty() ||
            value.entries_json.size() > limit ||
            value.total_entries > core::contracts::maximum_source_materialization_owner_map_entries ||
            (value.next_cursor &&
             (value.entries_json.size() != limit || *value.next_cursor >= value.total_entries ||
              (after_ordinal && *value.next_cursor <= *after_ordinal))) ||
            (!value.entries_json.empty() && after_ordinal && value.total_entries <= *after_ordinal))
            return std::unexpected(core::Error{core::DiagnosticCode::projection_failure,
                                               "Runtime returned an inconsistent function source-map page", {}});
        return page;
    }

    /// Collects one owner's persisted ranges from indexed pages under one stable generated-file generation.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapOwnerEntries>>
    source_map_entries_for_owner(const core::contracts::ISourceMaterializationRuntimeAccess& runtime,
                                 const core::SourceFileIdentity& identity,
                                 core::SourceMaterializationEntityKind entity_kind,
                                 std::string_view owner_id, std::size_t maximum_entries) const override {
        if (identity.id.empty() || identity.id.size() > 4096U || owner_id.empty() || owner_id.size() > 4096U ||
            maximum_entries == 0U ||
            maximum_entries > core::contracts::maximum_source_materialization_owner_map_entries ||
            static_cast<std::uint8_t>(entity_kind) >
                static_cast<std::uint8_t>(core::SourceMaterializationEntityKind::name_space))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map owner selection identity or limit is invalid", {}});

        const std::array filter{core::SourceMaterializationSourceMapEntity{
            .entity_kind = entity_kind,
            .owner_id = std::string{owner_id},
        }};
        core::SourceMaterializationSourceMapOwnerEntries selection;
        std::optional<std::uint64_t> after_ordinal;
        bool first_page = true;
        do {
            const auto page = source_map_page(runtime, identity, filter, after_ordinal,
                                              core::contracts::maximum_source_materialization_map_page_size);
            if (!page)
                return std::unexpected(page.error());
            if (!page->has_value()) {
                if (first_page)
                    return std::optional<core::SourceMaterializationSourceMapOwnerEntries>{};
                return std::unexpected(core::Error{core::DiagnosticCode::projection_failure,
                                                   "Source-map generation disappeared during owner paging", {}});
            }

            auto& page_value = **page;
            if (page_value.relative_path.empty() || page_value.file_generation == 0U ||
                page_value.entries.size() > core::contracts::maximum_source_materialization_map_page_size)
                return std::unexpected(core::Error{core::DiagnosticCode::projection_failure,
                                                   "Source-map owner page metadata is invalid", {}});
            if (first_page) {
                selection.snapshot.relative_path = page_value.relative_path;
                selection.snapshot.file_generation = page_value.file_generation;
                selection.snapshot.project_revision = page_value.project_revision;
                selection.snapshot.content_digest = page_value.content_digest;
                selection.total_file_entries = page_value.total_entries;
                first_page = false;
            } else if (page_value.relative_path != selection.snapshot.relative_path ||
                       page_value.file_generation != selection.snapshot.file_generation ||
                       page_value.project_revision != selection.snapshot.project_revision ||
                       page_value.content_digest != selection.snapshot.content_digest ||
                       page_value.total_entries != selection.total_file_entries) {
                return std::unexpected(core::Error{core::DiagnosticCode::conflict,
                                                   "Source-map owner pages crossed generated-file generations", {}});
            }
            if (page_value.entries.size() > maximum_entries - selection.snapshot.entries.size())
                return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                                   "Source-map owner selection exceeds its bounded entry limit", {}});
            if (std::ranges::any_of(page_value.entries, [&](const auto& entry) {
                    return entry.entity_kind != entity_kind || entry.owner_id != owner_id ||
                           entry.file_generation != selection.snapshot.file_generation;
                }))
                return std::unexpected(core::Error{core::DiagnosticCode::projection_failure,
                                                   "Source-map owner page returned an entry outside its filter", {}});
            const auto next_cursor = page_value.next_cursor;
            if (next_cursor &&
                (page_value.entries.empty() || (after_ordinal && *next_cursor <= *after_ordinal)))
                return std::unexpected(core::Error{core::DiagnosticCode::projection_failure,
                                                   "Source-map owner page cursor failed to advance", {}});
            selection.snapshot.entries.insert(selection.snapshot.entries.end(),
                                               std::make_move_iterator(page_value.entries.begin()),
                                               std::make_move_iterator(page_value.entries.end()));
            ++selection.page_count;
            after_ordinal = next_cursor;
        } while (after_ordinal.has_value());

        return std::optional<core::SourceMaterializationSourceMapOwnerEntries>{std::move(selection)};
    }

    /// Selects a persisted cursor range from the runtime's bounded indexed candidate set.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationSourceMapCursor>>
    source_map_cursor(const core::contracts::ISourceMaterializationRuntimeAccess& runtime,
                      const core::SourceFileIdentity& identity, std::uint32_t line,
                      std::uint32_t column) const override {
        if (identity.id.empty())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map cursor requires a generated-file identity", {}});
        const auto candidates = runtime.source_file_source_map_candidates(identity, line, column);
        if (!candidates)
            return std::unexpected(candidates.error());
        if (!candidates->has_value())
            return std::optional<core::SourceMaterializationSourceMapCursor>{};
        const auto& snapshot = **candidates;
        const auto selected = SourceMapBuilder::resolve_source_cursor(snapshot.entries, line, column);
        if (!selected)
            return std::unexpected(selected.error());
        core::SourceMaterializationSourceMapCursor result{snapshot.relative_path, snapshot.file_generation,
                                                          snapshot.project_revision, snapshot.content_digest,
                                                          std::nullopt};
        if (selected->has_value())
            result.entry = snapshot.entries[**selected];
        return std::optional<core::SourceMaterializationSourceMapCursor>{std::move(result)};
    }

    /// Resolves line owners from published body ranges, without scanning or parsing generated source text.
    [[nodiscard]] core::Result<std::optional<std::vector<std::string>>>
    source_map_function_owners_for_lines(const core::contracts::ISourceMaterializationRuntimeAccess& runtime,
                                         const core::SourceFileIdentity& identity,
                                         std::span<const std::uint32_t> lines,
                                         std::size_t maximum_owners) const override {
        constexpr auto maximum_lines = core::contracts::maximum_source_materialization_mapping_line_filter_size;
        constexpr auto maximum_candidates =
            core::contracts::maximum_source_materialization_line_function_candidates;
        if (identity.id.empty() || identity.id.size() > 4096U || lines.empty() || lines.size() > maximum_lines ||
            maximum_owners == 0U || maximum_owners > maximum_lines)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-map line-owner selection exceeds its bounded input"));
        std::vector<std::uint32_t> ordered_lines{lines.begin(), lines.end()};
        std::ranges::sort(ordered_lines);
        if (std::ranges::adjacent_find(ordered_lines) != ordered_lines.end())
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Source-map line-owner selection requires unique lines"));

        const auto candidates = runtime.source_file_source_map_entries_for_lines(identity, ordered_lines,
                                                                                   maximum_candidates);
        if (!candidates)
            return std::unexpected(candidates.error());
        if (!candidates->has_value())
            return std::optional<std::vector<std::string>>{};
        const auto& snapshot = **candidates;
        if (snapshot.relative_path.empty() || snapshot.file_generation == 0U ||
            snapshot.entries.size() > maximum_candidates)
            return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                     "Source-map line-owner result metadata is invalid"));

        std::set<std::string, std::less<>> function_ids;
        for (const auto& entry : snapshot.entries) {
            if (entry.entity_kind != core::SourceMaterializationEntityKind::function || entry.entity_id.empty() ||
                entry.entity_id.size() > 4096U || entry.file_generation != snapshot.file_generation ||
                entry.end_line < entry.start_line)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map line-owner result contains an invalid range"));
            const auto first_line = std::ranges::lower_bound(ordered_lines, entry.start_line);
            const bool intersects = first_line != ordered_lines.end() && *first_line < entry.end_line;
            if (!intersects)
                return std::unexpected(core::Error::make(core::DiagnosticCode::projection_failure,
                                                         "Source-map line-owner provider returned an unrelated range"));
            if (entry.role != core::SourceMaterializationRangeRole::definition)
                continue;
            function_ids.insert(entry.entity_id);
            if (function_ids.size() > maximum_owners)
                return std::unexpected(core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                         "Selected source lines exceed the function-owner limit"));
        }
        return std::optional<std::vector<std::string>>{
            std::vector<std::string>{function_ids.begin(), function_ids.end()}};
    }

    /// Applies the editor-selection policy without depending on JSON or an RPC transport.
    [[nodiscard]] core::Result<core::SourceMaterializationRangeSelection>
    select_source_map_ranges(std::span<const core::SourceMaterializationRangeCandidate> candidates,
                             core::SourceMaterializationSelectionRange selection,
                             std::size_t maximum_results) const override {
        const auto ordered = [](core::SourceMaterializationSelectionRange range) {
            return std::tie(range.start_line, range.start_column) <=
                   std::tie(range.end_line, range.end_column);
        };
        if (!ordered(selection) || candidates.size() > core::contracts::maximum_source_materialization_selection_candidates ||
            maximum_results == 0U ||
            maximum_results > core::contracts::maximum_source_materialization_selection_results)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map selection range or budget is invalid", {}});

        const auto contains = [](core::SourceMaterializationSelectionRange outer,
                                 core::SourceMaterializationSelectionRange inner) {
            return std::tie(outer.start_line, outer.start_column) <=
                       std::tie(inner.start_line, inner.start_column) &&
                   std::tie(outer.end_line, outer.end_column) >=
                       std::tie(inner.end_line, inner.end_column);
        };
        const auto specificity = [&](std::size_t index) {
            const auto& candidate = candidates[index];
            const auto line_span = static_cast<std::uint64_t>(candidate.range.end_line) -
                                   candidate.range.start_line;
            const auto character_span = line_span == 0U
                                            ? static_cast<std::uint64_t>(candidate.range.end_column) -
                                                  candidate.range.start_column
                                            : std::numeric_limits<std::uint64_t>::max();
            return std::tuple{line_span, character_span, candidate.selectable ? 0U : 1U, index};
        };
        const auto better = [&](std::size_t left, std::size_t right) {
            return specificity(left) < specificity(right);
        };
        // Keep only the best bounded result set while visiting candidates; even a 250,000-range function map uses
        // O(maximum_results) retained indexes rather than allocating and sorting an equally large side vector.
        std::priority_queue<std::size_t, std::vector<std::size_t>, decltype(better)> best{better};
        std::size_t matching_count{};
        for (std::size_t index{}; index < candidates.size(); ++index) {
            const auto& candidate = candidates[index];
            if (!ordered(candidate.range) || !contains(candidate.range, selection))
                continue;
            ++matching_count;
            if (best.size() < maximum_results) {
                best.push(index);
            } else if (specificity(index) < specificity(best.top())) {
                best.pop();
                best.push(index);
            }
        }
        core::SourceMaterializationRangeSelection result;
        result.matching_count = matching_count;
        result.truncated = matching_count > maximum_results;
        result.candidate_indexes.reserve(best.size());
        while (!best.empty()) {
            result.candidate_indexes.push_back(best.top());
            best.pop();
        }
        std::ranges::sort(result.candidate_indexes,
                          [&](std::size_t left, std::size_t right) { return specificity(left) < specificity(right); });
        return result;
    }

    /// Selects complete map records intersecting requested lines while retaining only the bounded output indexes.
    [[nodiscard]] core::Result<core::SourceMaterializationRangeSelection>
    select_source_map_lines(std::span<const core::SourceMaterializationRangeCandidate> candidates,
                            std::span<const std::uint32_t> lines,
                            std::size_t maximum_results) const override {
        if (candidates.size() > core::contracts::maximum_source_materialization_selection_candidates ||
            lines.empty() || lines.size() > core::contracts::maximum_source_materialization_mapping_line_filter_size ||
            maximum_results == 0U || maximum_results > core::contracts::maximum_source_materialization_owner_map_entries)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map line selection or budget is invalid", {}});
        std::vector<std::uint32_t> ordered_lines{lines.begin(), lines.end()};
        std::ranges::sort(ordered_lines);
        if (std::ranges::adjacent_find(ordered_lines) != ordered_lines.end())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Source-map line selection contains duplicate lines", {}});
        core::SourceMaterializationRangeSelection result;
        result.candidate_indexes.reserve(std::min(candidates.size(), maximum_results));
        for (std::size_t index{}; index < candidates.size(); ++index) {
            const auto& range = candidates[index].range;
            if (std::tie(range.end_line, range.end_column) < std::tie(range.start_line, range.start_column))
                continue;
            const auto line = std::ranges::lower_bound(ordered_lines, range.start_line);
            if (line == ordered_lines.end() || *line > range.end_line)
                continue;
            ++result.matching_count;
            if (result.candidate_indexes.size() < maximum_results)
                result.candidate_indexes.push_back(index);
            else
                result.truncated = true;
        }
        return result;
    }

    /// Selects semantic and direct-file seeds for a data-type source change without admitting queue work.
    [[nodiscard]] core::Result<core::SourceMaterializationRefreshPlan>
    plan_data_type_refresh(const core::contracts::ISourceMaterializationRuntimeAccess& runtime,
                           std::string_view type_id) const override {
        if (type_id.empty() || type_id.size() > 4096U)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Data-type source refresh identity is invalid", {}});
        const auto context = runtime.source_data_type_refresh_context(type_id);
        if (!context)
            return std::unexpected(context.error());
        core::SourceMaterializationRefreshPlan plan;
        // Keep the stable dependency seed even after deletion; the persisted dependency index still needs to find
        // old users, and the file-owner index can retain the prior header until its refresh is published.
        plan.dependency_seeds.push_back(
            {core::SourceDependencyEntityKind::data_type, std::string{type_id}, {}});
        if (context->generated_header_owner)
            plan.physical_file_seeds.push_back(*context->generated_header_owner);
        plan.coverage = context->dependency_coverage;
        return plan;
    }

    /// Preserves one explicitly selected function as bounded direct work; queue execution stays runtime-owned.
    [[nodiscard]] core::Result<core::SourceMaterializationRefreshPlan>
    plan_function_refresh(const core::SourceMaterializationFunctionRefreshRequest& request) const override {
        constexpr std::size_t maximum_function_identity_bytes{512U};
        if (request.function_id.empty() || request.function_id.size() > maximum_function_identity_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function source refresh identity is invalid", {}});
        core::SourceMaterializationRefreshPlan plan;
        plan.function_seeds.push_back(request.function_id);
        plan.coverage = core::SourceDependencyCoverage::complete;
        return plan;
    }

    /// Selects both identities that may occur in reverse references and the current declaration owner.
    [[nodiscard]] core::Result<core::SourceMaterializationRefreshPlan>
    plan_global_symbol_refresh(const core::SourceMaterializationGlobalRefreshRequest& request) const override {
        constexpr std::size_t maximum_identity_bytes{512U};
        if (request.requested_global_id.empty() || request.requested_global_id.size() > maximum_identity_bytes ||
            request.canonical_global_id.size() > maximum_identity_bytes ||
            (request.declaration_file && request.declaration_file->id.size() > 4096U))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Global source refresh identities are invalid", {}});
        core::SourceMaterializationRefreshPlan plan;
        plan.dependency_seeds.push_back({core::SourceDependencyEntityKind::global_symbol,
                                         request.requested_global_id, {}});
        if (!request.canonical_global_id.empty() && request.canonical_global_id != request.requested_global_id)
            plan.dependency_seeds.push_back({core::SourceDependencyEntityKind::global_symbol,
                                             request.canonical_global_id, {}});
        if (request.declaration_file && !request.declaration_file->id.empty())
            plan.physical_file_seeds.push_back(*request.declaration_file);
        plan.coverage = request.dependency_coverage;
        return plan;
    }

    /// Plans one namespace rename and its stable subtree dependencies from a pinned runtime query snapshot.
    [[nodiscard]] core::Result<core::SourceMaterializationNamespaceRenameRefreshPlan>
    plan_namespace_rename_refresh(
        const core::contracts::ISourceMaterializationRuntimeAccess& runtime,
        const core::SourceMaterializationNamespaceRenameRequest& request) const override {
        constexpr std::size_t maximum_namespace_identity_bytes{256U};
        constexpr std::size_t maximum_namespace_path_bytes{4096U};
        constexpr std::size_t maximum_namespace_name_bytes{4096U};
        constexpr std::size_t maximum_namespace_count{4096U};
        telemetry::Span span{"source.service.namespace_refresh_plan", telemetry::current_operation_id(),
                             telemetry::SpanKind::internal, "source"};
        span.attribute("recode.source.namespace.id_bytes",
                       static_cast<std::int64_t>(request.namespace_id.value().size()));
        if (request.namespace_id.empty() || request.namespace_id.value().size() > maximum_namespace_identity_bytes ||
            request.current_path.empty() || request.current_path.size() > maximum_namespace_path_bytes ||
            request.requested_name.empty() || request.requested_name.size() > maximum_namespace_name_bytes ||
            (request.selected_header && (request.selected_header->id.empty() ||
                                         request.selected_header->id.size() > 4096U))) {
            const auto error = core::Error::make(core::DiagnosticCode::invalid_argument,
                                                  "Namespace refresh request exceeds its identity or size bounds");
            span.fail(error, "invalid_request");
            return std::unexpected(error);
        }
        auto rename = plan_namespace_rename(request.current_path, request.requested_name);
        if (!rename) {
            span.fail(rename.error(), "rename_spelling_invalid");
            return std::unexpected(rename.error());
        }
        if (rename->unchanged) {
            core::SourceMaterializationNamespaceRenameRefreshPlan plan;
            plan.namespace_id = request.namespace_id;
            plan.rename = std::move(*rename);
            span.result("unchanged");
            return plan;
        }
        const auto context = runtime.source_namespace_refresh_context(request.namespace_id, request.current_path,
                                                                       maximum_namespace_count);
        if (!context) {
            span.fail(context.error(), "runtime_context_failed");
            return std::unexpected(context.error());
        }
        if (!context->namespace_exists || context->current_path != request.current_path) {
            const auto error = core::Error::make(core::DiagnosticCode::conflict,
                                                  "Namespace identity or current path changed before refresh planning");
            span.fail(error, "namespace_changed");
            return std::unexpected(error);
        }
        if (context->affected_namespace_ids.empty() ||
            context->affected_namespace_ids.size() > maximum_namespace_count) {
            const auto error = core::Error::make(core::DiagnosticCode::resource_unavailable,
                                                  "Namespace refresh subtree is empty or exceeds the result bound");
            span.fail(error, "namespace_subtree_out_of_bounds");
            return std::unexpected(error);
        }
        core::SourceMaterializationNamespaceRenameRefreshPlan plan;
        plan.namespace_id = request.namespace_id;
        plan.rename = std::move(*rename);
        plan.project_revision = context->project_revision;
        plan.refresh.coverage = context->dependency_coverage;
        std::unordered_set<std::string> unique_ids;
        unique_ids.reserve(context->affected_namespace_ids.size());
        bool contains_requested_identity{};
        for (const auto& affected_id : context->affected_namespace_ids) {
            if (affected_id.empty() || affected_id.value().size() > maximum_namespace_identity_bytes ||
                !unique_ids.emplace(affected_id.value()).second) {
                const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                      "Namespace subtree contains an invalid or duplicate identity");
                span.fail(error, "invalid_namespace_subtree");
                return std::unexpected(error);
            }
            contains_requested_identity = contains_requested_identity || affected_id == request.namespace_id;
            plan.refresh.dependency_seeds.push_back(
                {core::SourceDependencyEntityKind::namespace_id, affected_id.value(), {}});
        }
        if (!contains_requested_identity) {
            const auto error = core::Error::make(core::DiagnosticCode::event_corrupt,
                                                  "Namespace subtree omits the requested stable identity");
            span.fail(error, "namespace_identity_missing_from_subtree");
            return std::unexpected(error);
        }
        if (request.selected_header)
            plan.refresh.physical_file_seeds.push_back(*request.selected_header);
        span.attribute("recode.source.namespace.refresh_seed_count",
                       static_cast<std::int64_t>(plan.refresh.dependency_seeds.size()));
        span.attribute("recode.source.namespace.project_revision",
                       static_cast<std::int64_t>(plan.project_revision));
        span.result(plan.rename.unchanged ? "unchanged" : "planned");
        return plan;
    }

    /// Applies the pointer-to-structure method-selection rule to one bounded candidate snapshot.
    [[nodiscard]] core::Result<std::vector<std::size_t>>
    select_structure_method_candidates(
        const core::SourceMaterializationStructureMethodSelectionRequest& request) const override {
        return StructureMethodPlanner::select_candidates(request);
    }

    /// Creates the stable declaration and definition roles consumed by the runtime ownership query.
    [[nodiscard]] core::Result<std::vector<core::GeneratedSourceFileMember>>
    structure_method_members(
        const core::SourceMaterializationStructureMethodMemberRequest& request) const override {
        return StructureMethodPlanner::select_members(request);
    }

    /// Chooses the grouped header and implementation paths from the shared source-layout policy.
    [[nodiscard]] core::Result<core::SourceMaterializationStructureMethodFilePaths>
    structure_method_file_paths(const core::DataTypeDescriptor& type,
                                std::optional<std::string_view> validated_header_path) const override {
        return StructureMethodPlanner::file_paths(type, validated_header_path);
    }

    /// Plans source-file ownership moves from bounded runtime snapshots without performing project I/O.
    [[nodiscard]] core::Result<core::SourceMaterializationStructureMethodFilePlan>
    plan_structure_method_files(
        const core::SourceMaterializationStructureMethodFilePlanRequest& request) const override {
        return StructureMethodPlanner::plan_files(request);
    }

    /// Parses one bounded generated definition and delegates project type identity checks to the runtime snapshot.
    [[nodiscard]] core::Result<std::optional<core::SourceMaterializationFunctionSignatureRecovery>>
    recover_function_signature(
        const core::SourceMaterializationFunctionSignatureRecoveryRequest& request) const override {
        return FunctionSignatureRecovery::recover(request);
    }

    /// Applies source declaration ownership and duplicate-address selection over bounded global snapshots.
    [[nodiscard]] core::Result<core::SourceMaterializationGlobalSymbolMerge>
    merge_global_symbols(core::SourceMaterializationGlobalSymbolMergeRequest request) const override {
        return GlobalSymbolMerger::merge(std::move(request));
    }

    [[nodiscard]] core::Result<core::SourceMaterializationGlobalSymbolIdentityResolution>
    resolve_global_symbol_identities(
        const core::SourceMaterializationGlobalSymbolIdentityResolutionRequest& request) const override {
        return GlobalSymbolResolver::resolve(request);
    }

    /// Selects the current project declaration for one cached or synthetic global identity.
    [[nodiscard]] core::Result<std::string> resolve_global_symbol_identity(
        const core::SourceMaterializationGlobalCanonicalIdentityRequest& request) const override {
        constexpr std::size_t maximum_identity_bytes{4096U};
        const auto fallback = [&] {
            return request.known_canonical_id.empty() ? std::string{request.requested_id}
                                                      : std::string{request.known_canonical_id};
        };
        if (request.requested_id.empty() || request.requested_id.size() > maximum_identity_bytes ||
            request.known_canonical_id.size() > maximum_identity_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Global canonical-identity input is invalid", {}});
        if (!request.lookup_by_identity || !request.lookup_at_address || !request.has_declaration_owner)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Global canonical-identity providers are incomplete", {}});
        const bool has_exact_artifact_fact =
            request.artifact_symbol && request.artifact_symbol->id == request.requested_id;

        if (!request.known_canonical_id.empty() && request.known_canonical_id != request.requested_id) {
            const auto known = request.lookup_by_identity(request.known_canonical_id);
            if (!known)
                return std::unexpected(known.error());
            if (known->has_value() && ((**known).kind == core::SymbolKind::data ||
                                       (**known).kind == core::SymbolKind::label))
                return std::string{request.known_canonical_id};
        }

        std::optional<core::Address> address;
        if (has_exact_artifact_fact && !request.artifact_symbol->space.empty() &&
            !request.artifact_symbol->name.empty()) {
            address = core::Address{core::AddressSpaceId{request.artifact_symbol->space},
                                    request.artifact_symbol->address};
        } else {
            constexpr std::string_view identity_prefix{"global."};
            const auto address_marker = request.requested_id.rfind(".0x");
            if (request.requested_id.starts_with(identity_prefix) && address_marker != std::string_view::npos &&
                address_marker > identity_prefix.size() && address_marker + 3U < request.requested_id.size()) {
                const auto address_space =
                    request.requested_id.substr(identity_prefix.size(), address_marker - identity_prefix.size());
                const auto hexadecimal = request.requested_id.substr(address_marker + 3U);
                std::uint64_t offset{};
                const auto [end, error] =
                    std::from_chars(hexadecimal.data(), hexadecimal.data() + hexadecimal.size(), offset, 16);
                if (!address_space.empty() && error == std::errc{} &&
                    end == hexadecimal.data() + hexadecimal.size())
                    address = core::Address{core::AddressSpaceId{std::string{address_space}}, offset};
            }
        }
        if (!address)
            return fallback();

        const core::AddressRange exact_range{*address, *address};
        std::optional<core::Symbol> selected;
        for (const auto kind : {core::SymbolKind::data, core::SymbolKind::label}) {
            const auto candidates = request.lookup_at_address(kind, exact_range);
            if (!candidates)
                return std::unexpected(candidates.error());
            for (const auto& candidate : *candidates) {
                if (candidate.kind != kind || !candidate.address || *candidate.address != *address ||
                    candidate.id.value() == request.requested_id ||
                    (has_exact_artifact_fact &&
                     (candidate.name != request.artifact_symbol->name ||
                      candidate.namespace_name != request.artifact_symbol->namespace_name)))
                    continue;
                const auto outranks_selected = [&] {
                    if (!selected)
                        return true;
                    const auto candidate_rank =
                        std::tuple{candidate.data_type.has_value(), candidate.primary, candidate.source_priority};
                    const auto selected_rank =
                        std::tuple{selected->data_type.has_value(), selected->primary, selected->source_priority};
                    return candidate_rank > selected_rank ||
                           (candidate_rank == selected_rank && candidate.id.value() < selected->id.value());
                };
                if (outranks_selected())
                    selected = candidate;
            }
        }
        if (!selected)
            return fallback();
        const auto has_owner = request.has_declaration_owner(selected->id.value());
        if (!has_owner)
            return std::unexpected(has_owner.error());
        return *has_owner ? selected->id.value() : fallback();
    }

    [[nodiscard]] core::Result<void>
    apply_global_symbol_overlay(const core::SourceMaterializationGlobalSymbolOverlayRequest& request) const override {
        return GlobalSymbolPolicy::apply_overlay(request);
    }

    [[nodiscard]] core::Result<core::SourceMaterializationGlobalShardOwnership>
    normalize_global_shard_ownership(core::SourceMaterializationGlobalShardOwnershipRequest request) const override {
        return GlobalShardOwnershipPlanner::normalize(std::move(request));
    }

    [[nodiscard]] std::optional<std::size_t>
    global_shard_index_from_path(std::string_view path, std::string_view project_root) const override {
        return GlobalShardPlanner::shard_index_from_path(path, project_root);
    }

    /// Assigns previously unowned canonical globals to append-only source header shards.
    [[nodiscard]] core::Result<core::SourceMaterializationGlobalShardPlan>
    plan_global_source_shards(core::SourceMaterializationGlobalShardPlanRequest request) const override {
        return GlobalShardPlanner::plan(std::move(request));
    }

    /// Applies ordered source edits under explicit byte, operation-count, and estimated-work limits.
    [[nodiscard]] core::Result<core::SourceMaterializationFunctionTextRewrite>
    rewrite_function_source(core::SourceMaterializationFunctionTextRewriteRequest request) const override {
        constexpr std::size_t mib = 1024U * 1024U;
        constexpr std::size_t maximum_source_bytes = 64U * mib;
        constexpr std::size_t maximum_output_bytes = 72U * mib;
        constexpr std::size_t maximum_edits = 32768U;
        constexpr std::size_t maximum_edit_text_bytes = 8U * mib;
        constexpr std::size_t maximum_rewrite_work_bytes = 512U * mib;
        constexpr std::size_t maximum_import_bindings = 4096U;
        if (request.maximum_source_bytes == 0U || request.maximum_output_bytes == 0U || request.maximum_edits == 0U ||
            request.maximum_edit_text_bytes == 0U || request.maximum_rewrite_work_bytes == 0U ||
            request.maximum_source_bytes > maximum_source_bytes ||
            request.maximum_output_bytes > maximum_output_bytes || request.maximum_edits > maximum_edits ||
            request.maximum_edit_text_bytes > maximum_edit_text_bytes ||
            request.maximum_rewrite_work_bytes > maximum_rewrite_work_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function text-rewrite budgets exceed the service hard limits",
                                               {}});
        if (request.source.size() > request.maximum_source_bytes ||
            request.source.size() > request.maximum_output_bytes || request.edits.size() > request.maximum_edits ||
            request.imported_function_calls.size() > maximum_import_bindings)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function text-rewrite input exceeds its configured budget",
                                               {}});

        std::size_t edit_text_bytes{};
        const auto add_edit_bytes = [&](std::size_t bytes) {
            if (bytes > request.maximum_edit_text_bytes - edit_text_bytes)
                return false;
            edit_text_bytes += bytes;
            return true;
        };
        for (const auto& edit : request.edits) {
            if (!add_edit_bytes(edit.target.size()) || !add_edit_bytes(edit.replacement.size()) ||
                !add_edit_bytes(edit.function_name.size()))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function text-rewrite edit text exceeds its byte budget",
                                                   {}});
        }
        for (const auto& binding : request.imported_function_calls)
            if (binding.imported_symbol_name.empty() || binding.call_name.empty() || binding.library_name.empty() ||
                binding.imported_symbol_name.size() > 4096U || binding.call_name.size() > 4096U ||
                binding.library_name.size() > 4096U || binding.library_header_path.size() > 4096U ||
                !add_edit_bytes(binding.imported_symbol_name.size()) || !add_edit_bytes(binding.call_name.size()) ||
                !add_edit_bytes(binding.library_name.size()) || !add_edit_bytes(binding.library_header_path.size()))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Imported function binding exceeds the text budget", {}});

        auto source = std::move(request.source);
        std::size_t estimated_work_bytes{};
        bool has_scoped_msvc_global_names{};
        std::size_t active_edit_index{};
        std::string_view active_work_stage{"edit preprocessing"};
        const auto add_work = [&](std::size_t multiplier) {
            if (source.size() != 0U &&
                multiplier > (request.maximum_rewrite_work_bytes - estimated_work_bytes) / source.size())
                return false;
            estimated_work_bytes += source.size() * multiplier;
            return true;
        };
        const auto output_fits_after_single_insertion = [&](std::size_t inserted_bytes) {
            return source.size() <= request.maximum_output_bytes &&
                   inserted_bytes <= request.maximum_output_bytes - source.size();
        };
        const auto work_limit_error = [&] {
            const auto summarize_edit_text = [](std::string_view value) {
                constexpr std::size_t maximum_summary_bytes = 96U;
                std::string summary;
                summary.reserve(std::min(value.size(), maximum_summary_bytes));
                for (const auto character : value.substr(0U, maximum_summary_bytes)) {
                    const auto byte = static_cast<unsigned char>(character);
                    summary.push_back(std::isprint(byte) != 0 ? character : '?');
                }
                if (value.size() > maximum_summary_bytes)
                    summary.append("...");
                return summary;
            };
            const auto& active_edit = request.edits[active_edit_index];
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument,
                std::format("Function text-rewrite estimated work exceeds its budget (stage={}, edit={}/{}, "
                            "source_bytes={}, estimated_work_bytes={}, work_budget_bytes={}, target='{}', "
                            "replacement='{}')",
                            active_work_stage, active_edit_index, request.edits.size(), source.size(),
                            estimated_work_bytes, request.maximum_rewrite_work_bytes,
                            summarize_edit_text(active_edit.target), summarize_edit_text(active_edit.replacement)), {}});
        };
        const auto output_limit_error = [] {
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function text-rewrite output exceeds its byte budget", {}});
        };
        const auto is_simple_identifier = [](std::string_view value) {
            if (value.empty())
                return false;
            const auto is_identifier_character = [](unsigned char character, bool first) {
                return std::isalpha(character) != 0 || character == '_' ||
                       (!first && std::isdigit(character) != 0);
            };
            if (!is_identifier_character(static_cast<unsigned char>(value.front()), true))
                return false;
            return std::ranges::all_of(value.substr(1U), [&](char character) {
                return is_identifier_character(static_cast<unsigned char>(character), false);
            });
        };
        for (std::size_t edit_index{}; edit_index < request.edits.size();) {
            active_edit_index = edit_index;
            const auto& edit = request.edits[edit_index];
            if (edit.kind == core::SourceMaterializationFunctionTextEditKind::identifier &&
                is_simple_identifier(edit.target) && is_simple_identifier(edit.replacement)) {
                auto run_end = edit_index + 1U;
                while (run_end < request.edits.size()) {
                    const auto& next = request.edits[run_end];
                    if (next.kind != core::SourceMaterializationFunctionTextEditKind::identifier ||
                        !is_simple_identifier(next.target) || !is_simple_identifier(next.replacement))
                        break;
                    ++run_end;
                }
                if (run_end - edit_index > 1U) {
                    active_work_stage = "identifier batch";
                    if (!add_work(3U))
                        return work_limit_error();
                    auto rewritten = SourceTextRewriter::replace_identifiers_bounded(
                        std::move(source),
                        std::span<const core::SourceMaterializationFunctionTextEdit>{request.edits}.subspan(
                            edit_index, run_end - edit_index),
                        request.maximum_output_bytes);
                    if (!rewritten)
                        return output_limit_error();
                    source = std::move(*rewritten);
                    edit_index = run_end;
                    continue;
                }
            }
            if (edit.kind == core::SourceMaterializationFunctionTextEditKind::global_reference) {
                auto run_end = edit_index + 1U;
                while (run_end < request.edits.size() &&
                       request.edits[run_end].kind == core::SourceMaterializationFunctionTextEditKind::global_reference)
                    ++run_end;
                const auto global_edits =
                    std::span<const core::SourceMaterializationFunctionTextEdit>{request.edits}.subspan(
                        edit_index, run_end - edit_index);
                for (std::size_t offset{}; offset < global_edits.size();) {
                    const auto current = global_edits.subspan(offset, 1U);
                    if (SourceTextRewriter::can_rewrite_global_references_in_order(current)) {
                        auto span_end = offset + 1U;
                        while (span_end < global_edits.size() &&
                               SourceTextRewriter::can_rewrite_global_references_in_order(
                                   global_edits.subspan(span_end, 1U)))
                            ++span_end;
                        const auto ordered_span = global_edits.subspan(offset, span_end - offset);
                        active_edit_index = edit_index + offset;
                        active_work_stage = "ordered resolved-global pass";
                        std::size_t stage_work_bytes{};
                        bool stage_work_limit_exceeded{};
                        auto rewritten = SourceTextRewriter::replace_global_references_in_order_bounded(
                            std::move(source), ordered_span, request.maximum_output_bytes,
                            request.maximum_rewrite_work_bytes - estimated_work_bytes,
                            stage_work_bytes, stage_work_limit_exceeded);
                        if (stage_work_limit_exceeded)
                            return work_limit_error();
                        if (!rewritten)
                            return output_limit_error();
                        estimated_work_bytes += stage_work_bytes;
                        source = std::move(*rewritten);
                        offset = span_end;
                        continue;
                    }

                    const auto& single_edit = global_edits[offset];
                    if (!single_edit.target.empty() && single_edit.target != single_edit.replacement) {
                        active_edit_index = edit_index + offset;
                        active_work_stage = "single global-reference edit";
                        if (!add_work(3U))
                            return work_limit_error();
                        auto rewritten = SourceTextRewriter::replace_identifier_bounded(
                            std::move(source), single_edit.target, single_edit.replacement,
                            request.maximum_output_bytes, true);
                        if (!rewritten)
                            return output_limit_error();
                        source = std::move(*rewritten);
                    }
                    ++offset;
                }
                edit_index = run_end;
                continue;
            }
            if (edit.kind == core::SourceMaterializationFunctionTextEditKind::local_declaration) {
                auto run_end = edit_index + 1U;
                while (run_end < request.edits.size()) {
                    const auto& next = request.edits[run_end];
                    if (next.kind != core::SourceMaterializationFunctionTextEditKind::local_declaration ||
                        next.function_name != edit.function_name)
                        break;
                    ++run_end;
                }
                if (run_end - edit_index > 1U) {
                    active_work_stage = "local-declaration batch";
                    if (!add_work(3U))
                        return work_limit_error();
                    auto rewritten = SourceTextRewriter::replace_local_declarations_bounded(
                        std::move(source),
                        std::span<const core::SourceMaterializationFunctionTextEdit>{request.edits}.subspan(
                            edit_index, run_end - edit_index),
                        request.maximum_output_bytes);
                    if (!rewritten)
                        return std::unexpected(core::Error{
                            core::DiagnosticCode::invalid_argument,
                            "Could not find a generated local declaration for " + edit.target, {}});
                    source = std::move(*rewritten);
                    edit_index = run_end;
                    continue;
                }
            }
            switch (edit.kind) {
                case core::SourceMaterializationFunctionTextEditKind::identifier:
                case core::SourceMaterializationFunctionTextEditKind::global_reference: {
                    if (edit.target == edit.replacement)
                        break;
                    active_work_stage = edit.kind == core::SourceMaterializationFunctionTextEditKind::global_reference
                                            ? "single global-reference edit"
                                            : "single identifier edit";
                    if (!add_work(3U))
                        return work_limit_error();
                    auto rewritten = SourceTextRewriter::replace_identifier_bounded(
                        std::move(source), edit.target, edit.replacement, request.maximum_output_bytes,
                        edit.kind == core::SourceMaterializationFunctionTextEditKind::global_reference);
                    if (!rewritten)
                        return output_limit_error();
                    source = std::move(*rewritten);
                    break;
                }
                case core::SourceMaterializationFunctionTextEditKind::namespace_qualified_names: {
                    if (request.namespace_path_mappings == nullptr ||
                        request.namespace_path_mappings->current_by_original.empty())
                        break;
                    active_work_stage = "namespace-qualified-name rewrite";
                    if (!add_work(8U))
                        return work_limit_error();
                    auto rewritten = SourceTextRewriter::rewrite_namespace_qualified_names_bounded(
                        std::move(source), *request.namespace_path_mappings, request.render_source_namespace,
                        request.maximum_output_bytes);
                    if (!rewritten)
                        return output_limit_error();
                    source = std::move(*rewritten);
                    break;
                }
                case core::SourceMaterializationFunctionTextEditKind::local_declaration:
                    active_work_stage = "single local-declaration edit";
                    if (!add_work(2U))
                        return work_limit_error();
                    if (!output_fits_after_single_insertion(edit.replacement.size()))
                        return output_limit_error();
                    if (!SourceTextRewriter::replace_local_declaration(source, edit.function_name, edit.target,
                                                                       edit.replacement))
                        return std::unexpected(
                            core::Error{core::DiagnosticCode::invalid_argument,
                                        "Could not find a generated local declaration for " + edit.target,
                                        {}});
                    break;
                case core::SourceMaterializationFunctionTextEditKind::function_declaration:
                    active_work_stage = "function-declaration rewrite";
                    if (!add_work(2U))
                        return work_limit_error();
                    if (!output_fits_after_single_insertion(edit.replacement.size()))
                        return output_limit_error();
                    static_cast<void>(SourceTextRewriter::rewrite_function_declaration(source, edit.replacement));
                    break;
                case core::SourceMaterializationFunctionTextEditKind::source_identifier: {
                    constexpr std::size_t maximum_source_name_bytes = mib;
                    if (edit.target.size() > maximum_source_name_bytes)
                        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                           "Function text-rewrite source name exceeds its byte budget",
                                                           {}});
                    const auto emitted_name = TypeRendering::source_identifier(edit.target);
                    if (emitted_name == edit.target)
                        break;
                    active_work_stage = "source-identifier rewrite";
                    if (!add_work(3U))
                        return work_limit_error();
                    auto rewritten = SourceTextRewriter::replace_identifier_bounded(
                        std::move(source), edit.target, emitted_name, request.maximum_output_bytes);
                    if (!rewritten)
                        return output_limit_error();
                    source = std::move(*rewritten);
                    break;
                }
                case core::SourceMaterializationFunctionTextEditKind::function_identifier: {
                    constexpr std::size_t maximum_source_name_bytes = mib;
                    if (edit.target.size() > maximum_source_name_bytes)
                        return std::unexpected(
                            core::Error{core::DiagnosticCode::invalid_argument,
                                        "Function text-rewrite function name exceeds its byte budget",
                                        {}});
                    const auto emitted_name = TypeRendering::source_function_identifier(edit.target);
                    if (emitted_name == edit.target)
                        break;
                    active_work_stage = "function-identifier rewrite";
                    if (!add_work(3U))
                        return work_limit_error();
                    auto rewritten = SourceTextRewriter::replace_identifier_bounded(
                        std::move(source), edit.target, emitted_name, request.maximum_output_bytes);
                    if (!rewritten)
                        return output_limit_error();
                    source = std::move(*rewritten);
                    break;
                }
                case core::SourceMaterializationFunctionTextEditKind::scoped_msvc_global_names: {
                    active_work_stage = "scoped MSVC global-name rewrite";
                    if (!add_work(8U))
                        return work_limit_error();
                    auto rewritten = SourceTextRewriter::sanitize_scoped_msvc_global_names_bounded(
                        std::move(source), request.maximum_output_bytes, request.render_source_namespace);
                    if (!rewritten)
                        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                           "Scoped MSVC names exceed the source/output byte budget",
                                                           {}});
                    source = std::move(rewritten->first);
                    has_scoped_msvc_global_names |= rewritten->second;
                    break;
                }
            }
            ++edit_index;
        }
        if (!request.imported_function_calls.empty()) {
            active_edit_index = request.edits.size();
            active_work_stage = "imported-function-call rewrite";
            if (!add_work(2U))
                return work_limit_error();
            static_cast<void>(SourceTextRewriter::rewrite_imported_function_calls(
                source, request.imported_function_calls));
        }
        active_edit_index = request.edits.size();
        active_work_stage = "erased-indirect-call rewrite";
        if (!add_work(3U))
            return work_limit_error();
        static_cast<void>(SourceTextRewriter::rewrite_erased_indirect_calls(
            source, request.maximum_output_bytes, request.typed_function_pointer_parameters));
        if (source.size() > request.maximum_output_bytes)
            return output_limit_error();
        return core::SourceMaterializationFunctionTextRewrite{std::move(source), has_scoped_msvc_global_names};
    }

    /// Repairs only a uniquely type-verified nested member omitted by the native C expression printer.
    [[nodiscard]] core::Result<std::string> rewrite_nested_parameter_member_paths(
        std::string source, const std::optional<core::FunctionSignature>& signature,
        std::function<const core::DataTypeDescriptor*(std::string_view)> find_type,
        std::size_t maximum_source_bytes) const override {
        constexpr std::size_t hard_source_limit = 64U * 1024U * 1024U;
        constexpr std::size_t hard_output_limit = 72U * 1024U * 1024U;
        if (maximum_source_bytes == 0U || maximum_source_bytes > hard_source_limit ||
            source.size() > maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Nested-member rewrite input exceeds its configured source budget", {}});
        GeneratedSourceTextContext context{.find_type = std::move(find_type)};
        auto rewritten = GeneratedSourceTextBuilder::rewrite_nested_parameter_member_paths_in_function(
            source, signature, context);
        if (rewritten.size() > hard_output_limit)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Nested-member rewrite output exceeds the service hard limit", {}});
        return rewritten;
    }

    /// Composes includes, namespace wrappers, and comments around one function body.
    [[nodiscard]] core::Result<core::SourceMaterializationFunctionSource>
    compose_function_source(core::SourceMaterializationFunctionSourceRequest request) const override {
        constexpr std::size_t mib = 1024U * 1024U;
        constexpr std::size_t maximum_source_bytes = 64U * mib;
        constexpr std::size_t maximum_output_bytes = 72U * mib;
        constexpr std::size_t maximum_include_count = 32768U;
        constexpr std::size_t maximum_include_text_bytes = 8U * mib;
        constexpr std::size_t maximum_implicit_global_count = 32768U;
        constexpr std::size_t maximum_implicit_global_name_bytes = 8U * mib;
        constexpr std::size_t maximum_name_bytes = 1024U * 1024U;
        constexpr std::size_t maximum_signature_parameters = 32768U;
        constexpr std::size_t maximum_expression_roots = 32768U;
        constexpr std::size_t maximum_expression_root_bytes = 8U * mib;
        if (request.maximum_source_bytes == 0U || request.maximum_source_bytes > maximum_source_bytes ||
            request.maximum_output_bytes == 0U || request.maximum_output_bytes > maximum_output_bytes ||
            request.maximum_include_count == 0U || request.maximum_include_count > maximum_include_count ||
            request.maximum_include_text_bytes == 0U || request.maximum_include_text_bytes > maximum_include_text_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function-source composition budgets exceed the service hard limits",
                                               {}});
        if (request.source.size() > request.maximum_source_bytes ||
            request.source.size() > request.maximum_output_bytes || request.function_name.empty() ||
            request.function_name.size() > maximum_name_bytes || request.function_namespace.size() > maximum_name_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function-source composition input exceeds its configured budget",
                                               {}});
        if (request.imported_function_calls.size() > 4096U)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function-source imported-call bindings exceed their 4096-entry limit",
                                               {}});
        if (request.implicit_global_integer_names.size() > maximum_implicit_global_count)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function-source implicit-global declarations exceed their 32768-entry limit",
                                               {}});
        if (request.verified_global_pointer_fallbacks.size() >
            maximum_implicit_global_count - request.implicit_global_integer_names.size())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function-source verified pointer fallbacks exceed their combined entry limit",
                                               {}});
        if (request.expression_roots.size() > maximum_expression_roots)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function expression type roots exceed the 32768-entry limit", {}});
        // Use exactly the validated address cells that will be declared in the preamble as expression evidence.
        std::ranges::sort(request.implicit_global_integer_names);
        request.implicit_global_integer_names.erase(
            std::unique(request.implicit_global_integer_names.begin(), request.implicit_global_integer_names.end()),
            request.implicit_global_integer_names.end());
        std::size_t implicit_global_name_bytes{};
        for (const auto& name : request.implicit_global_integer_names) {
            if (name.empty() || name.size() > maximum_implicit_global_name_bytes - implicit_global_name_bytes ||
                TypeRendering::source_identifier(name) != name)
                return std::unexpected(core::Error{
                    core::DiagnosticCode::invalid_argument,
                    "Function-source implicit-global declaration has an unsafe name or exceeds its text budget", {}});
            implicit_global_name_bytes += name.size();
        }
        // Match grouped composition: declaration-based repair must see C++ type tokens, not a native provider ID.
        static_cast<void>(SourceTextRewriter::rewrite_native_type_id_spellings(request.source));
        static_cast<void>(SourceTextRewriter::rewrite_opaque_void_pointer_expressions(
            request.source, request.opaque_pointer_facts, request.maximum_output_bytes));
        static_cast<void>(SourceTextRewriter::rewrite_native_character_string_returns(request.source));
        static_cast<void>(SourceTextRewriter::rewrite_fixed_undefined1_arrays(
            request.source, request.maximum_output_bytes, GeneratedSourceTextBuilder::function_body_start(request.source)));
        const auto qualified_name =
            TypeRendering::source_qualified_function_name(request.function_name, request.function_namespace);
        const auto namespace_separator = qualified_name.rfind("::");
        const std::string_view function_namespace =
            !request.member_function && namespace_separator != std::string::npos
                ? std::string_view{qualified_name}.substr(0U, namespace_separator)
                : std::string_view{};
        if (request.find_expression_type) {
            FunctionExpressionTypes types{request.find_expression_type, request.target_pointer_size, function_namespace};
            std::size_t remaining_expression_root_bytes = maximum_expression_root_bytes;
            for (const auto& root : request.expression_roots) {
                if (root.name.size() > remaining_expression_root_bytes ||
                    root.type_id.size() > remaining_expression_root_bytes - root.name.size())
                    return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                       "Function expression roots exceed their text budget", {}});
                remaining_expression_root_bytes -= root.name.size() + root.type_id.size();
                if (root.global_declaration)
                    types.add_global(root.name, root.type_id);
                else
                    types.add(root.name, root.type_id);
            }
            // The durable expression roots may omit a native temporary. Preserve local shadowing
            // before resolving short global names in the enclosing namespace.
            if (!function_namespace.empty())
                for (const auto& local : SourceTextRewriter::collect_simple_declared_variables(
                         request.source, request.maximum_source_bytes))
                    types.add(local.name, local.type_spelling, local.array_rank);
            for (const auto& binding : request.imported_function_calls)
                types.add_call_result(binding.call_name, binding.return_type_id);
            static_cast<void>(SourceTextRewriter::rewrite_unknown_byte_casts(
                request.source, [&types](auto spelling) { return types.is_unknown_byte_type(spelling); },
                [&types](auto expression) { return types.is_unknown_byte_operand(expression); },
                [&types](auto spelling) { return types.is_pointer_cast_type(spelling); }));
            // Normalize native byte-slice pseudo-members before checking the destination type. Otherwise a
            // separately published function misses the cast that the grouped renderer applies after this step.
            if (request.source.contains("._") || request.source.contains("->_"))
                static_cast<void>(SourceTextRewriter::rewrite_raw_subpiece_accesses(
                    request.source, request.maximum_output_bytes, [&types](auto receiver, auto member, bool pointer) {
                        return types.member_of(receiver, member, pointer) != nullptr;
                    }));
            static_cast<void>(SourceTextRewriter::rewrite_typed_member_assignments(
                request.source, request.maximum_output_bytes, {},
                [&types](auto receiver, auto member, bool through_pointer, auto width) {
                    return types.pointer_field_cast(receiver, member, through_pointer, width);
                }));
            static_cast<void>(SourceTextRewriter::rewrite_imported_function_calls(
                request.source, request.imported_function_calls,
                [&types](auto expression) { return types.is_integral_member(expression); },
                [&types](auto target) { return types.is_pointer(target); }, request.implicit_global_integer_names,
                [&types](auto name) { return types.is_pointer_alias(name); },
                [&types](auto name) { return types.is_pointer_width_integer(name); },
                request.function_return_pointer_type,
                [&types](auto name) { return types.is_global(name); },
                !request.global_header_paths.empty()));
            static_cast<void>(SourceTextRewriter::rewrite_unknown_byte_casts(
                request.source, [&types](auto spelling) { return types.is_unknown_byte_type(spelling); },
                [&types](auto expression) { return types.is_unknown_byte_operand(expression); },
                [&types](auto spelling) { return types.is_pointer_cast_type(spelling); }));
        } else if (!request.imported_function_calls.empty() || !request.implicit_global_integer_names.empty() ||
                   !request.function_return_pointer_type.empty() || !request.global_header_paths.empty()) {
            // A header dependency is sufficient to defer a bare store to its C++ declaration;
            // neither a descriptor lookup nor an imported call is required.
            static_cast<void>(SourceTextRewriter::rewrite_imported_function_calls(
                request.source, request.imported_function_calls, {}, {}, request.implicit_global_integer_names,
                {}, {}, request.function_return_pointer_type, {}, !request.global_header_paths.empty()));
        }
        static_cast<void>(SourceTextRewriter::rewrite_erased_indirect_calls(
            request.source, request.maximum_output_bytes, request.typed_function_pointer_parameters));
        static_cast<void>(SourceTextRewriter::rewrite_explicit_indirect_string_literal_arguments(request.source));
        if (request.signature != nullptr && request.signature->parameters.size() > maximum_signature_parameters)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function signature exceeds the source-comment parameter budget",
                                               {}});

        std::size_t include_count{};
        std::size_t include_text_bytes{};
        const auto add_collection = [&](std::size_t count, const std::vector<std::string>& paths) {
            if (count > request.maximum_include_count - include_count)
                return false;
            include_count += count;
            for (const auto& path : paths) {
                if (path.size() > request.maximum_include_text_bytes - include_text_bytes)
                    return false;
                include_text_bytes += path.size();
            }
            return true;
        };
        if (!add_collection(request.function_type_header_paths.size(), request.function_type_header_paths) ||
            !add_collection(request.callee_header_paths.size(), request.callee_header_paths) ||
            !add_collection(request.global_header_paths.size(), request.global_header_paths) ||
            !add_collection(request.imported_library_header_paths.size(), request.imported_library_header_paths))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function-source include input exceeds its count or text budget",
                                               {}});

        const auto add_single_include = [&](std::string_view include_name) {
            if (include_name.size() > request.maximum_include_text_bytes - include_text_bytes)
                return false;
            include_text_bytes += include_name.size();
            if (include_count == request.maximum_include_count)
                return false;
            ++include_count;
            return true;
        };
        if (!request.own_header_path.empty() && !add_single_include(request.own_header_path))
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function-source own header exceeds its include budget", {}});
        std::ranges::sort(request.verified_global_pointer_fallbacks, {},
                          &core::SourceMaterializationFunctionPointerFallback::name);
        // Only this explicitly verified set can become pointer declarations; unknown types remain integer-backed.
        for (std::size_t index{}; index < request.verified_global_pointer_fallbacks.size(); ++index) {
            const auto& fallback = request.verified_global_pointer_fallbacks[index];
            if (fallback.name.empty() || TypeRendering::source_identifier(fallback.name) != fallback.name ||
                !is_safe_pointer_type_spelling(fallback.type_spelling) ||
                std::ranges::binary_search(request.implicit_global_integer_names, fallback.name) ||
                (index != 0U && request.verified_global_pointer_fallbacks[index - 1U].name == fallback.name) ||
                fallback.name.size() > maximum_implicit_global_name_bytes - implicit_global_name_bytes) {
                return std::unexpected(core::Error{
                    core::DiagnosticCode::invalid_argument,
                    "Function-source verified pointer fallback has an unsafe, duplicate, or conflicting declaration",
                    {}});
            }
            implicit_global_name_bytes += fallback.name.size();
            if (fallback.type_spelling.size() > maximum_implicit_global_name_bytes - implicit_global_name_bytes)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function-source verified pointer type spellings exceed their text budget",
                                                   {}});
            implicit_global_name_bytes += fallback.type_spelling.size();
        }
        std::set<std::string, std::less<>> emitted_include_lines;
        std::string includes;
        const auto append_project_header = [&](std::string_view path_text) -> bool {
            if (path_text.empty())
                return true;
            if (path_text.find_first_of("\"\r\n") != std::string_view::npos)
                return false;
            const auto path = std::filesystem::path{path_text};
            if (path.is_absolute() || path.has_root_name())
                return false;
            for (const auto& component : path)
                if (component == "..")
                    return false;
            const auto normalized = path.generic_string();
            if (normalized.empty())
                return false;
            const auto directive = "#include \"" + normalized + "\"";
            if (emitted_include_lines.emplace(directive).second)
                includes += directive + "\n";
            return true;
        };
        const auto append_project_headers = [&](const std::vector<std::string>& paths) -> bool {
            return std::ranges::all_of(paths, append_project_header);
        };
        if (!request.own_header_path.empty()) {
            if (!append_project_header(request.own_header_path))
                return std::unexpected(core::Error{
                    core::DiagnosticCode::invalid_argument, "Function-source own header path is invalid", {}});
        }
        if (!append_project_headers(request.function_type_header_paths)) {
            return std::unexpected(
                core::Error{core::DiagnosticCode::invalid_argument, "Function-source type header path is invalid", {}});
        }
        if (!append_project_headers(request.callee_header_paths) ||
            !append_project_headers(request.global_header_paths) ||
            !append_project_headers(request.imported_library_header_paths))
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Function-source project header path is invalid", {}});
        if (request.source.contains("::re::address_store_value<"))
            static_cast<void>(append_project_header("types/builtins.h"));
        if ((!request.implicit_global_integer_names.empty() || !request.verified_global_pointer_fallbacks.empty()) &&
            emitted_include_lines.emplace("#include <cstdint>").second)
            includes += "#include <cstdint>\n";
        includes.push_back('\n');

        std::string implicit_global_declarations;
        for (const auto& name : request.implicit_global_integer_names) {
            constexpr std::string_view prefix{"inline ::std::uintptr_t "};
            constexpr std::string_view suffix{"{};\n"};
            const auto declaration_size = prefix.size() + name.size() + suffix.size();
            if (declaration_size > request.maximum_output_bytes -
                                       std::min(request.maximum_output_bytes, implicit_global_declarations.size()))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function-source implicit-global declarations exceed the output byte budget",
                                                   {}});
            implicit_global_declarations.append(prefix);
            implicit_global_declarations.append(name);
            implicit_global_declarations.append(suffix);
        }
        for (const auto& fallback : request.verified_global_pointer_fallbacks) {
            // A real pointer declarator preserves the analyzed target ABI instead of modeling the cell as an integer.
            const auto declaration = "inline " + fallback.type_spelling + " " + fallback.name + "{};" +
                                     std::string{verified_pointer_fallback_comment};
            if (declaration.size() > request.maximum_output_bytes -
                                         std::min(request.maximum_output_bytes, implicit_global_declarations.size()))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function-source verified pointer fallbacks exceed the output byte budget",
                                                   {}});
            implicit_global_declarations.append(declaration);
            implicit_global_declarations.push_back('\n');
        }
        if (request.verified_global_byte_storage.size() > 64U)
            return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                     "Verified native byte storage exceeds its object budget"));
        std::set<std::string_view> byte_storage_names;
        for (const auto& storage : request.verified_global_byte_storage) {
            if (storage.name.empty() || TypeRendering::source_identifier(storage.name) != storage.name ||
                storage.name.size() > maximum_implicit_global_name_bytes - implicit_global_name_bytes ||
                storage.bytes.empty() || storage.bytes.size() > 64U || !byte_storage_names.emplace(storage.name).second ||
                std::ranges::binary_search(request.implicit_global_integer_names, storage.name) ||
                std::ranges::binary_search(request.verified_global_pointer_fallbacks, storage.name, {},
                                           &core::SourceMaterializationFunctionPointerFallback::name))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Invalid or conflicting verified native byte storage"));
            implicit_global_name_bytes += storage.name.size();
            std::string declaration = "inline constexpr unsigned char " + storage.name + "[]{";
            for (const auto byte : storage.bytes.view()) {
                if (declaration.back() != '{')
                    declaration += ", ";
                declaration += std::format("0x{:02x}", static_cast<unsigned int>(byte));
            }
            declaration += "};";
            declaration += verified_byte_storage_comment;
            declaration += '\n';
            if (declaration.size() > request.maximum_output_bytes -
                                         std::min(request.maximum_output_bytes, implicit_global_declarations.size()))
                return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument,
                                                         "Native byte storage exceeds the source output budget"));
            implicit_global_declarations += declaration;
        }
        if (!implicit_global_declarations.empty())
            implicit_global_declarations.push_back('\n');

        constexpr std::size_t maximum_comment_bytes = 8U * mib;
        std::string comments;
        if (request.signature != nullptr) {
            const auto append_comment_line = [&](std::string_view prefix, std::string_view name,
                                                 std::string_view separator, std::string_view comment) {
                if (comment.empty())
                    return true;
                constexpr std::string_view suffix{"\n"};
                const auto remaining = maximum_comment_bytes - std::min(maximum_comment_bytes, comments.size());
                if (prefix.size() > remaining || name.size() > remaining - prefix.size() ||
                    separator.size() > remaining - prefix.size() - name.size() ||
                    comment.size() > remaining - prefix.size() - name.size() - separator.size() ||
                    suffix.size() > remaining - prefix.size() - name.size() - separator.size() - comment.size())
                    return false;
                comments.append(prefix);
                comments.append(name);
                comments.append(separator);
                for (const auto character : comment)
                    comments.push_back(character == '\r' || character == '\n' ? ' ' : character);
                comments.append(suffix);
                return true;
            };
            if (!append_comment_line("// Function comment: ", {}, {}, request.signature->comment))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function documentation exceeds the output byte budget",
                                                   {}});
            for (const auto& parameter : request.signature->parameters)
                if (!append_comment_line("// Parameter comment (", parameter.name, "): ", parameter.comment))
                    return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                       "Parameter documentation exceeds the output byte budget",
                                                       {}});
        }

        const auto namespace_open = TypeRendering::open_source_namespace(function_namespace);
        const auto namespace_close = TypeRendering::close_source_namespace(function_namespace);
        std::size_t output_size{};
        for (const auto part_size :
             {includes.size(), implicit_global_declarations.size(), namespace_open.size(), request.source.size(),
              namespace_close.size(), comments.size()}) {
            if (part_size > request.maximum_output_bytes - output_size)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function translation unit exceeds its output byte budget",
                                                   {}});
            output_size += part_size;
        }

        core::SourceMaterializationFunctionSource result;
        result.source_body_offset = includes.size() + implicit_global_declarations.size() + namespace_open.size();
        result.function_declaration_search_start = result.source_body_offset;
        // Take ownership of the large body and use its buffer for the completed translation unit.
        // The reserved capacity makes both prefix insertions and suffix appends bounded to one output allocation.
        result.source = std::move(request.source);
        result.source.reserve(output_size);
        std::string prefix;
        prefix.reserve(includes.size() + implicit_global_declarations.size() + namespace_open.size());
        prefix += includes;
        prefix += implicit_global_declarations;
        prefix += namespace_open;
        result.source.insert(0U, prefix);
        result.source += namespace_close;
        if (!comments.empty()) {
            const auto declaration_offset = result.source.find_first_not_of(" \t\r\n", result.source_body_offset);
            if (declaration_offset != std::string::npos) {
                const auto line_start = result.source.rfind('\n', declaration_offset);
                const auto insertion = line_start == std::string::npos ? result.source_body_offset : line_start + 1U;
                result.source.insert(insertion, comments);
                result.function_declaration_search_start = insertion + comments.size();
            }
        }
        if (result.source.size() > request.maximum_output_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function translation unit exceeds its output byte budget",
                                               {}});
        return result;
    }

    /// Resolves the object-file symbol from the same typed ABI descriptor used to emit the C++ definition.
    [[nodiscard]] core::Result<core::SourceMaterializationFunctionLinkage>
    resolve_function_linkage(const core::SourceMaterializationFunctionLinkageRequest& request,
                             std::span<const core::DataTypeDescriptor> types) const override {
        if (request.function_id.empty() || request.qualified_name.empty())
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function linker identity requires a stable ID and emitted name", {}});

        const auto separator = request.qualified_name.rfind("::");
        const auto terminal_name = std::string_view{request.qualified_name}.substr(
            separator == std::string::npos ? 0U : separator + 2U);
        std::string link_name;
        const bool c_linkage = request.c_linkage || request.qualified_name == "main" ||
            (separator == std::string::npos && TypeRendering::requires_host_c_linkage(terminal_name));
        if (c_linkage) {
            if (terminal_name.empty() ||
                TypeRendering::source_function_identifier(terminal_name) != terminal_name)
                return std::unexpected(core::Error{core::DiagnosticCode::unsupported,
                                                   "C-linkage function name is not a valid emitted identifier", {}});
            link_name.assign(terminal_name);
        } else {
            const auto mangled = recode::source_materialization::masm::MsvcNameMangler{}.function(
                request.qualified_name, request.signature, types);
            if (!mangled)
                return std::unexpected(mangled.error());
            link_name = *mangled;
        }
        if (link_name.empty() || link_name.size() > 4096U)
            return std::unexpected(core::Error{core::DiagnosticCode::unsupported,
                                               "Function linker identity exceeds the supported symbol limit", {}});
        return core::SourceMaterializationFunctionLinkage{request.function_id, request.qualified_name,
                                                          std::move(link_name), c_linkage, {}};
    }

    /// Resolves the exact typed declarator facts reported by the renderer without inspecting generated text.
    [[nodiscard]] core::Result<core::SourceMaterializationGlobalLinkage>
    resolve_global_linkage(const core::SourceMaterializationGlobalLinkageRequest& request,
                           std::span<const core::DataTypeDescriptor> types) const override {
        if (request.global_id.empty() || request.qualified_name.empty() || request.global_id.size() > 4096U ||
            request.qualified_name.size() > 4096U || request.type_id.size() > 4096U ||
            request.emitted_base_type.size() > 4096U || request.array_extents.size() > 8U ||
            std::ranges::any_of(request.array_extents, [](std::uint64_t extent) {
                return extent == 0U || extent > 1'048'576U;
            }))
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Global linker identity has an invalid emitted declarator", {}});
        auto type_id = request.type_id;
        auto base_type = request.emitted_base_type;
        auto extents = request.array_extents;
        // MASM may be generated before any C++ publication. Reproduce the global declaration
        // renderer's width-based storage policy from the same structured object facts.
        if (request.storage_size && base_type.empty()) {
            const auto type = std::ranges::find(types, type_id, &core::DataTypeDescriptor::id);
            if (type == types.end() || type->kind == core::DataTypeKind::void_type ||
                (type->kind == core::DataTypeKind::unknown && type->size == 0U)) {
                const auto fallback = TypeRendering::global_storage_fallback(*request.storage_size);
                type_id.clear();
                base_type = fallback.base_type;
                extents = fallback.array_extents;
            }
        }
        const recode::source_materialization::masm::MsvcGlobalDeclarator declarator{
            base_type, extents, request.base_const, request.pointer_depth};
        const auto mangled = recode::source_materialization::masm::MsvcNameMangler{}.global(
            request.qualified_name, type_id, types, declarator);
        if (!mangled)
            return std::unexpected(mangled.error());
        if (mangled->empty() || mangled->size() > 4096U)
            return std::unexpected(core::Error{core::DiagnosticCode::unsupported,
                                               "Global linker identity exceeds the supported symbol limit", {}});
        return core::SourceMaterializationGlobalLinkage{request.global_id, request.qualified_name, *mangled, {}};
    }

    /// Reconciles one native prototype with its canonical declaration under an explicit source-size bound.
    [[nodiscard]] core::Result<core::SourceMaterializationFunctionDeclarationRewrite>
    rewrite_function_declaration(std::string source, std::string_view declaration,
                                 std::size_t maximum_source_bytes) const override {
        if (source.size() > maximum_source_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function source exceeded its declaration-rewrite byte budget",
                                               {}});
        const bool changed = SourceTextRewriter::rewrite_function_declaration(source, declaration);
        return core::SourceMaterializationFunctionDeclarationRewrite{std::move(source), changed};
    }

    /// Projects native High-Pcode identities and display fields without constructing an RPC representation.
    [[nodiscard]] core::Result<core::SourceMaterializationHighPcodeProjection>
    project_high_pcode(const core::SourceMaterializationHighPcodeProjectionRequest& request,
                       std::stop_token stop) const override {
        return HighPcodeProjector::project(request, stop);
    }

    /// Maps resolved native function markup to byte offsets in an already-generated function source buffer.
    /// @param request Exact source text, pre-resolved node spellings, and bounded instruction provenance.
    /// @return Typed byte ranges for node, instruction-address, and statement navigation.
    [[nodiscard]] core::Result<core::SourceMaterializationFunctionMarkupMap>
    map_function_markup(const core::SourceMaterializationFunctionMarkupRequest& request) const override {
        return FunctionSourceMapBuilder::map_function_markup(request);
    }

    /// Selects one exact editable or navigable range from a generated document's typed mapping table.
    [[nodiscard]] core::Result<std::optional<std::size_t>>
    resolve_source_cursor(std::span<const core::SourceMapEntry> entries, std::uint32_t line,
                          std::uint32_t column) const override {
        return SourceMapBuilder::resolve_source_cursor(entries, line, column);
    }

    /// Maps one generated type header through the stable core contract.
    [[nodiscard]] core::Result<std::vector<core::SourceMapEntry>>
    map_type_declarations(const core::SourceMaterializationTypeDeclarationMapRequest& request) const override {
        return SourceMapBuilder::map_type_declarations(request.source, request.types, request.context);
    }

    /// Maps generated namespace wrappers while preserving the canonical namespace path behind sanitized components.
    [[nodiscard]] core::Result<std::vector<core::SourceMapEntry>>
    map_namespace_declarations(const core::SourceMaterializationNamespaceMapRequest& request) const override {
        return SourceMapBuilder::map_namespace_declarations(request);
    }

    /// Maps several generated namespace paths in one source pass through the stable core contract.
    [[nodiscard]] core::Result<std::vector<core::SourceMapEntry>>
    map_namespace_declarations_batch(const core::SourceMaterializationNamespaceBatchMapRequest& request) const override {
        return SourceMapBuilder::map_namespace_declarations_batch(request);
    }

    /// Maps one function declaration and its signature/comment facets through the stable core contract.
    [[nodiscard]] core::Result<std::vector<core::SourceMapEntry>>
    map_function_declaration(const core::SourceMaterializationFunctionDeclarationMapRequest& request) const override {
        if (request.function == nullptr)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Function declaration mapping requires its canonical function",
                                               {}});
        const std::optional<core::FunctionSignature> empty_signature;
        const auto& signature = request.signature == nullptr ? empty_signature : *request.signature;
        return SourceMapBuilder::map_function_declaration(
            request.source, *request.function, signature, request.types, request.context, request.search_start,
            request.comment_signature, request.include_prototype, request.include_comments);
    }

    /// Maps standalone function lines to their line positions after grouped-file composition.
    [[nodiscard]] core::Result<std::vector<std::uint32_t>> map_composed_member_source_lines(
        const core::SourceMaterializationComposedMemberLineMapRequest& request) const override {
        constexpr std::size_t maximum_source_bytes = 64U * 1024U * 1024U;
        constexpr std::size_t maximum_lines = 1'000'000U;
        constexpr std::size_t maximum_namespace_bytes = 1024U * 1024U;
        if (request.maximum_source_bytes == 0U || request.maximum_source_bytes > maximum_source_bytes ||
            request.maximum_lines == 0U || request.maximum_lines > maximum_lines ||
            request.source.size() > request.maximum_source_bytes || request.name_space.size() > maximum_namespace_bytes)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Composed-member line-map input exceeds its configured budget",
                                               {}});
        const auto line_count =
            request.source.empty() ? 0U : 1U + static_cast<std::size_t>(std::ranges::count(request.source, '\n'));
        if (line_count > request.maximum_lines)
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument, "Composed-member line map exceeds its line budget", {}});
        return SourceMapBuilder::map_composed_member_source_lines(request.source, request.header,
                                                                  request.strip_namespace, request.name_space);
    }

    /// Maps resolved local and parameter names in generated function source.
    /// @param request Exact source bytes and bounded candidates captured by runtime.
    /// @return Typed byte ranges, leaving RPC DTO serialization to the runtime adapter.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionSymbolMapping>>
    map_function_symbols(const core::SourceMaterializationFunctionSymbolMapRequest& request) const override {
        return FunctionSourceMapBuilder::map_function_symbols(request);
    }

    /// Maps direct variable member expressions to canonical fields through their emitted type wrapper chain.
    [[nodiscard]] core::Result<std::vector<core::SourceMaterializationFunctionFieldMapping>>
    map_function_member_accesses(
        const core::SourceMaterializationFunctionMemberAccessMapRequest& request) const override {
        return FunctionSourceMapBuilder::map_function_member_accesses(request);
    }

    /// Aligns an artifact's standalone source lines with exact, bounded published source bytes.
    /// @param source Artifact source used by the service-produced source maps.
    /// @param document Current generated-file contents loaded through the runtime storage adapter.
    /// @param maximum_bytes Maximum bytes admitted for either buffer.
    /// @param maximum_lines Maximum line count admitted for either buffer.
    /// @return A bounded monotonic line map for adapting stored source-map ranges to the published document.
    [[nodiscard]] core::Result<std::vector<std::uint32_t>>
    map_document_source_lines(std::string_view source, std::string_view document, std::size_t maximum_bytes,
                              std::size_t maximum_lines) const override {
        return SourceMapBuilder::map_document_source_lines(source, document, maximum_bytes, maximum_lines);
    }

    /// Keeps identifier and namespace spelling policy inside the materialization service.
    [[nodiscard]] std::string source_identifier(std::string_view value) const override {
        return TypeRendering::source_identifier(value);
    }

    /// Applies the source identifier rule and keeps a namespace's existing parent path stable.
    [[nodiscard]] core::Result<core::SourceMaterializationNamespaceRenamePlan>
    plan_namespace_rename(std::string_view current_path, std::string_view requested_name) const override {
        constexpr std::size_t maximum_namespace_path_bytes{64U * 1024U};
        constexpr std::size_t maximum_namespace_name_bytes{4096U};
        if (current_path.empty() || current_path.size() > maximum_namespace_path_bytes || requested_name.empty() ||
            requested_name.size() > maximum_namespace_name_bytes ||
            TypeRendering::source_identifier(requested_name) != requested_name)
            return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                               "Namespace rename requires a current path and valid C++ identifier", {}});

        const auto separator = current_path.rfind("::");
        const auto parent_size = separator == std::string_view::npos ? 0U : separator + 2U;
        if (requested_name.size() > maximum_namespace_path_bytes - parent_size)
            return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                               "Renamed namespace path exceeds the path-size budget", {}});

        core::SourceMaterializationNamespaceRenamePlan plan;
        plan.current_path.assign(current_path);
        plan.updated_path.reserve(parent_size + requested_name.size());
        plan.updated_path.append(current_path.substr(0U, parent_size));
        plan.updated_path.append(requested_name);
        plan.unchanged = plan.updated_path == current_path;
        return plan;
    }

    /// Returns the sanitized emitted basename of one function.
    [[nodiscard]] std::string source_function_identifier(std::string_view value) const override {
        return TypeRendering::source_function_identifier(value);
    }

    /// Builds an imported global's source spelling through the canonical renderer.
    [[nodiscard]] std::string source_global_qualified_name(std::string_view name, std::string_view name_space,
                                                           std::string_view stable_id) const override {
        return TypeRendering::source_global_qualified_name(name, name_space, stable_id);
    }

    /// Selects the declaration spelling for a free function or class member.
    [[nodiscard]] std::string source_function_declaration_name(std::string_view name, std::string_view name_space,
                                                               bool member_function) const override {
        return TypeRendering::source_function_declaration_name(name, name_space, member_function);
    }

    /// Renders one source declarator using only the caller's bounded lookup.
    [[nodiscard]] std::string render_source_type_declaration(
        std::string_view type_id, std::string declarator,
        const std::function<const core::DataTypeDescriptor*(std::string_view)>& find_type) const override {
        const auto resolve = [&find_type](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
            if (!find_type)
                return std::nullopt;
            const auto* type = find_type(id);
            return type == nullptr ? std::nullopt : std::optional<core::DataTypeDescriptor>{*type};
        };
        return TypeRendering::source_declaration(type_id, std::move(declarator), resolve);
    }

    /// Applies the token-aware identifier rewrite used while adapting native markup spellings.
    [[nodiscard]] std::string replace_source_identifier(std::string source, std::string_view old_name,
                                                        std::string_view new_name) const override {
        return SourceTextRewriter::replace_identifier(std::move(source), old_name, new_name);
    }

    /// Returns the source-qualified function name used by declarations and call mappings.
    [[nodiscard]] std::string qualified_function_name(const core::FunctionSnapshot& function) const override {
        return SourceTextRewriter::qualified_function_name(function);
    }

    /// Matches one native function-name spelling against the canonical direct callee and its emitted alias.
    [[nodiscard]] bool function_name_matches(std::string_view spelling, const core::FunctionSnapshot& function,
                                             std::string_view source_name_alias) const override {
        return SourceTextRewriter::function_name_matches(spelling, function, source_name_alias);
    }

    /// Supplies stable candidate spellings for one call-map pass.
    [[nodiscard]] std::vector<std::string> function_call_spellings(const core::FunctionSnapshot& function,
                                                                   std::string_view source_name_alias) const override {
        return SourceTextRewriter::function_call_spellings(function, source_name_alias);
    }

    /// Adds the callee namespace to unqualified direct calls within one bounded function source.
    void qualify_namespaced_calls(std::string& source, std::size_t body_start,
                                  const core::FunctionSnapshot& callee,
                                  std::string_view source_qualified_name = {}) const override {
        SourceTextRewriter::qualify_namespaced_calls(source, body_start, callee, source_qualified_name);
    }

    [[nodiscard]] bool rewrite_lambda_operator_address_qualifiers(std::string& source,
                                                                  std::size_t body_start) const override {
        return SourceTextRewriter::rewrite_lambda_operator_address_qualifiers(source, body_start);
    }

    [[nodiscard]] bool rewrite_character_string_literal_arguments(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot& callee,
        std::string_view source_name_alias,
        const std::vector<std::string>& parameter_type_spellings) const override {
        return SourceTextRewriter::rewrite_character_string_literal_arguments(
            source, body_start, callee, source_name_alias, parameter_type_spellings);
    }

    [[nodiscard]] bool rewrite_character_string_literal_pointer_assignments(std::string& source,
                                                                             std::size_t body_start) const override {
        return SourceTextRewriter::rewrite_character_string_literal_pointer_assignments(source, body_start);
    }

    [[nodiscard]] bool rewrite_host_msize_base_exception_spec(std::string& source) const override {
        return SourceTextRewriter::rewrite_host_msize_base_exception_spec(source);
    }

    /// Merges function and global implementation products into one bounded, generation-consistent physical file.
    [[nodiscard]] core::Result<core::SourceMaterializedFile> compose_implementation_with_global_definitions(
        core::SourceMaterializationImplementationCompositionRequest request, std::stop_token stop) const override {
        constexpr std::size_t maximum_output_bytes{144U * 1024U * 1024U};
        constexpr std::size_t maximum_map_entries{500'000U};
        constexpr std::size_t maximum_dependency_entries{500'000U};
        constexpr std::size_t maximum_included_file_entries{65'536U};
        constexpr std::size_t maximum_preamble_include_count{16'384U};
        constexpr std::size_t maximum_preamble_include_bytes{8U * 1024U * 1024U};
        const auto fail = [](core::DiagnosticCode code, std::string message, std::string remediation = {})
            -> core::Result<core::SourceMaterializedFile> {
            return std::unexpected(core::Error::make(code, std::move(message), std::move(remediation)));
        };
        if (stop.stop_requested())
            return fail(core::DiagnosticCode::cancelled, "Implementation composition was cancelled");
        if (request.maximum_output_bytes == 0U || request.maximum_output_bytes > maximum_output_bytes ||
            request.maximum_map_entries == 0U || request.maximum_map_entries > maximum_map_entries ||
            request.maximum_dependency_entries == 0U ||
            request.maximum_dependency_entries > maximum_dependency_entries ||
            request.maximum_included_file_entries == 0U ||
            request.maximum_included_file_entries > maximum_included_file_entries ||
            request.maximum_preamble_include_count == 0U ||
            request.maximum_preamble_include_count > maximum_preamble_include_count ||
            request.maximum_preamble_include_bytes == 0U ||
            request.maximum_preamble_include_bytes > maximum_preamble_include_bytes)
            return fail(core::DiagnosticCode::invalid_argument,
                        "Implementation composition budgets must be positive and within their hard limits");

        auto& functions = request.function_output;
        auto& globals = request.global_output;
        if (functions.file_kind != core::GeneratedSourceFileKind::implementation ||
            globals.file_kind != core::GeneratedSourceFileKind::implementation || functions.file_id.empty() ||
            functions.source_identity.id.empty() || functions.relative_path.empty() || functions.generation == 0U ||
            functions.file_id != globals.file_id || functions.source_identity != globals.source_identity ||
            functions.relative_path != globals.relative_path ||
            functions.project_revision != globals.project_revision ||
            functions.relative_path.ends_with(".h"))
            return fail(core::DiagnosticCode::conflict,
                        "Function and global output do not describe the same implementation generation",
                        "Capture both products from the same generated-file layout and project revision");
        if (functions.content.size() > request.maximum_output_bytes ||
            globals.content.size() > request.maximum_output_bytes - functions.content.size())
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Function and global implementation bytes exceed the composition output budget");
        if (functions.source_map.size() > request.maximum_map_entries ||
            globals.source_map.size() > request.maximum_map_entries - functions.source_map.size())
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Function and global source maps exceed the composition entry budget");
        if (functions.dependencies.size() > request.maximum_dependency_entries ||
            globals.dependencies.size() > request.maximum_dependency_entries - functions.dependencies.size())
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Function and global dependencies exceed the composition entry budget");
        if (functions.included_source_files.size() > request.maximum_included_file_entries ||
            globals.included_source_files.size() >
                request.maximum_included_file_entries - functions.included_source_files.size())
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Function and global include identities exceed the composition entry budget");

        const auto find_body_start = [stop](std::string_view content) -> core::Result<std::size_t> {
            std::size_t cursor{};
            while (cursor < content.size()) {
                if (stop.stop_requested())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                             "Implementation composition was cancelled"));
                const auto line_end = content.find('\n', cursor);
                const auto end = line_end == std::string_view::npos ? content.size() : line_end;
                auto line = content.substr(cursor, end - cursor);
                while (!line.empty() && (line.front() == ' ' || line.front() == '\t' || line.front() == '\r'))
                    line.remove_prefix(1U);
                if (!line.empty() && !line.starts_with("#include ") &&
                    !line.starts_with("// Generated by ReCode"))
                    return cursor;
                cursor = line_end == std::string_view::npos ? content.size() : line_end + 1U;
            }
            return content.size();
        };
        const auto function_body_start = find_body_start(functions.content);
        if (!function_body_start)
            return std::unexpected(function_body_start.error());
        const auto global_body_start = find_body_start(globals.content);
        if (!global_body_start)
            return std::unexpected(global_body_start.error());

        std::set<std::string, std::less<>> includes;
        std::size_t include_bytes{};
        const auto collect_includes = [&](std::string_view content, std::size_t body_start)
            -> core::Result<void> {
            std::size_t cursor{};
            while (cursor < body_start) {
                if (stop.stop_requested())
                    return std::unexpected(core::Error::make(core::DiagnosticCode::cancelled,
                                                             "Implementation composition was cancelled"));
                const auto line_end = content.find('\n', cursor);
                const auto end = line_end == std::string_view::npos ? body_start : std::min(line_end, body_start);
                auto line = content.substr(cursor, end - cursor);
                while (!line.empty() && (line.front() == ' ' || line.front() == '\t'))
                    line.remove_prefix(1U);
                if (line.starts_with("#include ") && !includes.contains(line)) {
                    if (includes.size() >= request.maximum_preamble_include_count ||
                        line.size() > request.maximum_preamble_include_bytes - include_bytes)
                        return std::unexpected(core::Error::make(
                            core::DiagnosticCode::resource_unavailable,
                            "Implementation include preamble exceeds its count or byte budget"));
                    includes.emplace(line);
                    include_bytes += line.size();
                }
                cursor = line_end == std::string_view::npos ? body_start : line_end + 1U;
            }
            return {};
        };
        if (const auto captured = collect_includes(functions.content, *function_body_start); !captured)
            return std::unexpected(captured.error());
        if (const auto captured = collect_includes(globals.content, *global_body_start); !captured)
            return std::unexpected(captured.error());

        std::string combined;
        const auto append = [&](std::string_view bytes) {
            if (bytes.size() > request.maximum_output_bytes - combined.size())
                return false;
            combined.append(bytes);
            return true;
        };
        if (!append("// Generated by ReCode C++23 source projection.\n"))
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated implementation preamble exceeds its output budget");
        for (const auto& include : includes) {
            if (stop.stop_requested())
                return fail(core::DiagnosticCode::cancelled, "Implementation composition was cancelled");
            if (!append(include) || !append("\n"))
                return fail(core::DiagnosticCode::resource_unavailable,
                            "Generated implementation includes exceed the output budget");
        }
        if (!includes.empty() && !append("\n"))
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated implementation preamble exceeds its output budget");
        if (!append(std::string_view{functions.content}.substr(*function_body_start)))
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated function implementation exceeds the output budget");
        if (!combined.empty() && !combined.ends_with('\n') && !append("\n"))
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated function implementation exceeds the output budget");
        const auto global_destination_line = static_cast<std::uint32_t>(std::ranges::count(combined, '\n'));
        if (!append(std::string_view{globals.content}.substr(*global_body_start)))
            return fail(core::DiagnosticCode::resource_unavailable,
                        "Generated global definitions exceed the output budget");
        const auto original_global_line = static_cast<std::uint32_t>(
            std::ranges::count(std::string_view{globals.content}.substr(0U, *global_body_start), '\n'));
        const auto line_delta = static_cast<std::int64_t>(global_destination_line) - original_global_line;
        const auto shift_line = [line_delta](std::uint32_t line) {
            return static_cast<std::uint32_t>(std::clamp<std::int64_t>(
                static_cast<std::int64_t>(line) + line_delta, 0, std::numeric_limits<std::uint32_t>::max()));
        };

        for (auto& mapping : functions.source_map) {
            mapping.file_id = functions.file_id;
            mapping.relative_path = functions.relative_path;
            mapping.file_generation = functions.generation;
        }
        for (auto& mapping : globals.source_map) {
            mapping.file_id = functions.file_id;
            mapping.relative_path = functions.relative_path;
            mapping.start_line = shift_line(mapping.start_line);
            mapping.end_line = shift_line(mapping.end_line);
            mapping.file_generation = functions.generation;
        }
        functions.content = std::move(combined);
        functions.source_map.insert(functions.source_map.end(),
                                    std::make_move_iterator(globals.source_map.begin()),
                                    std::make_move_iterator(globals.source_map.end()));
        for (auto& dependency : globals.dependencies)
            if (std::ranges::find(functions.dependencies, dependency) == functions.dependencies.end())
                functions.dependencies.push_back(std::move(dependency));
        for (auto& included : globals.included_source_files)
            if (std::ranges::find(functions.included_source_files, included) ==
                functions.included_source_files.end())
                functions.included_source_files.push_back(std::move(included));

        const auto merge_function_linkages = [&](std::vector<core::SourceMaterializationFunctionLinkage>& target,
                                                 std::vector<core::SourceMaterializationFunctionLinkage>& source)
            -> bool {
            for (auto& linkage : source) {
                const auto existing = std::ranges::find(target, linkage.function_id,
                    &core::SourceMaterializationFunctionLinkage::function_id);
                if (existing == target.end()) {
                    target.push_back(std::move(linkage));
                    continue;
                }
                if (existing->qualified_name != linkage.qualified_name || existing->link_name != linkage.link_name ||
                    existing->c_linkage != linkage.c_linkage || existing->diagnostic != linkage.diagnostic)
                    return false;
            }
            return true;
        };
        const auto merge_global_linkages = [&](std::vector<core::SourceMaterializationGlobalLinkage>& target,
                                               std::vector<core::SourceMaterializationGlobalLinkage>& source)
            -> bool {
            for (auto& linkage : source) {
                const auto existing = std::ranges::find(target, linkage.global_id,
                    &core::SourceMaterializationGlobalLinkage::global_id);
                if (existing == target.end()) {
                    target.push_back(std::move(linkage));
                    continue;
                }
                if (existing->qualified_name != linkage.qualified_name || existing->link_name != linkage.link_name ||
                    existing->diagnostic != linkage.diagnostic)
                    return false;
            }
            return true;
        };
        if (!merge_function_linkages(functions.function_linkages, globals.function_linkages) ||
            !merge_global_linkages(functions.global_linkages, globals.global_linkages))
            return fail(core::DiagnosticCode::conflict,
                        "Function and global outputs contain conflicting ABI linker identities");

        if (globals.readiness == core::SourceMaterializationReadiness::native_refresh_required ||
            functions.readiness == core::SourceMaterializationReadiness::native_refresh_required)
            functions.readiness = core::SourceMaterializationReadiness::native_refresh_required;
        else if (globals.readiness != core::SourceMaterializationReadiness::current ||
                 functions.readiness == core::SourceMaterializationReadiness::current)
            functions.readiness = globals.readiness == core::SourceMaterializationReadiness::current
                                      ? functions.readiness
                                      : core::SourceMaterializationReadiness::partial;
        if (globals.dependency_coverage != core::SourceDependencyCoverage::complete) {
            if (functions.dependency_coverage == core::SourceDependencyCoverage::complete)
                functions.dependency_coverage = core::SourceDependencyCoverage::partial;
            else if (globals.dependency_coverage == core::SourceDependencyCoverage::partial)
                functions.dependency_coverage = core::SourceDependencyCoverage::partial;
        }
        functions.content_digest = "sha256:" + core::sha256_digest_hex(functions.content);
        return functions;
    }

    [[nodiscard]] bool rewrite_zero_integer_casts_to_aggregate_types(
        std::string& source, const std::vector<std::string>& aggregate_type_spellings) const override {
        return SourceTextRewriter::rewrite_zero_integer_casts_to_aggregate_types(source, aggregate_type_spellings);
    }

    [[nodiscard]] bool rewrite_zero_assignments_to_aggregate_globals(
        std::string& source, const std::vector<std::string>& aggregate_global_spellings) const override {
        return SourceTextRewriter::rewrite_zero_assignments_to_aggregate_globals(source,
                                                                                 aggregate_global_spellings);
    }

    /// Preserves the native call-site argument shape when it disagrees with the recovered callee prototype.
    [[nodiscard]] bool rewrite_mismatched_direct_call_arities(std::string& source, std::size_t body_start,
                                                              const core::FunctionSnapshot& callee,
                                                              std::string_view source_name_alias,
                                                              bool has_aggregate_return_storage,
                                                              std::string_view return_type_spelling,
                                                              std::string_view calling_convention,
                                                              std::uint32_t observed_integer_return_width = 0U,
                                                              const std::function<bool(std::string_view)>&
                                                                  unverified_pointer_result_type = {}) const override {
        return SourceTextRewriter::rewrite_mismatched_direct_call_arities(source, body_start, callee,
                                                                          source_name_alias,
                                                                          has_aggregate_return_storage,
                                                                          return_type_spelling,
                                                                          calling_convention,
                                                                          observed_integer_return_width,
                                                                          unverified_pointer_result_type);
    }

    /// Reconstructs one-member aggregate values only at verified direct-call argument boundaries.
    [[nodiscard]] bool rewrite_direct_call_aggregate_pointer_arguments(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot& callee,
        std::string_view source_name_alias,
        std::span<const core::contracts::SourceMaterializationAggregatePointerArgument> arguments) const override {
        return SourceTextRewriter::rewrite_direct_call_aggregate_pointer_arguments(
            source, body_start, callee, source_name_alias, arguments);
    }

    /// Casts only the named receiver argument of a verified direct object-method call.
    [[nodiscard]] bool rewrite_direct_call_receiver_pointer_cast(
        std::string& source, std::size_t body_start, const core::FunctionSnapshot& callee,
        std::string_view source_name_alias, std::string_view receiver_identifier,
        std::string_view target_pointer_type) const override {
        return SourceTextRewriter::rewrite_direct_call_receiver_pointer_cast(
            source, body_start, callee, source_name_alias, receiver_identifier, target_pointer_type);
    }

    /// Normalizes the scoped-global quoting convention on one already-bounded markup token.
    [[nodiscard]] bool sanitize_scoped_msvc_global_names(
        std::string& source,
        const std::function<std::string(std::string_view)>& render_source_namespace = {}) const override {
        return SourceTextRewriter::sanitize_scoped_msvc_global_names(source, render_source_namespace);
    }

    /// Renders one file generation, including mixed declaration headers, and maps its exact emitted UTF-8 bytes.
    /// @param input Revision-pinned file layout and bounded canonical/native input closure.
    /// @param stop Cooperative cancellation signal checked while validating and between render/map phases.
    /// @return Complete or explicitly partial generated output, or a typed error for invalid/unsupported input.
    [[nodiscard]] core::Result<core::SourceMaterializationOutput>
    materialize(const core::SourceMaterializationInput& input, std::stop_token stop) const override {
        if (stop.stop_requested())
            return cancelled();
        if (input.project_id.empty() || input.file_generation == 0U || input.renderer_version == 0U)
            return invalid("Project, file generation, and renderer version are required");
        if (input.maximum_input_bytes == 0U || input.maximum_output_bytes == 0U || input.maximum_map_entries == 0U)
            return invalid("Materialization byte and map budgets must be positive");
        if (input.builtin_user_operation_names.size() > 4096U ||
            std::ranges::any_of(input.builtin_user_operation_names,
                                [](const std::string& operation) { return operation.size() > 4096U; }))
            return invalid("SLEIGH user-op names exceed the built-in declaration budget");
        if (const auto problem = core::validate_generated_source_file(input.file))
            return invalid(*problem);
        const auto output_identity = source_file_identity(input);
        if (output_identity.id.empty() || output_identity.id.size() > 4096U)
            return invalid("Materialization requires a valid generated file identity");
        for (const auto& dependency : input.dependency_files)
            if (const auto problem = core::validate_generated_source_file(dependency))
                return invalid("Invalid generated-source dependency: " + *problem);
        if (!input.paired_header_relative_path.empty()) {
            core::GeneratedSourceFile header;
            header.id = "source-materialization-paired-header";
            header.relative_path = input.paired_header_relative_path;
            header.kind = core::GeneratedSourceFileKind::header;
            if (const auto problem = core::validate_generated_source_file(header))
                return invalid("Invalid paired declaration header path: " + *problem);
        }

        const auto estimated_input_bytes = estimate_input_bytes(input, stop);
        if (!estimated_input_bytes)
            return cancelled();
        if (*estimated_input_bytes > input.maximum_input_bytes)
            return invalid("Materialization input exceeds its configured byte budget");
        if (stop.stop_requested())
            return cancelled();

        if (input.file.members.empty() && input.file.kind == core::GeneratedSourceFileKind::implementation)
            return invalid("Implementation materialization requires at least one function definition member");
        if (input.file.kind == core::GeneratedSourceFileKind::implementation &&
            std::ranges::any_of(input.file.members, [](const auto& member) {
                return member.entity_kind != core::GeneratedSourceEntityKind::function ||
                       member.role != core::GeneratedSourceEntityRole::definition;
            }))
            return invalid("Implementation files currently accept function definition members only");

        std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash, TransparentStringEqual>
            types_by_id;
        types_by_id.reserve(input.types.size());
        for (const auto& type : input.types) {
            if (stop.stop_requested())
                return cancelled();
            if (!types_by_id.emplace(type.id, std::addressof(type)).second)
                return invalid("Materialization input contains duplicate data-type identities");
        }
        std::unordered_map<std::string, const core::FunctionSnapshot*> functions_by_id;
        functions_by_id.reserve(input.functions.size());
        for (const auto& function : input.functions)
            functions_by_id.emplace(function.key.entity.value(), std::addressof(function));
        std::unordered_map<std::string, const core::SourceMaterializationFunctionArtifact*> artifacts_by_function_id;
        artifacts_by_function_id.reserve(input.function_artifacts.size());
        for (const auto& artifact : input.function_artifacts)
            if (!artifacts_by_function_id.emplace(artifact.function_id, std::addressof(artifact)).second)
                return invalid("Materialization input contains duplicate function source artifacts");
        std::unordered_map<std::string, const core::Decompilation*> decompilations_by_function_id;
        decompilations_by_function_id.reserve(input.decompilations.size());
        for (const auto& decompilation : input.decompilations)
            decompilations_by_function_id.emplace(decompilation.function.entity.value(),
                                                  std::addressof(decompilation));

        std::vector<core::GeneratedSourceFile> generated_source_files = input.generated_source_files;
        if (input.file.kind == core::GeneratedSourceFileKind::header &&
            std::ranges::none_of(generated_source_files, [&](const auto& file) { return file.id == input.file.id; })) {
            generated_source_files.push_back(input.file);
        }
        for (const auto& dependency : input.dependency_files) {
            if (dependency.kind != core::GeneratedSourceFileKind::header)
                continue;
            const auto same_identity = std::ranges::find(generated_source_files, dependency.id,
                                                          &core::GeneratedSourceFile::id);
            if (same_identity != generated_source_files.end())
                continue;
            if (std::ranges::any_of(generated_source_files, [&](const auto& existing) {
                    return existing.relative_path == dependency.relative_path;
                }))
                return invalid("Materialization dependencies assign multiple identities to one source path");
            generated_source_files.push_back(dependency);
        }
        std::unordered_set<std::string> source_file_ids;
        std::unordered_set<std::string> validated_source_paths;
        for (const auto& file : generated_source_files) {
            const auto path = std::filesystem::path{file.relative_path}.generic_string();
            if (file.id.empty() || path.empty() || !source_file_ids.emplace(file.id).second ||
                !validated_source_paths.emplace(path).second)
                return invalid("Materialization input contains duplicate or incomplete generated source files");
            if (file.kind != core::GeneratedSourceFileKind::header)
                return invalid("Type dependency input contains a non-header generated source file");
            auto header = file;
            header.relative_path = path;
            if (const auto problem = core::validate_generated_source_file(header))
                return invalid("Invalid generated source file in type dependency input: " + *problem);
        }
        auto type_source_paths = GeneratedSourceTextBuilder::index_type_source_paths(generated_source_files);
        for (auto& [type_id, path] : type_source_paths) {
            static_cast<void>(type_id);
            path = std::filesystem::path{path}.generic_string();
        }
        // Function headers can contain native pointer spellings whose type ID was not recovered (for example,
        // `_EXCEPTION_POINTERS*`). Build a compact name index from this materialization's bounded type closure so
        // the header can include the declaring file without querying or scanning project state per function.
        std::vector<const core::DataTypeDescriptor*> source_name_types;
        source_name_types.reserve(input.types.size());
        for (const auto& type : input.types)
            if (type_source_paths.contains(type.id))
                source_name_types.push_back(std::addressof(type));
        std::ranges::sort(source_name_types, [](const auto* left, const auto* right) {
            return std::tie(left->name, left->namespace_name, left->id) <
                   std::tie(right->name, right->namespace_name, right->id);
        });
        const auto dependency_plan = GeneratedSourceTextBuilder::index_cyclic_type_dependencies(
            generated_source_files, input.types, type_source_paths);
        const auto find_type = [&types_by_id](std::string_view id) -> const core::DataTypeDescriptor* {
            const auto found = types_by_id.find(id);
            return found == types_by_id.end() ? nullptr : found->second;
        };
        const auto find_type_source_path = [&type_source_paths](std::string_view id) -> std::optional<std::string> {
            const auto found = type_source_paths.find(std::string{id});
            return found == type_source_paths.end() ? std::nullopt : std::optional<std::string>{found->second};
        };
        // Names are assigned and de-duplicated when project entities are committed. Materialization must render
        // those persisted spellings directly so generated declarations and SQLite remain in lockstep.
        const TypeRendering::SourceNamespaceNameRenderer render_namespace =
            [](std::string_view name_space) { return TypeRendering::source_namespace_name(name_space); };
        auto source_type_names = std::make_shared<std::unordered_map<std::string, std::string>>(
            TypeRendering::index_source_type_names(input.types));
        for (const auto& [type_id, source_name] : input.source_type_names_by_id)
            source_type_names->insert_or_assign(type_id, source_name);
        std::set<std::pair<std::string, std::uint64_t>> string_addresses;
        for (const auto& address : input.string_data_addresses)
            string_addresses.emplace(address.space, address.offset);
        std::map<std::string, std::string, std::less<>> spelling_cache;
        auto omitted_header_dependencies = dependency_plan.omitted_dependencies;
        for (const auto& [owner_path, omitted_paths] : input.omitted_header_dependencies) {
            auto& merged = omitted_header_dependencies[std::filesystem::path{owner_path}.generic_string()];
            for (const auto& omitted_path : omitted_paths)
                merged.emplace(std::filesystem::path{omitted_path}.generic_string());
        }
        GeneratedSourceTextContext render_context{
            .generated_source_files = generated_source_files,
            .target_pointer_size = input.target_pointer_size,
            .target_wchar_size = input.target_wchar_size,
            .builtin_user_operation_names = input.builtin_user_operation_names,
            .type_source_paths_by_id = type_source_paths,
            .omitted_header_dependencies = std::move(omitted_header_dependencies),
            .cyclic_header_component_by_path = &dependency_plan.cyclic_header_component_by_path,
            .source_namespace_name = render_namespace,
            .find_type = find_type,
            .find_type_source_path = find_type_source_path,
        };
        const auto current_path = std::filesystem::path{input.file.relative_path}.generic_string();
        std::vector<core::DataTypeDescriptor> current_owner_types;
        current_owner_types.reserve(input.file.members.size());
        for (const auto& member : input.file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::data_type ||
                member.role != core::GeneratedSourceEntityRole::declaration)
                continue;
            if (const auto* type = find_type(member.entity_id))
                current_owner_types.push_back(*type);
        }
        const auto inlined_cycle_type_ids = GeneratedSourceTextBuilder::cycle_inline_type_ids(
            current_owner_types, current_path, render_context);
        const std::unordered_set<std::string> inlined_cycle_types(inlined_cycle_type_ids.begin(),
                                                                  inlined_cycle_type_ids.end());
        const auto is_omitted_type_header = [&type_source_paths, &render_context,
                                             &current_path](const core::DataTypeDescriptor& type) {
            const auto path = type_source_paths.find(type.id);
            if (path == type_source_paths.end())
                return false;
            const auto owner = render_context.omitted_header_dependencies.find(current_path);
            return owner != render_context.omitted_header_dependencies.end() && owner->second.contains(path->second);
        };
        const TypeRendering::SourceTypeNameRenderer render_type_name =
            [source_type_names, &is_omitted_type_header, &inlined_cycle_types](
                const core::DataTypeDescriptor& type) {
                if (type.kind == core::DataTypeKind::unknown && is_omitted_type_header(type) &&
                    !TypeRendering::has_intrinsic_source_spelling(type) &&
                    !inlined_cycle_types.contains(type.id)) {
                    // Unknown imported scalars use unsigned fixed-width aliases in their owner header. Reuse the
                    // same underlying representation when cycle breaking removes that header's include edge and
                    // this declaration is not inlined beside a by-value field that needs its recovered alias.
                    const auto byte_width = std::clamp<std::uint64_t>(type.size, 1U, 8U);
                    return "::std::uint" + std::to_string(byte_width * 8U) + "_t";
                }
                const auto found = source_type_names->find(type.id);
                return found == source_type_names->end() ? TypeRendering::source_name(type) : found->second;
            };
        const auto omitted_alias_target = [&find_type, &type_source_paths, &render_context,
                                           &current_path](std::string_view id)
            -> std::optional<std::string> {
            const auto* type = find_type(id);
            if (!type || type->kind != core::DataTypeKind::typedef_type || type->element_type.empty())
                return std::nullopt;
            const auto path = type_source_paths.find(type->id);
            const auto omitted_owner = render_context.omitted_header_dependencies.find(current_path);
            const bool omitted_dependency =
                path == type_source_paths.end() ||
                (omitted_owner != render_context.omitted_header_dependencies.end() &&
                 omitted_owner->second.contains(path->second));
            if (!omitted_dependency)
                return std::nullopt;
            return type->element_type;
        };
        const auto resolve_omitted_aliases = [&omitted_alias_target](std::string_view id) {
            std::set<std::string> visited;
            auto resolved = std::string{id};
            while (visited.emplace(resolved).second) {
                const auto target = omitted_alias_target(resolved);
                if (!target)
                    break;
                resolved = *target;
            }
            return resolved;
        };
        const auto find_rendered_type = [&find_type, &resolve_omitted_aliases](std::string_view id) {
            return find_type(resolve_omitted_aliases(id));
        };
        render_context.source_type_name = render_type_name;
        render_context.source_type_spelling =
            [&find_rendered_type, &spelling_cache, render_namespace, render_type_name,
             &resolve_omitted_aliases, target_pointer_size = render_context.target_pointer_size](std::string_view id) {
                return TypeRendering::source_spelling(id, find_rendered_type, spelling_cache,
                                                       render_namespace, render_type_name, target_pointer_size);
            };
        // Artifact signatures can retain a host-safe emitted type spelling while the indexed function snapshot
        // retains the original analysis type ID. Resolve only those bounded signature/variable roots back through
        // this file's already-loaded type closure so final-byte member mapping uses stable descriptor identities.
        std::unordered_set<std::string> unresolved_member_type_spellings;
        const auto collect_member_type_root = [&](std::string_view identity) {
            if (!identity.empty() && find_type(identity) == nullptr)
                unresolved_member_type_spellings.emplace(identity);
        };
        for (const auto& function : input.functions) {
            if (function.signature) {
                collect_member_type_root(function.signature->return_type.value());
                for (const auto& parameter : function.signature->parameters)
                    collect_member_type_root(parameter.type.value());
            }
            for (const auto& variable : function.variables)
                collect_member_type_root(variable.type.value());
        }
        for (const auto& artifact : input.function_artifacts)
            if (artifact.signature) {
                collect_member_type_root(artifact.signature->return_type.value());
                for (const auto& parameter : artifact.signature->parameters)
                    collect_member_type_root(parameter.type.value());
            }
        std::unordered_map<std::string, std::string> member_type_ids_by_source_spelling;
        std::unordered_set<std::string> ambiguous_member_type_spellings;
        if (!unresolved_member_type_spellings.empty()) {
            member_type_ids_by_source_spelling.reserve(unresolved_member_type_spellings.size());
            const auto add_member_type_spelling = [&](std::string spelling, std::string_view type_id) {
                if (!unresolved_member_type_spellings.contains(spelling) ||
                    ambiguous_member_type_spellings.contains(spelling))
                    return;
                const auto [known, inserted] =
                    member_type_ids_by_source_spelling.emplace(std::move(spelling), std::string{type_id});
                if (!inserted && known->second != type_id) {
                    ambiguous_member_type_spellings.emplace(known->first);
                    member_type_ids_by_source_spelling.erase(known);
                }
            };
            for (const auto& type : input.types) {
                auto spelling = render_context.source_type_spelling(type.id);
                const auto separator = spelling.rfind("::");
                const auto unqualified = separator == std::string::npos ? spelling : spelling.substr(separator + 2U);
                add_member_type_spelling(std::move(spelling), type.id);
                if (!unqualified.empty())
                    add_member_type_spelling(unqualified, type.id);
            }
        }
        const auto member_mapping_type_id = [&find_type, &member_type_ids_by_source_spelling](std::string_view id) {
            if (find_type(id) != nullptr)
                return std::string{id};
            const auto mapped = member_type_ids_by_source_spelling.find(std::string{id});
            return mapped == member_type_ids_by_source_spelling.end() ? std::string{id} : mapped->second;
        };
        render_context.member_mapping_type_id = member_mapping_type_id;
        render_context.source_type_declaration =
            [&find_rendered_type, render_namespace, render_type_name,
             &resolve_omitted_aliases, target_pointer_size = render_context.target_pointer_size](
                std::string_view id, std::string declarator) {
                return TypeRendering::source_declaration(id, std::move(declarator), find_rendered_type,
                                                          render_namespace, render_type_name, target_pointer_size);
            };
        render_context.find_type_source_path_by_source_name =
            [&source_name_types, &type_source_paths](std::string_view spelling) -> std::optional<std::string> {
                const auto separator = spelling.rfind("::");
                const auto name_space = separator == std::string_view::npos ? std::string_view{}
                                                                            : spelling.substr(0U, separator);
                const auto name = separator == std::string_view::npos ? spelling : spelling.substr(separator + 2U);
                if (name.empty())
                    return std::nullopt;
                const auto owning_path = [&type_source_paths](const core::DataTypeDescriptor* type)
                    -> std::optional<std::string> {
                    if (type == nullptr)
                        return std::nullopt;
                    const auto path = type_source_paths.find(type->id);
                    return path == type_source_paths.end() ? std::nullopt
                                                           : std::optional<std::string>{path->second};
                };
                const auto select_exact_owner = [&](auto first, auto last)
                    -> std::optional<std::string> {
                    // Imported archives can repeat a global forward-only descriptor in several type groups.
                    // Prefer the sole complete declaration so an unresolved source spelling still depends on the
                    // header that owns the actual C++ type. If several complete same-scope types remain, preserve
                    // the ambiguity rather than selecting an unrelated declaration by iteration order.
                    std::vector<const core::DataTypeDescriptor*> complete_types;
                    for (auto candidate = first; candidate != last; ++candidate) {
                        const auto* type = *candidate;
                        const bool complete_aggregate =
                            (type->kind == core::DataTypeKind::structure && !type->fields.empty()) ||
                            (type->kind == core::DataTypeKind::enumeration && !type->enum_values.empty());
                        if (!complete_aggregate || !owning_path(type))
                            continue;
                        complete_types.push_back(type);
                    }
                    if (!complete_types.empty()) {
                        // Global GZF shards can repeat an equivalent complete imported type also emitted by its
                        // source module header. Prefer the global shard when those declarations have the same
                        // recoverable layout; it is the canonical dependency used by neighboring decompiled code.
                        const auto same_layout = [](const core::DataTypeDescriptor& left,
                                                    const core::DataTypeDescriptor& right) {
                            if (left.kind != right.kind || left.size != right.size ||
                                left.alignment != right.alignment || left.fields.size() != right.fields.size() ||
                                left.enum_values.size() != right.enum_values.size())
                                return false;
                            for (std::size_t index{}; index < left.fields.size(); ++index) {
                                const auto& a = left.fields[index];
                                const auto& b = right.fields[index];
                                if (a.name != b.name || a.offset != b.offset || a.length != b.length ||
                                    a.bit_offset != b.bit_offset || a.bit_size != b.bit_size ||
                                    a.ordinal != b.ordinal)
                                    return false;
                            }
                            for (std::size_t index{}; index < left.enum_values.size(); ++index) {
                                const auto& a = left.enum_values[index];
                                const auto& b = right.enum_values[index];
                                if (a.name != b.name || a.value != b.value)
                                    return false;
                            }
                            return true;
                        };
                        const auto equivalent = std::ranges::all_of(
                            complete_types, [&](const auto* candidate) {
                                return same_layout(*complete_types.front(), *candidate);
                            });
                        if (complete_types.size() == 1U || equivalent) {
                            const core::DataTypeDescriptor* selected = complete_types.front();
                            std::optional<std::string> selected_global_path;
                            for (const auto* candidate : complete_types) {
                                const auto path = owning_path(candidate);
                                if (!path || !path->starts_with("types/ghidra/_global/part_"))
                                    continue;
                                if (selected_global_path)
                                    return std::nullopt;
                                selected = candidate;
                                selected_global_path = path;
                            }
                            if (selected_global_path)
                                return selected_global_path;
                            return owning_path(selected);
                        }
                        return std::nullopt;
                    }

                    const core::DataTypeDescriptor* sole_file_backed_type = nullptr;
                    for (auto candidate = first; candidate != last; ++candidate) {
                        if (!owning_path(*candidate))
                            continue;
                        if (sole_file_backed_type != nullptr)
                            return std::nullopt;
                        sole_file_backed_type = *candidate;
                    }
                    return owning_path(sole_file_backed_type);
                };
                const auto exact = std::lower_bound(
                    source_name_types.begin(), source_name_types.end(), std::pair{name, name_space},
                    [](const core::DataTypeDescriptor* type, const auto& key) {
                        return std::tuple{std::string_view{type->name}, std::string_view{type->namespace_name}} <
                               std::tuple{key.first, key.second};
                    });
                if (exact != source_name_types.end() && (*exact)->name == name &&
                    (*exact)->namespace_name == name_space) {
                    const auto exact_end = std::ranges::find_if(exact, source_name_types.end(), [&](const auto* type) {
                        return type->name != name || type->namespace_name != name_space;
                    });
                    return select_exact_owner(exact, exact_end);
                }
                if (!name_space.empty())
                    return std::nullopt;

                // Preserve the backend's exact-global-first lookup. If there is no global declaration, an
                // unqualified fallback is safe only when one file-backed type owns that source spelling.
                const auto by_name = std::ranges::lower_bound(
                    source_name_types, name, {}, [](const core::DataTypeDescriptor* type) -> std::string_view {
                        return type->name;
                    });
                if (by_name == source_name_types.end() || (*by_name)->name != name)
                    return std::nullopt;
                const auto next = std::next(by_name);
                if (next != source_name_types.end() && (*next)->name == name)
                    return std::nullopt;
                const auto path = type_source_paths.find((*by_name)->id);
                return path == type_source_paths.end() ? std::nullopt : std::optional<std::string>{path->second};
            };
        render_context.is_string_data_at_address = [&string_addresses](std::string_view space,
                                                                       std::uint64_t address) {
            return string_addresses.contains(std::pair{std::string{space}, address});
        };

        core::SourceMaterializedFile output_file;
        output_file.file_id = input.file.id;
        output_file.source_identity = output_identity;
        output_file.relative_path = input.file.relative_path;
        output_file.file_kind = input.file.kind;
        output_file.generation = input.file_generation;
        output_file.project_revision = input.project_revision;
        core::SourceMaterializationOutput output;
        std::string global_definition_content;
        std::vector<core::SourceMapEntry> global_definition_map;
        std::vector<core::SourceMaterializationGlobalLinkageRequest> global_linkage_requests;

        if (input.file.kind == core::GeneratedSourceFileKind::header) {
            const auto rendered = render_generated_source_header(input, render_context, stop);
            if (!rendered)
                return std::unexpected(rendered.error());
            if (!rendered->native_refresh_entities.empty()) {
                output.readiness = core::SourceMaterializationReadiness::native_refresh_required;
                output.native_refresh_entities = rendered->native_refresh_entities;
                output.diagnostics = rendered->diagnostics;
                return output;
            }
            output_file.content = rendered->content;
            output_file.source_map = rendered->map;
            global_definition_content = rendered->global_definition_content;
            global_definition_map = rendered->global_definition_map;
            global_linkage_requests = rendered->global_linkage_requests;
            output.diagnostics = rendered->diagnostics;
            output.global_initializers = rendered->global_initializers;
            if (std::ranges::any_of(output.global_initializers, [](const auto& plan) { return !plan.complete; }))
                output.readiness = core::SourceMaterializationReadiness::partial;
        } else {
            const auto rendered = render_function_implementation(input, render_context, stop);
            if (!rendered)
                return std::unexpected(rendered.error());
            output_file.content = rendered->content;
            output_file.source_map = rendered->map;
            output.readiness = core::SourceMaterializationReadiness::partial;
            output.diagnostics = rendered->diagnostics;
            if (!rendered->native_refresh_entities.empty()) {
                output.readiness = core::SourceMaterializationReadiness::native_refresh_required;
                output.native_refresh_entities = rendered->native_refresh_entities;
                return output;
            }
        }

        if (output_file.content.size() > input.maximum_output_bytes)
            return invalid("Generated source exceeds its configured byte budget");
        if (output_file.source_map.size() > input.maximum_map_entries)
            return invalid("Generated source map exceeds its configured entry budget");
        if (input.file.kind == core::GeneratedSourceFileKind::implementation &&
            core::generated_source_file_generates_masm(input.file) && input.file.members.size() <= 9000U) {
            for (const auto& member : input.file.members) {
                if (member.entity_kind != core::GeneratedSourceEntityKind::function ||
                    member.role != core::GeneratedSourceEntityRole::definition)
                    continue;
                const auto function = functions_by_id.find(member.entity_id);
                const auto artifact = artifacts_by_function_id.find(member.entity_id);
                const auto decompilation = decompilations_by_function_id.find(member.entity_id);
                // Function source rendering prefers the canonical snapshot signature, then the artifact signature,
                // then the decompilation's recovered signature. Resolve linkage from that same effective signature
                // so MASM cannot decorate a different ABI than the C++ declaration emitted beside it.
                const auto* signature =
                    function != functions_by_id.end() && function->second->signature
                        ? std::addressof(*function->second->signature)
                    : artifact != artifacts_by_function_id.end() && artifact->second->signature
                        ? std::addressof(*artifact->second->signature)
                    : decompilation != decompilations_by_function_id.end() &&
                              decompilation->second->recovered_signature
                        ? std::addressof(*decompilation->second->recovered_signature)
                        : nullptr;
                const bool c_linkage = artifact != artifacts_by_function_id.end() && artifact->second->c_linkage;
                std::string qualified_name;
                if (artifact != artifacts_by_function_id.end())
                    qualified_name = artifact->second->emitted_qualified_name;
                if (qualified_name.empty() && function != functions_by_id.end()) {
                    const auto name_space = artifact != artifacts_by_function_id.end() &&
                                                    !artifact->second->resolved_namespace.empty()
                                                ? std::string_view{artifact->second->resolved_namespace}
                                                : std::string_view{function->second->namespace_name};
                    qualified_name = TypeRendering::source_qualified_function_name(function->second->name,
                                                                                   name_space);
                }
                const auto linkage = resolve_function_linkage(
                    core::SourceMaterializationFunctionLinkageRequest{member.entity_id, qualified_name,
                                                                      c_linkage, signature},
                    input.types);
                if (linkage) {
                    output_file.function_linkages.push_back(*linkage);
                } else {
                    output_file.function_linkages.push_back(core::SourceMaterializationFunctionLinkage{
                        member.entity_id, std::move(qualified_name), {}, c_linkage,
                        linkage.error().message});
                }
            }
        }
        output_file.content_digest = content_digest(output_file.content);
        auto dependencies = source_entity_dependencies(input);
        output_file.dependencies = dependencies.dependencies;
        output_file.dependency_coverage = dependencies.coverage;
        bool include_coverage_complete{true};
        output_file.included_source_files = included_source_files(output_file.content, input, generated_source_files,
                                                                  include_coverage_complete);
        if (!include_coverage_complete && output_file.dependency_coverage == core::SourceDependencyCoverage::complete)
            output_file.dependency_coverage = core::SourceDependencyCoverage::partial;
        output.files.push_back(std::move(output_file));
        const auto definition_path = core::generated_global_definition_relative_path(input.file.relative_path);
        if (!global_definition_content.empty() && !definition_path.empty()) {
            if (global_definition_content.size() > input.maximum_output_bytes)
                return invalid("Generated global-definition source exceeds its configured byte budget");
            if (global_definition_map.size() > input.maximum_map_entries)
                return invalid("Generated global-definition source map exceeds its configured entry budget");
            core::SourceMaterializedFile definition_file;
            definition_file.source_identity = core::generated_source_file_identity(definition_path.generic_string());
            definition_file.file_id = definition_file.source_identity.id;
            definition_file.relative_path = definition_path.generic_string();
            definition_file.file_kind = core::GeneratedSourceFileKind::implementation;
            definition_file.generation = input.file_generation;
            definition_file.project_revision = input.project_revision;
            definition_file.content = std::move(global_definition_content);
            definition_file.content_digest = content_digest(definition_file.content);
            definition_file.readiness = output.readiness;
            definition_file.dependency_coverage = dependencies.coverage;
            definition_file.dependencies = std::move(dependencies.dependencies);
            definition_file.source_map = std::move(global_definition_map);
            for (const auto& linkage_request : global_linkage_requests) {
                const auto linkage = resolve_global_linkage(linkage_request, input.types);
                if (linkage) {
                    definition_file.global_linkages.push_back(*linkage);
                } else {
                    definition_file.global_linkages.push_back(core::SourceMaterializationGlobalLinkage{
                        linkage_request.global_id, linkage_request.qualified_name, {}, linkage.error().message});
                    if (output.diagnostics.size() < 256U)
                        output.diagnostics.push_back("Unable to resolve global linker identity for " +
                                                     linkage_request.global_id + ": " + linkage.error().message);
                    output.readiness = core::SourceMaterializationReadiness::partial;
                }
            }
            bool definition_includes_complete{true};
            definition_file.included_source_files = included_source_files(
                definition_file.content, input, generated_source_files, definition_includes_complete);
            const core::SourceFileIdentity declaration_identity{input.file.id};
            if (std::ranges::find(definition_file.included_source_files, declaration_identity) ==
                definition_file.included_source_files.end())
                definition_file.included_source_files.push_back(declaration_identity);
            if (!definition_includes_complete &&
                definition_file.dependency_coverage == core::SourceDependencyCoverage::complete)
                definition_file.dependency_coverage = core::SourceDependencyCoverage::partial;
            output.files.push_back(std::move(definition_file));
        }
        return output;
    }

private:
    /// Enables allocation-free lookups when a descriptor reference is already a source-backed string view.
    struct TransparentStringHash final {
        using is_transparent = void;
        [[nodiscard]] std::size_t operator()(std::string_view value) const noexcept {
            return std::hash<std::string_view>{}(value);
        }
    };

    /// Compares owned service keys against borrowed query views without allocating a temporary string.
    struct TransparentStringEqual final {
        using is_transparent = void;
        [[nodiscard]] bool operator()(std::string_view left, std::string_view right) const noexcept {
            return left == right;
        }
    };

    struct FunctionRenderResult final {
        std::string content;
        std::string global_definition_content;
        std::vector<core::SourceMapEntry> map;
        std::vector<core::SourceMapEntry> global_definition_map;
        std::vector<core::SourceMaterializationGlobalLinkageRequest> global_linkage_requests;
        std::vector<std::string> native_refresh_entities;
        std::vector<std::string> diagnostics;
        std::vector<core::SourceMaterializationGlobalInitializerPlan> global_initializers;
    };

    struct NativeTypeSpellings final {
        std::vector<std::pair<std::string, std::string>> values;
        core::NamespacePathMappingIndex namespace_paths;
        bool truncated{};
    };

    struct NativeTypeSpellingCandidate final {
        std::string source_name;
        std::size_t namespace_priority{};
        bool requires_rewrite{};
        bool ambiguous{};
    };

    /// Builds aliases only for native type names changed by C++ source-name normalization.
    /// The selected per-file type closure and 8,192-name cap bound the scan and retained memory.
    [[nodiscard]] static NativeTypeSpellings native_type_spellings(
        std::span<const core::DataTypeDescriptor> types, const GeneratedSourceTextContext& context,
        std::optional<std::string_view> preferred_namespace) {
        constexpr std::size_t maximum_spellings = 8192U;
        std::unordered_map<std::string, NativeTypeSpellingCandidate> spellings_by_native_name;
        std::unordered_map<std::string, std::string> namespaces_by_native_path;
        std::unordered_set<std::string> ambiguous_namespaces;
        spellings_by_native_name.reserve(std::min(maximum_spellings, types.size()));
        namespaces_by_native_path.reserve(std::min(maximum_spellings, types.size()));
        const auto add = [&](std::string_view native_name, std::string_view source_name,
                             std::size_t namespace_priority, bool requires_rewrite) {
            if (native_name.empty() || source_name.empty() || native_name == source_name ||
                namespace_priority == 0U ||
                native_name.find("::") != std::string_view::npos ||
                (std::isalpha(static_cast<unsigned char>(native_name.front())) == 0 && native_name.front() != '_'))
                return;
            for (const auto character : native_name)
                if (std::isalnum(static_cast<unsigned char>(character)) == 0 && character != '_')
                    return;
            const auto [position, inserted] = spellings_by_native_name.emplace(
                std::string{native_name},
                NativeTypeSpellingCandidate{std::string{source_name}, namespace_priority, requires_rewrite});
            if (inserted)
                return;
            auto& candidate = position->second;
            if (namespace_priority > candidate.namespace_priority) {
                const auto any_rewrite_required = candidate.requires_rewrite || requires_rewrite;
                candidate = NativeTypeSpellingCandidate{std::string{source_name}, namespace_priority,
                                                        any_rewrite_required};
            } else if (namespace_priority == candidate.namespace_priority && candidate.source_name != source_name) {
                candidate.ambiguous = true;
            } else {
                // Keep evidence that the unqualified native spelling also names a colliding type in
                // another namespace, even when the winning in-scope type keeps its original spelling.
                candidate.requires_rewrite = candidate.requires_rewrite || requires_rewrite;
            }
        };

        NativeTypeSpellings result;
        for (const auto& type : types) {
            if (type.kind == core::DataTypeKind::pointer || type.kind == core::DataTypeKind::array)
                continue;
            const auto emitted_name = GeneratedSourceTextBuilder::source_type_name(context, type);
            if (emitted_name.empty())
                continue;
            const auto emitted_namespace = context.source_namespace_name
                                               ? context.source_namespace_name(type.namespace_name)
                                               : TypeRendering::source_namespace_name(type.namespace_name);
            if (!type.namespace_name.empty() && emitted_namespace != type.namespace_name &&
                !ambiguous_namespaces.contains(type.namespace_name)) {
                const auto [position, inserted] =
                    namespaces_by_native_path.emplace(type.namespace_name, emitted_namespace);
                if (!inserted && position->second != emitted_namespace) {
                    namespaces_by_native_path.erase(position);
                    ambiguous_namespaces.emplace(type.namespace_name);
                }
            }
            const auto qualified_name = emitted_namespace.empty()
                                            ? "::" + emitted_name
                                            : "::" + emitted_namespace + "::" + emitted_name;
            std::size_t namespace_priority{};
            if (preferred_namespace) {
                if (type.namespace_name == *preferred_namespace)
                    namespace_priority = std::numeric_limits<std::size_t>::max();
                else if (!type.namespace_name.empty() &&
                         core::namespace_path_is_within(*preferred_namespace, type.namespace_name))
                    namespace_priority = type.namespace_name.size() + 1U;
                else if (type.namespace_name.empty())
                    namespace_priority = 1U;
            } else if (type.namespace_name.empty()) {
                namespace_priority = 1U;
            }
            const auto add_name_family = [&](std::string_view name) {
                if (name.empty() || (name.front() != '_' && !TypeRendering::is_host_global_type_name(name)))
                    return;
                if (namespace_priority == 0U)
                    return;
                // Keep the nearest in-scope type as the spelling when a lower-priority namespace has a
                // host-collision alias. A rewrite is needed only if at least one candidate was renamed.
                add(name, qualified_name, namespace_priority, name != emitted_name);
                auto shortened = std::string{name};
                for (std::size_t removed{}; removed < 2U && shortened.ends_with('_'); ++removed) {
                    shortened.pop_back();
                    add(shortened, qualified_name, namespace_priority, shortened != emitted_name);
                }
                if (emitted_name.starts_with(name) && emitted_name.size() > name.size()) {
                    const auto suffix = std::string_view{emitted_name}.substr(name.size());
                    if (std::ranges::all_of(suffix, [](char character) { return character == '_'; }))
                        for (std::size_t length = name.size() + 1U; length < emitted_name.size(); ++length)
                            add(std::string_view{emitted_name}.substr(0U, length), qualified_name,
                                namespace_priority, std::string_view{emitted_name}.substr(0U, length) != emitted_name);
                }
            };
            add_name_family(type.name);
            if (!type.source_name.empty() && type.source_name != type.name)
                add_name_family(type.source_name);
            if (spellings_by_native_name.size() >= maximum_spellings ||
                namespaces_by_native_path.size() >= maximum_spellings) {
                result.truncated = true;
                break;
            }
        }

        result.values.reserve(spellings_by_native_name.size());
        for (auto& [native_name, candidate] : spellings_by_native_name)
            if (!candidate.ambiguous && candidate.requires_rewrite)
                result.values.emplace_back(std::move(native_name), std::move(candidate.source_name));
        result.namespace_paths.current_by_original = std::move(namespaces_by_native_path);
        std::ranges::sort(result.values, {}, &std::pair<std::string, std::string>::first);
        return result;
    }

    /// Holds one deduplicated semantic dependency set and its extraction certainty.
    struct SourceDependencyCollection final {
        /// Stable semantic edges contributed by structured declarations and native function snapshots.
        std::vector<core::SourceEntityDependency> dependencies;
        /// Certainty used by the persistent source-file index to distinguish empty from incomplete results.
        core::SourceDependencyCoverage coverage{core::SourceDependencyCoverage::complete};
    };

    [[nodiscard]] static core::Result<core::SourceMaterializationOutput> invalid(std::string message) {
        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument, std::move(message), {}});
    }

    [[nodiscard]] static core::Result<core::SourceMaterializationOutput> cancelled() {
        return std::unexpected(core::Error{core::DiagnosticCode::cancelled, "Source materialization was cancelled",
                                           "Retry with a current bounded input snapshot"});
    }

    [[nodiscard]] static std::optional<std::uint64_t>
    estimate_input_bytes(const core::SourceMaterializationInput& input, std::stop_token stop) {
        std::uint64_t bytes{};
        const auto add = [&bytes](std::uint64_t size) {
            bytes = size > std::numeric_limits<std::uint64_t>::max() - bytes ? std::numeric_limits<std::uint64_t>::max()
                                                                             : bytes + size;
        };
        add(sizeof(input));
        add(input.project_id.size());
        for (const auto& operation : input.builtin_user_operation_names)
            add(operation.size());
        add(input.file.id.size());
        add(input.file.relative_path.size());
        for (const auto& member : input.file.members) {
            add(sizeof(member));
            add(member.entity_id.size());
        }
        for (const auto& namespace_name : input.file.namespace_order)
            add(namespace_name.size());
        add(input.paired_header_relative_path.size());
        for (const auto& file : input.dependency_files) {
            add(sizeof(file));
            add(file.id.size());
            add(file.relative_path.size());
        }
        std::size_t item_index{};
        for (const auto& type : input.types) {
            if ((item_index++ & 0xffU) == 0U && stop.stop_requested())
                return std::nullopt;
            add(sizeof(type));
            add(type.id.size());
            add(type.name.size());
            add(type.source_name.size());
            add(type.namespace_name.size());
            add(type.declaration.size());
            add(type.comment.size());
            add(type.element_type.size());
            if (type.function_signature) {
                add(sizeof(*type.function_signature));
                add(type.function_signature->return_type.size());
                add(type.function_signature->calling_convention.size());
                add(type.function_signature->return_storage.size());
                for (const auto& parameter : type.function_signature->parameters) {
                    add(sizeof(parameter));
                    add(parameter.id.size());
                    add(parameter.name.size());
                    add(parameter.type_id.size());
                    add(parameter.storage.size());
                    add(parameter.comment.size());
                }
            }
            for (const auto& field : type.fields) {
                add(sizeof(field));
                add(field.id.size());
                add(field.name.size());
                add(field.type_id.size());
                add(field.comment.size());
            }
            for (const auto& value : type.enum_values) {
                add(sizeof(value));
                add(value.id.size());
                add(value.name.size());
                add(value.comment.size());
            }
        }
        for (const auto& file : input.generated_source_files) {
            add(sizeof(file));
            add(file.id.size());
            add(file.relative_path.size());
            for (const auto& member : file.members) {
                add(sizeof(member));
                add(member.entity_id.size());
            }
        }
        for (const auto& global : input.globals) {
            if ((item_index++ & 0xffU) == 0U && stop.stop_requested())
                return std::nullopt;
            add(sizeof(global));
            add(global.id.size());
            add(global.name.size());
            add(global.type_id.size());
            add(global.space.size());
            add(global.namespace_name.size());
        }
        for (const auto& initializer : input.global_initializers) {
            if ((item_index++ & 0xffU) == 0U && stop.stop_requested())
                return std::nullopt;
            add(sizeof(initializer));
            add(initializer.global_id.size());
            add(initializer.bytes.size());
            add(initializer.pointer_targets.size() * sizeof(core::SourceMaterializationPointerTarget));
            for (const auto& target : initializer.pointer_targets) {
                add(target.target_id.size());
                add(target.target_expression.size());
                add(target.declaration_header_path.size());
                add(target.target_space.size());
            }
            for (const auto& diagnostic : initializer.diagnostics)
                add(diagnostic.size());
        }
        for (const auto& function : input.functions) {
            if ((item_index++ & 0xffU) == 0U && stop.stop_requested())
                return std::nullopt;
            add(sizeof(function));
            add(function.key.entity.value().size());
            add(function.name.size());
            add(function.source_name.size());
            add(function.namespace_name.size());
            for (const auto& variable : function.variables) {
                add(sizeof(variable));
                add(variable.id.value().size());
                add(variable.name.size());
            }
        }
        for (const auto& decompilation : input.decompilations) {
            if ((item_index++ & 0xffU) == 0U && stop.stop_requested())
                return std::nullopt;
            add(sizeof(decompilation));
            add(decompilation.function.entity.value().size());
            add(decompilation.c_source.size());
            add(decompilation.high_pcode.size());
            add(decompilation.control_flow_text.size());
            for (const auto& node : decompilation.markup_nodes) {
                add(sizeof(node));
                add(node.element.size());
                add(node.content.size());
            }
        }
        for (const auto& artifact : input.function_artifacts) {
            if ((item_index++ & 0xffU) == 0U && stop.stop_requested())
                return std::nullopt;
            add(sizeof(artifact));
            add(artifact.function_id.size());
            add(artifact.source.size());
            add(artifact.resolved_namespace.size());
            add(artifact.emitted_qualified_name.size());
            if (artifact.signature) {
                add(sizeof(*artifact.signature));
                add(artifact.signature->comment.size());
                add(artifact.signature->return_storage.size());
                for (const auto& parameter : artifact.signature->parameters) {
                    add(sizeof(parameter));
                    add(parameter.name.size());
                    add(parameter.comment.size());
                    add(parameter.storage.size());
                }
            }
        }
        for (const auto& address : input.string_data_addresses) {
            add(sizeof(address));
            add(address.space.size());
        }
        for (const auto& file_id : input.additional_include_file_ids)
            add(file_id.size());
        add(input.replacement_source.size());
        return bytes;
    }

    [[nodiscard]] static core::SourceMaterializationSourceMapContext
    map_context(const core::SourceMaterializationInput& input,
                const TypeRendering::SourceNamespaceNameRenderer& render_namespace = {}) {
        return core::SourceMaterializationSourceMapContext{
            .file_id = input.file.id,
            .relative_path = input.file.relative_path,
            .file_generation = input.file_generation,
            .maximum_source_bytes = static_cast<std::size_t>(
                std::min<std::uint64_t>(input.maximum_output_bytes, std::numeric_limits<std::size_t>::max())),
            .maximum_entries = static_cast<std::size_t>(
                std::min<std::uint64_t>(input.maximum_map_entries, std::numeric_limits<std::size_t>::max())),
            .source_type_name = [types = TypeRendering::index_source_type_names(input.types)](
                                    const core::DataTypeDescriptor& type) {
                const auto found = types.find(type.id);
                return found == types.end() ? TypeRendering::source_name(type) : found->second;
            },
            .source_namespace_name = render_namespace,
        };
    }

    /// Splits a rendered namespace path into the scopes emitted by the source renderer.
    [[nodiscard]] static std::vector<std::string> source_namespace_components(std::string_view name_space) {
        std::vector<std::string> components;
        std::size_t begin{};
        while (begin < name_space.size()) {
            const auto separator = name_space.find("::", begin);
            const auto end = separator == std::string_view::npos ? name_space.size() : separator;
            components.emplace_back(name_space.substr(begin, end - begin));
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return components;
    }

    /// Transitions namespace scopes while retaining the longest prefix shared with the next declaration.
    [[nodiscard]] static std::string transition_source_namespace(std::vector<std::string>& open_components,
                                                                  std::string_view name_space) {
        const auto requested_components = source_namespace_components(name_space);
        std::size_t common_prefix{};
        while (common_prefix < open_components.size() && common_prefix < requested_components.size() &&
               open_components[common_prefix] == requested_components[common_prefix])
            ++common_prefix;
        std::string output;
        while (open_components.size() > common_prefix) {
            output += "} // namespace " + open_components.back() + "\n";
            open_components.pop_back();
        }
        while (open_components.size() < requested_components.size()) {
            const auto& component = requested_components[open_components.size()];
            output += "namespace " + component + " {\n";
            open_components.push_back(component);
        }
        return output;
    }

    /// Closes every namespace scope left open by `transition_source_namespace`.
    [[nodiscard]] static std::string close_source_namespaces(std::vector<std::string>& open_components) {
        return transition_source_namespace(open_components, {});
    }

    /// Composes every declaration member in one managed generated header.
    /// Runtime supplies the bounded input closure and remains responsible for reading and publishing it.
    [[nodiscard]] static core::Result<FunctionRenderResult>
    render_generated_source_header(const core::SourceMaterializationInput& input,
                                   const GeneratedSourceTextContext& context, std::stop_token stop) {
        if (input.file.kind != core::GeneratedSourceFileKind::header)
            return std::unexpected(core::Error{
                core::DiagnosticCode::invalid_argument,
                "Generated source composition is supported only for headers", {}});

        std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash, TransparentStringEqual>
            types_by_id;
        std::unordered_map<std::string, const core::GeneratedGlobalSymbol*, TransparentStringHash,
                           TransparentStringEqual>
            globals_by_id;
        std::unordered_map<std::string, const core::FunctionSnapshot*, TransparentStringHash, TransparentStringEqual>
            functions_by_id;
        std::unordered_map<std::string, const core::SourceMaterializationFunctionArtifact*, TransparentStringHash,
                           TransparentStringEqual>
            artifacts_by_id;
        types_by_id.reserve(input.types.size());
        globals_by_id.reserve(input.globals.size());
        functions_by_id.reserve(input.functions.size());
        artifacts_by_id.reserve(input.function_artifacts.size());
        for (const auto& type : input.types)
            if (!types_by_id.emplace(type.id, std::addressof(type)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Mixed materialization contains duplicate type identities",
                                                   {}});
        for (const auto& global : input.globals)
            if (!globals_by_id.emplace(global.id, std::addressof(global)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Mixed materialization contains duplicate global identities",
                                                   {}});
        for (const auto& function : input.functions)
            if (!functions_by_id.emplace(function.key.entity.value(), std::addressof(function)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Mixed materialization contains duplicate function identities",
                                                   {}});
        for (const auto& artifact : input.function_artifacts)
            if (!artifacts_by_id.emplace(artifact.function_id, std::addressof(artifact)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Mixed materialization contains duplicate function artifacts",
                                                   {}});

        std::vector<core::DataTypeDescriptor> selected_types;
        std::map<std::string, core::GeneratedGlobalSymbol> selected_globals;
        std::vector<core::GeneratedGlobalSymbol> map_globals;
        std::vector<core::FunctionSnapshot> map_functions;
        selected_types.reserve(input.file.members.size());
        map_globals.reserve(input.file.members.size());
        map_functions.reserve(input.file.members.size());
        auto type_layout = input.file;
        type_layout.group_by_namespace = false;
        std::erase_if(type_layout.members, [](const auto& member) {
            return member.entity_kind != core::GeneratedSourceEntityKind::data_type;
        });
        for (const auto& member : input.file.members) {
            if (stop.stop_requested())
                return std::unexpected(
                    core::Error{core::DiagnosticCode::cancelled, "Source materialization was cancelled", {}});
            if (member.role != core::GeneratedSourceEntityRole::declaration)
                return std::unexpected(core::Error{
                    core::DiagnosticCode::invalid_argument,
                    "Generated headers accept declaration memberships only", {}});
            switch (member.entity_kind) {
                case core::GeneratedSourceEntityKind::data_type: {
                    const auto type = types_by_id.find(member.entity_id);
                    if (type == types_by_id.end())
                        return std::unexpected(
                            core::Error{core::DiagnosticCode::invalid_argument,
                                        "A selected generated-header type is missing from its bounded input",
                                        {}});
                    selected_types.push_back(*type->second);
                    break;
                }
                case core::GeneratedSourceEntityKind::global: {
                    const auto global = globals_by_id.find(member.entity_id);
                    if (global == globals_by_id.end())
                        return std::unexpected(
                            core::Error{core::DiagnosticCode::invalid_argument,
                                        "A selected generated-header global is missing from its bounded input",
                                        {}});
                    selected_globals.emplace(global->first, *global->second);
                    map_globals.push_back(*global->second);
                    break;
                }
                case core::GeneratedSourceEntityKind::function:
                    if (!functions_by_id.contains(member.entity_id))
                        return std::unexpected(
                            core::Error{core::DiagnosticCode::invalid_argument,
                                        "A selected generated-header function is missing from its bounded input",
                                        {}});
                    break;
            }
        }

        std::optional<telemetry::Span> global_declaration_span;
        if (!selected_globals.empty()) {
            global_declaration_span.emplace("source.materialization.global_declarations",
                                            telemetry::current_operation_id(), telemetry::SpanKind::internal, "source");
            global_declaration_span->attribute("recode.source.file.path", input.file.relative_path);
            global_declaration_span->attribute("recode.source.materialization.global_count",
                                               static_cast<std::int64_t>(selected_globals.size()));
            std::int64_t typed_global_count{};
            std::int64_t resolved_global_type_count{};
            std::int64_t unresolved_global_type_count{};
            std::string untyped_global_id_sample;
            for (const auto& [id, global] : selected_globals) {
                if (global.type_id.empty()) {
                    ++unresolved_global_type_count;
                    if (untyped_global_id_sample.size() < 1024U) {
                        if (!untyped_global_id_sample.empty())
                            untyped_global_id_sample.push_back(',');
                        const auto remaining = 1024U - untyped_global_id_sample.size();
                        untyped_global_id_sample.append(id.substr(0U, remaining));
                    }
                    continue;
                }
                ++typed_global_count;
                if (context.find_type && context.find_type(global.type_id) != nullptr)
                    ++resolved_global_type_count;
            }
            global_declaration_span->attribute("recode.source.materialization.typed_global_count",
                                               typed_global_count);
            global_declaration_span->attribute("recode.source.materialization.resolved_global_type_count",
                                               resolved_global_type_count);
            global_declaration_span->attribute("recode.source.materialization.unresolved_global_type_count",
                                               unresolved_global_type_count);
            if (!untyped_global_id_sample.empty())
                global_declaration_span->attribute("recode.source.materialization.untyped_global_ids",
                                                   std::move(untyped_global_id_sample));
        }

        const auto type_source =
            selected_types.empty()
                ? std::string{}
                : GeneratedSourceTextBuilder::render_type_declarations(selected_types, input.file.relative_path, context,
                                                               std::addressof(type_layout));
        std::vector<core::SourceMaterializationGlobalInitializerPlan> initializer_plans;
        std::string global_definition_source;
        std::vector<core::SourceMaterializationGlobalLinkageRequest> global_linkage_requests;
        const auto global_source =
            [&]() {
                if (selected_globals.empty())
                    return std::string{};
                std::unordered_map<std::string_view,
                                   const core::SourceMaterializationGlobalInitializer*> snapshots_by_global;
                snapshots_by_global.reserve(input.global_initializers.size());
                for (const auto& snapshot : input.global_initializers)
                    snapshots_by_global.try_emplace(snapshot.global_id, std::addressof(snapshot));
                std::map<std::string, std::string> initializer_expressions;
                std::map<std::string, std::vector<std::string>> initializer_comments;
                std::set<std::string, std::less<>> initializer_headers;
                initializer_plans.clear();
                const auto is_string_global = [&types_by_id](const core::GeneratedGlobalSymbol& global) {
                    auto type = types_by_id.find(global.type_id);
                    std::unordered_set<std::string_view> visited;
                    while (type != types_by_id.end() && type->second->kind == core::DataTypeKind::typedef_type &&
                           !type->second->element_type.empty() && visited.emplace(type->first).second)
                        type = types_by_id.find(type->second->element_type);
                    return type != types_by_id.end() && TypeRendering::is_string_type_name(type->second->name);
                };
                for (const auto& [id, global] : selected_globals) {
                    const auto snapshot = snapshots_by_global.find(id);
                    if (snapshot == snapshots_by_global.end()) {
                        if (!input.require_global_initializers)
                            continue;
                        core::SourceMaterializationGlobalInitializerPlan missing;
                        missing.global_id = id;
                        missing.expression = "{}";
                        missing.complete = false;
                        missing.diagnostics.push_back("No initializer snapshot was supplied for global " + id);
                        initializer_plans.push_back(std::move(missing));
                        continue;
                    }
                    if (is_string_global(global)) {
                        core::SourceMaterializationGlobalInitializerPlan string_plan;
                        string_plan.global_id = id;
                        if (!snapshot->second->zero_fill && snapshot->second->bytes_complete) {
                            const auto literal = GlobalInitializerPlanner::render_terminated_c_string_literal(
                                snapshot->second->bytes);
                            if (literal) {
                                string_plan.expression = *literal;
                                string_plan.complete = true;
                                initializer_expressions.insert_or_assign(id, string_plan.expression);
                            } else {
                                string_plan.diagnostics.push_back(
                                    "String global bytes are not a complete NUL-terminated sequence");
                            }
                        } else {
                            string_plan.diagnostics.push_back(
                                snapshot->second->zero_fill ? "String global is unexpectedly zero-fill storage"
                                                            : "String global bytes are incomplete");
                        }
                        initializer_plans.push_back(std::move(string_plan));
                        continue;
                    }
                    auto planned = GlobalInitializerPlanner::plan(global, *snapshot->second, input.types,
                                                                  context.source_type_spelling);
                    for (const auto& path : planned.declaration_header_paths)
                        initializer_headers.emplace(path);
                    if (!planned.comments.empty())
                        initializer_comments.emplace(id, planned.comments);
                    // Keep the established `{}` spelling for globals whose mapped bytes are unavailable or
                    // loader-created zero-fill. Only render an explicit expression when this snapshot contains
                    // the actual initialized representation; the plan still carries diagnostics for incomplete
                    // data so strict executable validation can reject it.
                    if (!snapshot->second->zero_fill && snapshot->second->bytes_complete)
                        initializer_expressions.insert_or_assign(id, planned.expression);
                    initializer_plans.push_back(std::move(planned));
                }
                std::vector<std::string> sorted_initializer_headers(initializer_headers.begin(),
                                                                    initializer_headers.end());
                global_definition_source = GeneratedSourceTextBuilder::render_global_file(
                    selected_globals, context, {}, {}, {}, std::addressof(input.file), initializer_expressions,
                    sorted_initializer_headers, false, input.file.relative_path, false, initializer_comments,
                    std::addressof(global_linkage_requests));
                return GeneratedSourceTextBuilder::render_global_file(
                    selected_globals, context, {}, {}, {}, std::addressof(input.file), initializer_expressions,
                    {}, true);
            }();
        if (global_declaration_span)
            global_declaration_span->result("declarations_rendered");
        struct ExtractedBlock final {
            std::string id;
            std::string body;
            std::string suffix;
        };
        const auto extract_blocks =
            [](std::string_view source_text, std::string_view marker_prefix, std::string_view marker_suffix,
               std::string_view marker_end, std::string* file_trailer) -> core::Result<std::vector<ExtractedBlock>> {
            std::vector<ExtractedBlock> blocks;
            std::size_t cursor{};
            while (cursor < source_text.size()) {
                const auto marker = source_text.find(marker_prefix, cursor);
                if (marker == std::string_view::npos)
                    break;
                const auto line_end = source_text.find('\n', marker);
                if (line_end == std::string_view::npos)
                    return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                       "Generated header has an incomplete entity marker",
                                                       {}});
                const auto id_start = marker + marker_prefix.size();
                const auto id_end = source_text.find(marker_suffix, id_start);
                if (id_end == std::string_view::npos || id_end > line_end)
                    return std::unexpected(core::Error{
                        core::DiagnosticCode::invalid_argument, "Generated header has a malformed entity marker", {}});
                const std::string id{source_text.substr(id_start, id_end - id_start)};
                const auto body_start = line_end + 1U;
                const auto body_end = source_text.find(marker_end, body_start);
                if (body_end == std::string_view::npos)
                    return std::unexpected(core::Error{
                        core::DiagnosticCode::invalid_argument, "Generated header has an unclosed entity marker", {}});
                auto content_end = body_end;
                if (content_end > body_start && source_text[content_end - 1U] == '\n')
                    --content_end;
                const auto close_line_end = source_text.find('\n', body_end);
                std::string body{source_text.substr(body_start, content_end - body_start)};
                auto next_block = close_line_end == std::string_view::npos ? source_text.size() : close_line_end + 1U;
                std::string suffix;
                // Keep each declaration guard after its stable entity marker, matching the normal generated-header
                // layout while letting the shared renderer move the complete entity block.
                if (marker_prefix == "// <recode-type id=\"") {
                    auto guard_start = next_block;
                    auto guard_end = std::string_view::npos;
                    while (guard_start < source_text.size()) {
                        guard_end = source_text.find('\n', guard_start);
                        const auto guard_line = source_text.substr(guard_start, guard_end == std::string_view::npos
                                                                                    ? std::string_view::npos
                                                                                    : guard_end - guard_start);
                        if (guard_line.find_first_not_of(" \t\r") != std::string_view::npos)
                            break;
                        if (guard_end == std::string_view::npos) {
                            guard_start = source_text.size();
                            break;
                        }
                        guard_start = guard_end + 1U;
                    }
                    const auto guard =
                        source_text.substr(guard_start, guard_end == std::string_view::npos ? std::string_view::npos
                                                                                            : guard_end - guard_start);
                    if (guard.starts_with("#endif // RECODE_TYPE_DECL_")) {
                        suffix = guard;
                        next_block = guard_end == std::string_view::npos ? source_text.size() : guard_end + 1U;
                    }
                }
                blocks.push_back({id, std::move(body), std::move(suffix)});
                cursor = next_block;
            }
            if (file_trailer != nullptr)
                *file_trailer = std::string{source_text.substr(cursor)};
            return blocks;
        };
        std::string source_file_trailer;
        auto type_blocks = extract_blocks(type_source, "// <recode-type id=\"", "\">", "// </recode-type>",
                                          std::addressof(source_file_trailer));
        auto global_blocks = extract_blocks(global_source, "// <recode-global id=\"", "\">", "// </recode-global>",
                                            nullptr);
        if (!type_blocks)
            return std::unexpected(type_blocks.error());
        if (!global_blocks)
            return std::unexpected(global_blocks.error());
        if (!type_blocks->empty()) {
            if (const auto first_content = source_file_trailer.find_first_not_of(" \t\r\n");
                first_content != std::string::npos)
                source_file_trailer.erase(0U, first_content);
            // The source tree composes declarations into its own namespace scopes below. The selected renderer's
            // trailing scopes belonged to the original file grouping; after extracting individual declarations,
            // retaining those closes would emit unmatched braces (especially when the last entry is an array alias).
            std::istringstream trailer_lines{source_file_trailer};
            std::string trailer_line;
            std::string normalized_trailer;
            std::unordered_set<std::string> original_namespace_components;
            for (const auto& type : selected_types) {
                const auto name_space = context.source_namespace_name
                                            ? context.source_namespace_name(type.namespace_name)
                                            : TypeRendering::source_namespace_name(type.namespace_name);
                std::size_t component_start{};
                while (component_start < name_space.size()) {
                    const auto separator = name_space.find("::", component_start);
                    const auto component_end = separator == std::string::npos ? name_space.size() : separator;
                    original_namespace_components.emplace(name_space.substr(component_start,
                                                                              component_end - component_start));
                    if (separator == std::string::npos)
                        break;
                    component_start = separator + 2U;
                }
            }
            while (std::getline(trailer_lines, trailer_line)) {
                const auto first = trailer_line.find_first_not_of(" \t\r");
                if (first != std::string::npos) {
                    const auto line = std::string_view{trailer_line}.substr(first);
                    constexpr std::string_view namespace_close_prefix{"} // namespace "};
                    if (line.starts_with(namespace_close_prefix)) {
                        const auto component = line.substr(namespace_close_prefix.size());
                        if (original_namespace_components.contains(std::string{component}))
                            continue;
                    }
                }
                normalized_trailer += trailer_line;
                normalized_trailer.push_back('\n');
            }
            source_file_trailer = std::move(normalized_trailer);
        }
        std::map<std::string, std::string, std::less<>> type_block_by_id;
        std::map<std::string, std::string, std::less<>> type_suffix_by_id;
        std::map<std::string, std::size_t, std::less<>> type_order_by_id;
        for (std::size_t index{}; index < type_blocks->size(); ++index) {
            auto& block = (*type_blocks)[index];
            type_order_by_id.emplace(block.id, index);
            type_suffix_by_id.emplace(block.id, std::move(block.suffix));
            type_block_by_id.emplace(block.id, std::move(block.body));
        }
        std::map<std::string, std::string, std::less<>> global_block_by_id;
        for (auto& block : *global_blocks)
            global_block_by_id.emplace(std::move(block.id), std::move(block.body));

        struct RenderedMember final {
            core::GeneratedSourceFileMember member;
            std::string name_space;
            std::string name;
            std::string body;
            std::size_t manual_order{};
            std::size_t type_order{};
            std::string marker_suffix;
        };
        const auto strip_namespace = [](std::string& body, std::string_view name_space) {
            if (name_space.empty())
                return;
            const auto opening = TypeRendering::open_source_namespace(name_space);
            if (!opening.empty())
                if (const auto position = body.find(opening); position != std::string::npos)
                    body.erase(position, opening.size());
            const auto closing = TypeRendering::close_source_namespace(name_space);
            if (!closing.empty())
                if (const auto position = body.rfind(closing); position != std::string::npos)
                    body.erase(position, closing.size());
        };
        std::unordered_set<std::string> existing_includes;
        const auto current_path = std::filesystem::path{input.file.relative_path}.generic_string();
        const auto collect_includes = [&](std::string_view source_text, std::string& destination) {
            std::istringstream lines{std::string{source_text}};
            std::string line;
            while (std::getline(lines, line)) {
                const auto first = line.find_first_not_of(" \t");
                if (first == std::string::npos || !std::string_view{line}.substr(first).starts_with("#include"))
                    continue;
                const auto include = line.substr(first);
                const auto path_start = include.find('"');
                const auto path_end =
                    path_start == std::string::npos ? std::string::npos : include.find('"', path_start + 1U);
                if (path_start != std::string::npos && path_end != std::string::npos &&
                    std::filesystem::path{include.substr(path_start + 1U, path_end - path_start - 1U)}
                            .generic_string() == current_path)
                    continue;
                if (existing_includes.insert(include).second)
                    destination += include + "\n";
            }
        };
        const auto first_type_marker = type_source.find("// <recode-type id=\"");
        std::string rendered = selected_types.empty()
                                   ? "// Generated by ReCode C++23 source projection.\n#pragma once\n\n"
                                   : type_source.substr(0U, first_type_marker);
        std::string extra_includes;
        const auto remove_include_directives = [&collect_includes](std::string& source_text,
                                                                    std::string& destination) {
            std::istringstream lines{source_text};
            std::string line;
            std::string filtered;
            while (std::getline(lines, line)) {
                const auto first = line.find_first_not_of(" \t");
                if (first != std::string::npos && std::string_view{line}.substr(first).starts_with("#include \"")) {
                    collect_includes(line, destination);
                    continue;
                }
                filtered += line;
                filtered.push_back('\n');
            }
            source_text = std::move(filtered);
        };
        // The first namespace opener can precede forward declarations in the extracted renderer prelude. Move quoted
        // project includes out before the composer attaches that leading text to the first declaration block; keep
        // angle-bracket standard headers at the front so forward enum declarations can use std::uintN_t.
        remove_include_directives(rendered, extra_includes);
        std::string first_type_prefix;
        if (rendered.empty())
            rendered = "// Generated by ReCode C++23 source projection.\n#pragma once\n\n";
        if (!selected_types.empty() && !type_blocks->empty()) {
            const auto first_type = types_by_id.find(type_blocks->front().id);
            if (first_type != types_by_id.end()) {
                const auto opening = TypeRendering::open_source_namespace(
                    context.source_namespace_name
                        ? context.source_namespace_name(first_type->second->namespace_name)
                        : TypeRendering::source_namespace_name(first_type->second->namespace_name));
                if (!opening.empty()) {
                    // Type comments appear after the first namespace opener and before its declaration marker.
                    // Move that leading declaration text with the first block while the composer emits one
                    // namespace scope for it; leaving the opener in the prologue nests the namespace twice.
                    if (const auto opening_position = rendered.rfind(opening); opening_position != std::string::npos) {
                        const auto content_position = opening_position + opening.size();
                        first_type_prefix = rendered.substr(content_position);
                        rendered.erase(opening_position);
                    }
                }
            }
        }
        if (!first_type_prefix.empty() && !type_blocks->empty())
            if (const auto first_block = type_block_by_id.find(type_blocks->front().id);
                first_block != type_block_by_id.end())
                first_block->second.insert(0U, std::move(first_type_prefix));
        std::istringstream prefix_lines{rendered};
        std::string prefix_line;
        while (std::getline(prefix_lines, prefix_line)) {
            const auto first = prefix_line.find_first_not_of(" \t");
            if (first != std::string::npos && std::string_view{prefix_line}.substr(first).starts_with("#include"))
                existing_includes.insert(prefix_line.substr(first));
        }
        collect_includes(global_source, extra_includes);

        std::unordered_map<std::string, const core::DataTypeDescriptor*, TransparentStringHash, TransparentStringEqual>
            selected_type_by_id;
        selected_type_by_id.reserve(selected_types.size());
        for (const auto& type : selected_types)
            selected_type_by_id.emplace(type.id, std::addressof(type));
        std::unordered_map<std::string, const core::GeneratedGlobalSymbol*, TransparentStringHash,
                           TransparentStringEqual>
            selected_global_by_id;
        selected_global_by_id.reserve(selected_globals.size());
        for (const auto& [id, global] : selected_globals)
            selected_global_by_id.emplace(id, std::addressof(global));

        FunctionRenderResult result;
        std::optional<std::string> preferred_function_namespace;
        bool has_function_namespace{};
        bool mixed_function_namespaces{};
        for (const auto& member : input.file.members) {
            if (member.entity_kind != core::GeneratedSourceEntityKind::function)
                continue;
            const auto function = functions_by_id.find(member.entity_id);
            if (function == functions_by_id.end())
                continue;
            if (!has_function_namespace) {
                preferred_function_namespace = function->second->namespace_name;
                has_function_namespace = true;
            } else if (preferred_function_namespace != function->second->namespace_name) {
                mixed_function_namespaces = true;
                break;
            }
        }
        if (mixed_function_namespaces)
            preferred_function_namespace.reset();
        const auto preferred_namespace = preferred_function_namespace
                                             ? std::optional<std::string_view>{*preferred_function_namespace}
                                             : std::nullopt;
        const auto native_spellings = native_type_spellings(input.types, context, preferred_namespace);
        if (native_spellings.truncated)
            result.diagnostics.push_back("Native C type spelling adaptation reached the 8,192-name per-file budget");
        result.global_definition_content = std::move(global_definition_source);
        result.global_linkage_requests = std::move(global_linkage_requests);
        result.global_initializers = std::move(initializer_plans);
        for (const auto& plan : result.global_initializers)
            for (const auto& diagnostic : plan.diagnostics)
                if (result.diagnostics.size() < 256U)
                    result.diagnostics.push_back(diagnostic);
        std::vector<RenderedMember> rendered_members;
        rendered_members.reserve(input.file.members.size());
        for (std::size_t ordinal{}; ordinal < input.file.members.size(); ++ordinal) {
            if (stop.stop_requested())
                return std::unexpected(
                    core::Error{core::DiagnosticCode::cancelled, "Source materialization was cancelled", {}});
            const auto& member = input.file.members[ordinal];
            if (member.entity_kind == core::GeneratedSourceEntityKind::data_type) {
                const auto type = selected_type_by_id.find(member.entity_id);
                const auto block = type_block_by_id.find(member.entity_id);
                if (type == selected_type_by_id.end() || block == type_block_by_id.end())
                    continue;
                auto body = block->second;
                auto name_space = context.source_namespace_name
                                      ? context.source_namespace_name(type->second->namespace_name)
                                      : TypeRendering::source_namespace_name(type->second->namespace_name);
                strip_namespace(body, name_space);
                const auto type_order = type_order_by_id.find(member.entity_id);
                const auto type_suffix = type_suffix_by_id.find(member.entity_id);
                rendered_members.push_back({member, std::move(name_space), TypeRendering::source_name(*type->second),
                                            std::move(body), ordinal,
                                            type_order == type_order_by_id.end() ? ordinal : type_order->second,
                                            type_suffix == type_suffix_by_id.end() ? std::string{}
                                                                                   : type_suffix->second});
            } else if (member.entity_kind == core::GeneratedSourceEntityKind::global) {
                const auto symbol = selected_global_by_id.find(member.entity_id);
                const auto block = global_block_by_id.find(member.entity_id);
                if (symbol == selected_global_by_id.end() || block == global_block_by_id.end())
                    continue;
                auto body = block->second;
                const auto qualified = TypeRendering::source_global_qualified_name(
                    symbol->second->name, symbol->second->namespace_name, symbol->second->id);
                const auto separator = qualified.rfind("::");
                auto name_space = separator == std::string::npos ? std::string{} : qualified.substr(0U, separator);
                const auto name = separator == std::string::npos ? qualified : qualified.substr(separator + 2U);
                strip_namespace(body, name_space);
                rendered_members.push_back({member, std::move(name_space), name, std::move(body), ordinal, ordinal});
            } else {
                const auto function = functions_by_id.find(member.entity_id);
                if (function == functions_by_id.end())
                    return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                       "A selected generated-header function could not be loaded",
                                                       {}});
                const auto artifact = artifacts_by_id.find(member.entity_id);
                std::string header;
                std::optional<core::FunctionSignature> rendered_signature = function->second->signature;
                if (input.replacement_member && *input.replacement_member == member &&
                    !input.replacement_source.empty()) {
                    header = input.replacement_source;
                } else if (artifact != artifacts_by_id.end() && !artifact->second->source.empty()) {
                    rendered_signature = function->second->signature ? function->second->signature
                                                                       : artifact->second->signature;
                    auto function_snapshot = *function->second;
                    function_snapshot.signature = rendered_signature;
                    header = GeneratedSourceTextBuilder::render_function_header(
                        function_snapshot, artifact->second->source, rendered_signature, context,
                        artifact->second->has_hidden_return_parameter);
                } else if (function->second->external) {
                    // DLL imports have no local body to decompile. Their canonical database signature is sufficient
                    // to emit the shared `dllimport` declaration during project-header finalization.
                    rendered_signature = function->second->signature;
                    header = GeneratedSourceTextBuilder::render_function_header(
                        *function->second, {}, rendered_signature, context);
                } else {
                    result.native_refresh_entities.push_back(member.entity_id);
                    continue;
                }
                constexpr std::size_t maximum_function_header_bytes = 1024U * 1024U;
                if (header.size() > maximum_function_header_bytes) {
                    result.diagnostics.push_back("Native type adaptation skipped an oversized function declaration for " +
                                                 member.entity_id);
                } else {
                    if (!native_spellings.namespace_paths.current_by_original.empty()) {
                        const auto render_source_namespace = [&](std::string_view name_space) {
                            return context.source_namespace_name
                                       ? context.source_namespace_name(name_space)
                                       : TypeRendering::source_namespace_name(name_space);
                        };
                        auto rewritten = SourceTextRewriter::rewrite_namespace_qualified_names_bounded(
                            header, native_spellings.namespace_paths, render_source_namespace,
                            maximum_function_header_bytes);
                        if (rewritten)
                            header = std::move(*rewritten);
                        else
                            result.diagnostics.push_back(
                                "Native type namespace adaptation exceeded the 1 MiB function-header budget for " +
                                member.entity_id);
                    }
                    static_cast<void>(SourceTextRewriter::rewrite_native_type_spellings(
                        header, native_spellings.values, maximum_function_header_bytes));
                }
                collect_includes(header, extra_includes);
                std::string body;
                std::istringstream header_lines{header};
                std::string line;
                while (std::getline(header_lines, line)) {
                    const auto first = line.find_first_not_of(" \t");
                    const auto trimmed =
                        first == std::string::npos ? std::string_view{} : std::string_view{line}.substr(first);
                    if (trimmed.starts_with("#pragma once") || trimmed.starts_with("#include"))
                        continue;
                    if (body.empty() && first == std::string::npos)
                        continue;
                    body += line + "\n";
                }
                auto mapped_function = *function->second;
                mapped_function.signature = rendered_signature;
                map_functions.push_back(std::move(mapped_function));
                const auto qualified = TypeRendering::source_qualified_function_name(
                    function->second->name, function->second->namespace_name, context.source_namespace_name);
                const auto separator = qualified.rfind("::");
                auto name_space = separator == std::string::npos ? std::string{} : qualified.substr(0U, separator);
                const auto name = separator == std::string::npos ? qualified : qualified.substr(separator + 2U);
                strip_namespace(body, name_space);
                rendered_members.push_back({member, std::move(name_space), name, std::move(body), ordinal, ordinal});
            }
        }
        // Type rendering may inline complete by-value dependencies when a broken include cycle omits their header.
        // Those declarations have stable type markers and must survive composition even though they are not members
        // of the destination file's persisted membership list.
        auto inline_type_ordinal = input.file.members.size();
        for (const auto& [type_id, body_block] : type_block_by_id) {
            if (selected_type_by_id.contains(type_id))
                continue;
            const auto type = types_by_id.find(type_id);
            if (type == types_by_id.end())
                continue;
            auto body = body_block;
            auto name_space = context.source_namespace_name
                                  ? context.source_namespace_name(type->second->namespace_name)
                                  : TypeRendering::source_namespace_name(type->second->namespace_name);
            strip_namespace(body, name_space);
            const auto type_order = type_order_by_id.find(type_id);
            const auto type_suffix = type_suffix_by_id.find(type_id);
            core::GeneratedSourceFileMember member{core::GeneratedSourceEntityKind::data_type, type_id,
                                                   core::GeneratedSourceEntityRole::declaration};
            rendered_members.push_back({std::move(member), std::move(name_space),
                                        TypeRendering::source_name(*type->second), std::move(body),
                                        inline_type_ordinal++,
                                        type_order == type_order_by_id.end() ? inline_type_ordinal
                                                                            : type_order->second,
                                        type_suffix == type_suffix_by_id.end() ? std::string{}
                                                                              : type_suffix->second});
        }
        if (!result.native_refresh_entities.empty()) {
            result.diagnostics.push_back("One or more function declarations need a current native source artifact.");
            return result;
        }

        std::unordered_map<std::string, const core::GeneratedSourceFile*, TransparentStringHash, TransparentStringEqual>
            dependency_files_by_id;
        dependency_files_by_id.reserve(input.dependency_files.size());
        for (const auto& dependency : input.dependency_files)
            dependency_files_by_id.emplace(dependency.id, std::addressof(dependency));
        for (const auto& dependency_id : input.additional_include_file_ids) {
            const auto dependency = dependency_files_by_id.find(dependency_id);
            if (dependency == dependency_files_by_id.end())
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "An additional include has no bounded generated-file input",
                                                   {}});
            const auto include = "#include \"" + dependency->second->relative_path + "\"";
            if (existing_includes.insert(include).second)
                extra_includes += include + "\n";
        }

        const bool group_by_namespace =
            input.file.order_mode == core::GeneratedSourceOrderMode::automatic && input.file.group_by_namespace;
        const auto namespace_rank = [&](std::string_view name_space) {
            if (!group_by_namespace)
                return std::size_t{};
            const auto explicit_order = std::ranges::find(input.file.namespace_order, name_space);
            return explicit_order == input.file.namespace_order.end()
                       ? input.file.namespace_order.size()
                       : static_cast<std::size_t>(explicit_order - input.file.namespace_order.begin());
        };
        if (group_by_namespace) {
            std::ranges::stable_sort(rendered_members, [&](const auto& left, const auto& right) {
                // A moved structure must be defined before the method declarations that refer to it, and before
                // unrelated declarations that may otherwise sort ahead of its namespace.
                const bool left_is_type = left.member.entity_kind == core::GeneratedSourceEntityKind::data_type;
                const bool right_is_type = right.member.entity_kind == core::GeneratedSourceEntityKind::data_type;
                if (left_is_type != right_is_type)
                    return left_is_type;
                if (left.name_space.empty() != right.name_space.empty())
                    return !left.name_space.empty();
                const auto left_namespace = namespace_rank(left.name_space);
                const auto right_namespace = namespace_rank(right.name_space);
                if (left_namespace != right_namespace)
                    return left_namespace < right_namespace;
                if (left.name_space != right.name_space)
                    return left.name_space < right.name_space;
                return std::tie(left.name, left.member.entity_id) < std::tie(right.name, right.member.entity_id);
            });
        } else if (input.file.order_mode == core::GeneratedSourceOrderMode::automatic) {
            std::ranges::stable_sort(rendered_members, [](const auto& left, const auto& right) {
                return std::tie(left.name, left.member.entity_id) < std::tie(right.name, right.member.entity_id);
            });
        } else {
            std::ranges::stable_sort(rendered_members, [](const auto& left, const auto& right) {
                return left.manual_order < right.manual_order;
            });
        }
        std::vector<std::size_t> type_slots;
        std::vector<RenderedMember> ordered_types;
        for (std::size_t index{}; index < rendered_members.size(); ++index)
            if (rendered_members[index].member.entity_kind == core::GeneratedSourceEntityKind::data_type) {
                type_slots.push_back(index);
                ordered_types.push_back(rendered_members[index]);
            }
        std::ranges::stable_sort(ordered_types, {}, &RenderedMember::type_order);
        for (std::size_t index{}; index < type_slots.size(); ++index)
            rendered_members[type_slots[index]] = std::move(ordered_types[index]);

        if (!extra_includes.empty()) {
            rendered += extra_includes;
            rendered.push_back('\n');
        }
        const bool imported_library_header = input.file.relative_path.starts_with("libs/");
        if (imported_library_header)
            rendered += "extern \"C\" {\n";
        std::vector<std::string> open_namespace_components;
        for (const auto& item : rendered_members) {
            rendered += transition_source_namespace(open_namespace_components, item.name_space);
            const auto marker = item.member.entity_kind == core::GeneratedSourceEntityKind::data_type ? "type"
                                : item.member.entity_kind == core::GeneratedSourceEntityKind::global  ? "global"
                                                                                                      : "function";
            rendered += "// <recode-" + std::string{marker} + " id=\"" + item.member.entity_id + "\">\n";
            rendered += item.body;
            if (!rendered.ends_with('\n'))
                rendered.push_back('\n');
            rendered += "// </recode-" + std::string{marker} + ">\n";
            if (!item.marker_suffix.empty()) {
                rendered.push_back('\n');
                rendered += item.marker_suffix + "\n";
            }
            rendered.push_back('\n');
        }
        rendered += close_source_namespaces(open_namespace_components);
        if (imported_library_header)
            rendered += "}\n";
        // The composed layout already separates members and closes namespaces. Preserve meaningful trailing
        // directives or comments, but do not duplicate blank padding from the selected declaration renderer.
        if (source_file_trailer.find_first_not_of(" \t\r\n") != std::string::npos) {
            if (!rendered.empty() && !rendered.ends_with('\n'))
                rendered.push_back('\n');
            rendered += source_file_trailer;
        }
        result.content = std::move(rendered);

        if (input.include_source_map) {
            auto map_build_context = map_context(input, context.source_namespace_name);
            const auto append_mappings =
                [&](core::Result<std::vector<core::SourceMapEntry>> mappings) -> std::optional<core::Error> {
                if (!mappings)
                    return mappings.error();
                if (result.map.size() > map_build_context.maximum_entries ||
                    mappings->size() > map_build_context.maximum_entries - result.map.size())
                    return core::Error{core::DiagnosticCode::invalid_argument, "Source-map entry budget exceeded", {}};
                result.map.insert(result.map.end(), std::make_move_iterator(mappings->begin()),
                                  std::make_move_iterator(mappings->end()));
                return std::nullopt;
            };
            if (!selected_types.empty()) {
                map_build_context.maximum_entries = static_cast<std::size_t>(input.maximum_map_entries);
                const auto mappings = SourceMapBuilder::map_type_declarations(result.content, input.types, map_build_context);
                if (const auto error = append_mappings(mappings))
                    return std::unexpected(*error);
            }
            if (!map_globals.empty()) {
                map_build_context.maximum_entries =
                    static_cast<std::size_t>(input.maximum_map_entries - result.map.size());
                const auto mappings = SourceMapBuilder::map_global_file(result.content, map_globals, map_build_context);
                if (const auto error = append_mappings(mappings))
                    return std::unexpected(*error);
                if (!result.global_definition_content.empty() &&
                    !core::generated_global_definition_relative_path(input.file.relative_path).empty()) {
                    auto definition_map_context = map_context(input, context.source_namespace_name);
                    definition_map_context.file_id = core::generated_source_file_identity(
                        core::generated_global_definition_relative_path(input.file.relative_path).generic_string()).id;
                    definition_map_context.relative_path =
                        core::generated_global_definition_relative_path(input.file.relative_path).generic_string();
                    definition_map_context.maximum_entries = static_cast<std::size_t>(input.maximum_map_entries);
                    const auto definition_mappings = SourceMapBuilder::map_global_file(
                        result.global_definition_content, map_globals, definition_map_context);
                    if (!definition_mappings)
                        return std::unexpected(definition_mappings.error());
                    result.global_definition_map = std::move(*definition_mappings);
                }
            }
            if (!map_functions.empty()) {
                map_build_context.maximum_entries =
                    static_cast<std::size_t>(input.maximum_map_entries - result.map.size());
                const auto mappings =
                    SourceMapBuilder::map_function_header(result.content, map_functions, map_build_context);
                if (const auto error = append_mappings(mappings))
                    return std::unexpected(*error);
            }
        }
        return result;
    }

    [[nodiscard]] static std::string content_digest(std::string_view source) {
        return "sha256:" + core::sha256_digest_hex(source);
    }

    /// Resolves the shared physical-file identity for this materialized output.
    /// @param input Bounded input whose output file and optional explicit owner identity were captured together.
    /// @return Nonempty stable identity for the generated-file record.
    [[nodiscard]] static core::SourceFileIdentity
    source_file_identity(const core::SourceMaterializationInput& input) {
        if (!input.source_identity.id.empty())
            return input.source_identity;
        return {input.file.id};
    }

    /// Adds one nonempty semantic edge to a set so repeated declaration/type closure uses stay one file relation.
    /// @param dependencies Deduplicating output set owned by the current bounded materialization.
    /// @param kind Stable semantic entity category to persist.
    /// @param entity_id Stable identity of the referenced entity; empty optional references are ignored.
    static void add_source_dependency(std::set<core::SourceEntityDependency>& dependencies,
                                      core::SourceDependencyEntityKind kind, std::string_view entity_id) {
        if (!entity_id.empty())
            dependencies.emplace(core::SourceEntityDependency{kind, std::string{entity_id}, {}});
    }

    /// Adds one stable namespace identity as a source-file dependency.
    /// @param dependencies Deduplicated entity keys for the generated physical file.
    /// @param namespace_id Stable namespace identity carried by a revision-pinned source input.
    static void add_namespace_dependencies(std::set<core::SourceEntityDependency>& dependencies,
                                           const core::NamespaceId& namespace_id) {
        add_source_dependency(dependencies, core::SourceDependencyEntityKind::namespace_id, namespace_id.value());
    }

    /// Collects source dependencies from the same bounded typed inputs used to render one physical file.
    /// @param input Revision-pinned file layout, descriptors, globals, functions, and durable native edge snapshots.
    /// @return Deduplicated entity keys plus complete/partial/unknown extraction certainty.
    [[nodiscard]] static SourceDependencyCollection
    source_entity_dependencies(const core::SourceMaterializationInput& input) {
        std::set<core::SourceEntityDependency> dependencies;
        for (const auto& member : input.file.members) {
            switch (member.entity_kind) {
            case core::GeneratedSourceEntityKind::data_type:
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type, member.entity_id);
                break;
            case core::GeneratedSourceEntityKind::global:
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::global_symbol,
                                      member.entity_id);
                break;
            case core::GeneratedSourceEntityKind::function:
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::function, member.entity_id);
                break;
            }
        }
        for (const auto& type : input.types) {
            add_namespace_dependencies(dependencies, type.namespace_id);
            add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type, type.id);
            add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type, type.element_type);
            for (const auto& field : type.fields) {
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::structure_field, field.id);
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type, field.type_id);
            }
            for (const auto& value : type.enum_values)
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::enum_value, value.id);
            if (type.function_signature) {
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type,
                                      type.function_signature->return_type);
                for (const auto& parameter : type.function_signature->parameters) {
                    add_source_dependency(dependencies, core::SourceDependencyEntityKind::function_parameter,
                                          parameter.id);
                    add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type,
                                          parameter.type_id);
                }
            }
        }
        for (const auto& global : input.globals) {
            add_namespace_dependencies(dependencies, global.namespace_id);
            add_source_dependency(dependencies, core::SourceDependencyEntityKind::global_symbol, global.id);
            add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type, global.type_id);
            // Address-backed global searches use a memory-region dependency key; persist it on the declaration
            // header so the source-file reverse index can resolve that same identity.
            if (!global.space.empty()) {
                const auto address_alias = core::format_address(
                    core::Address{core::AddressSpaceId{global.space}, global.address});
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::memory_region, address_alias);
            }
        }
        for (const auto& initializer : input.global_initializers)
            for (const auto& target : initializer.pointer_targets) {
                if (target.target_kind == core::GeneratedSourceEntityKind::function)
                    add_source_dependency(dependencies, core::SourceDependencyEntityKind::function,
                                          target.target_id);
                else if (target.target_kind == core::GeneratedSourceEntityKind::global)
                    add_source_dependency(dependencies, core::SourceDependencyEntityKind::global_symbol,
                                          target.target_id);
            }
        for (const auto& function : input.functions) {
            add_namespace_dependencies(dependencies, function.namespace_id);
            add_source_dependency(dependencies, core::SourceDependencyEntityKind::function,
                                  function.key.entity.value());
            if (function.signature) {
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type,
                                      function.signature->return_type.value());
                for (const auto& parameter : function.signature->parameters) {
                    add_source_dependency(dependencies, core::SourceDependencyEntityKind::function_parameter,
                                          parameter.id);
                    add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type,
                                          parameter.type.value());
                }
            }
            if (input.file.kind == core::GeneratedSourceFileKind::implementation)
                for (const auto& variable : function.variables)
                    add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type,
                                          variable.type.value());
        }
        for (const auto& artifact : input.function_artifacts) {
            if (!artifact.signature)
                continue;
            add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type,
                                  artifact.signature->return_type.value());
            for (const auto& parameter : artifact.signature->parameters) {
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::function_parameter,
                                      parameter.id);
                add_source_dependency(dependencies, core::SourceDependencyEntityKind::data_type,
                                      parameter.type.value());
            }
        }

        std::unordered_map<std::string, const core::SourceFunctionDependencySnapshot*> function_dependencies;
        const bool includes_function_bodies = input.file.kind == core::GeneratedSourceFileKind::implementation;
        if (includes_function_bodies)
            function_dependencies.reserve(input.function_dependencies.size());
        bool invalid_snapshot{};
        bool incomplete_snapshot{};
        if (includes_function_bodies) {
            for (const auto& snapshot : input.function_dependencies) {
                if (snapshot.function_id.empty() ||
                    !function_dependencies.emplace(snapshot.function_id, std::addressof(snapshot)).second) {
                    invalid_snapshot = true;
                    continue;
                }
                incomplete_snapshot |= snapshot.coverage != core::SourceDependencyCoverage::complete;
                for (const auto& dependency : snapshot.dependencies)
                    if (!dependency.entity_id.empty())
                        dependencies.insert(dependency);
            }
        }
        if (includes_function_bodies) {
            for (const auto& function : input.functions)
                if (!function_dependencies.contains(function.key.entity.value()))
                    incomplete_snapshot = true;
            if (function_dependencies.size() != input.function_dependencies.size() ||
                function_dependencies.size() > input.functions.size())
                invalid_snapshot = true;
        }

        SourceDependencyCollection result;
        result.dependencies.assign(dependencies.begin(), dependencies.end());
        if (invalid_snapshot || incomplete_snapshot)
            result.coverage = result.dependencies.empty() ? core::SourceDependencyCoverage::unknown
                                                           : core::SourceDependencyCoverage::partial;
        return result;
    }

    /// Resolves direct quoted generated includes to tagged owner identities without building a transitive closure.
    /// @param source Exact bytes rendered for this one physical file.
    /// @param input Current file, generated dependencies, and explicit owner identity for this composition.
    /// @param source_files Current generic files whose paths may appear in generated include directives.
    /// @param complete Receives false when a known generated include has missing or ambiguous ownership.
    /// @return Sorted unique direct included-file identities, excluding self-includes.
    [[nodiscard]] static std::vector<core::SourceFileIdentity>
    included_source_files(std::string_view source, const core::SourceMaterializationInput& input,
                          std::span<const core::GeneratedSourceFile> source_files, bool& complete) {
        struct PathOwner final {
            core::SourceFileIdentity identity;
            bool ambiguous{};
        };
        std::map<std::string, PathOwner, std::less<>> owners;
        const auto add_owner = [&owners, &complete](std::string_view path, core::SourceFileIdentity identity) {
            const auto normalized = std::filesystem::path{std::string{path}}.generic_string();
            if (normalized.empty() || identity.id.empty()) {
                complete = false;
                return;
            }
            const auto [found, inserted] = owners.try_emplace(normalized, PathOwner{identity});
            if (inserted || found->second.identity == identity)
                return;
            found->second.ambiguous = true;
        };
        for (const auto& file : source_files)
            add_owner(file.relative_path, {file.id});
        for (const auto& file : input.dependency_files)
            add_owner(file.relative_path, {file.id});
        const auto own_identity = source_file_identity(input);
        add_owner(input.file.relative_path, own_identity);

        const auto is_managed_generated_path = [](std::string_view path) {
            return path.starts_with("types/") || path.starts_with("globals/") || path.starts_with("functions/");
        };
        std::set<core::SourceFileIdentity> included;
        std::size_t cursor{};
        while (cursor <= source.size()) {
            const auto line_end = source.find('\n', cursor);
            const auto line = source.substr(
                cursor, line_end == std::string_view::npos ? std::string_view::npos : line_end - cursor);
            auto directive = line;
            while (!directive.empty() && (directive.front() == ' ' || directive.front() == '\t'))
                directive.remove_prefix(1U);
            constexpr std::string_view include_token{"#include"};
            if (directive.starts_with(include_token) && directive.size() > include_token.size() &&
                (directive[include_token.size()] == ' ' || directive[include_token.size()] == '\t')) {
                directive.remove_prefix(include_token.size());
                while (!directive.empty() && (directive.front() == ' ' || directive.front() == '\t'))
                    directive.remove_prefix(1U);
                if (!directive.empty() && directive.front() == '"') {
                    directive.remove_prefix(1U);
                    const auto closing_quote = directive.find('"');
                    if (closing_quote == std::string_view::npos) {
                        complete = false;
                    } else {
                        const auto normalized = std::filesystem::path{std::string{directive.substr(0U, closing_quote)}}
                                                    .generic_string();
                        const auto owner = owners.find(normalized);
                        if (owner != owners.end()) {
                            if (owner->second.ambiguous) {
                                complete = false;
                            } else if (owner->second.identity != own_identity) {
                                included.emplace(owner->second.identity);
                            }
                        } else if (is_managed_generated_path(normalized)) {
                            // A generated include without a stable owner cannot safely participate in reverse fan-out.
                            complete = false;
                        }
                    }
                }
            }
            if (line_end == std::string_view::npos)
                break;
            cursor = line_end + 1U;
        }
        return {included.begin(), included.end()};
    }

    /// Finds named signature parameters with a recovered callable pointer type.
    /// Their indirect calls are already valid C++ and must retain their direct spelling.
    [[nodiscard]] static std::vector<std::string> typed_function_pointer_parameters(
        const std::optional<core::FunctionSignature>& signature,
        const GeneratedSourceTextContext& render_context) {
        std::vector<std::string> names;
        if (!signature || !render_context.find_type)
            return names;
        for (const auto& parameter : signature->parameters) {
            if (parameter.name.empty())
                continue;
            std::set<std::string, std::less<>> visited;
            auto current_id = parameter.type.value();
            bool saw_pointer{};
            while (!current_id.empty() && visited.emplace(current_id).second) {
                const auto* descriptor = render_context.find_type(current_id);
                if (descriptor == nullptr)
                    break;
                if (descriptor->kind == core::DataTypeKind::pointer) {
                    saw_pointer = true;
                    current_id = descriptor->element_type;
                    continue;
                }
                if (descriptor->kind == core::DataTypeKind::typedef_type) {
                    current_id = descriptor->element_type;
                    continue;
                }
                if (saw_pointer && descriptor->kind == core::DataTypeKind::function_definition)
                    names.push_back(parameter.name);
                break;
            }
        }
        return names;
    }

    [[nodiscard]] static core::Result<FunctionRenderResult>
    render_function_header(const core::SourceMaterializationInput& input,
                           const GeneratedSourceTextContext& render_context, std::stop_token stop) {
        std::unordered_map<std::string, const core::FunctionSnapshot*> functions_by_id;
        functions_by_id.reserve(input.functions.size());
        for (const auto& function : input.functions)
            if (!functions_by_id.emplace(function.key.entity.value(), std::addressof(function)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Materialization input contains duplicate function identities",
                                                   {}});
        std::unordered_map<std::string, const core::Decompilation*> decompilations_by_id;
        decompilations_by_id.reserve(input.decompilations.size());
        for (const auto& decompilation : input.decompilations)
            if (!decompilations_by_id.emplace(decompilation.function.entity.value(), std::addressof(decompilation))
                     .second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Materialization input contains duplicate decompilation identities",
                                                   {}});
        std::unordered_map<std::string, const core::SourceMaterializationFunctionArtifact*> artifacts_by_id;
        artifacts_by_id.reserve(input.function_artifacts.size());
        for (const auto& artifact : input.function_artifacts)
            if (!artifacts_by_id.emplace(artifact.function_id, std::addressof(artifact)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Materialization input contains duplicate function artifacts",
                                                   {}});

        std::set<std::string> includes;
        std::string bodies;
        std::vector<core::FunctionSnapshot> map_functions;
        map_functions.reserve(input.file.members.size());
        FunctionRenderResult result;
        for (const auto& member : input.file.members) {
            if (stop.stop_requested())
                return std::unexpected(
                    core::Error{core::DiagnosticCode::cancelled, "Source materialization was cancelled", {}});
            if (member.role != core::GeneratedSourceEntityRole::declaration)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function headers accept declaration memberships only",
                                                   {}});
            const auto function = functions_by_id.find(member.entity_id);
            const auto decompilation = decompilations_by_id.find(member.entity_id);
            const auto artifact = artifacts_by_id.find(member.entity_id);
            const bool has_current_artifact = artifact != artifacts_by_id.end() && !artifact->second->source.empty();
            const bool has_current_decompilation =
                decompilation != decompilations_by_id.end() &&
                decompilation->second->status == core::DecompilationStatus::complete &&
                !decompilation->second->c_source.empty();
            if (function == functions_by_id.end() ||
                (!has_current_artifact && !has_current_decompilation && !function->second->external)) {
                result.native_refresh_entities.push_back(member.entity_id);
                continue;
            }
            auto mapped_function = *function->second;
            const auto signature = mapped_function.signature
                                      ? mapped_function.signature
                                  : has_current_artifact && artifact->second->signature
                                      ? artifact->second->signature
                                  : has_current_decompilation
                                      ? decompilation->second->recovered_signature
                                      : std::nullopt;
            mapped_function.signature = signature;
            const auto source = has_current_artifact ? std::string_view{artifact->second->source}
                                 : has_current_decompilation ? std::string_view{decompilation->second->c_source}
                                                             : std::string_view{};
            const auto function_header =
                GeneratedSourceTextBuilder::render_function_header(
                    mapped_function, source, signature, render_context,
                    (has_current_artifact && artifact->second->has_hidden_return_parameter) ||
                        (has_current_decompilation && decompilation->second->has_hidden_return_parameter));
            append_header_fragment(function_header, member.entity_id, includes, bodies);
            map_functions.push_back(std::move(mapped_function));
        }
        if (!result.native_refresh_entities.empty())
            return result;
        result.content = "#pragma once\n";
        for (const auto& include : includes)
            result.content += include + "\n";
        if (!includes.empty())
            result.content.push_back('\n');
        result.content += bodies;
        const auto map = SourceMapBuilder::map_function_header(
            result.content, map_functions, map_context(input, render_context.source_namespace_name));
        if (!map)
            return std::unexpected(map.error());
        result.map = *map;
        return result;
    }

    static void append_header_fragment(std::string_view fragment, std::string_view function_id,
                                       std::set<std::string>& includes, std::string& bodies) {
        std::string body;
        std::size_t cursor{};
        while (cursor <= fragment.size()) {
            const auto line_end = fragment.find('\n', cursor);
            auto line = fragment.substr(cursor, line_end == std::string_view::npos ? std::string_view::npos
                                                                                   : line_end - cursor);
            if (!line.empty() && line.back() == '\r')
                line.remove_suffix(1U);
            if (line.starts_with("#include "))
                includes.emplace(line);
            else if (line != "#pragma once")
                body.append(line).push_back('\n');
            if (line_end == std::string_view::npos)
                break;
            cursor = line_end + 1U;
        }
        if (body.empty())
            return;
        bodies += "// <recode-function id=\"";
        bodies.append(function_id);
        bodies += "\">\n";
        bodies += body;
        if (bodies.back() != '\n')
            bodies.push_back('\n');
        bodies += "// </recode-function>\n\n";
    }

    [[nodiscard]] static core::Result<FunctionRenderResult>
    render_function_implementation(const core::SourceMaterializationInput& input,
                                   const GeneratedSourceTextContext& render_context, std::stop_token stop) {
        std::unordered_map<std::string, const core::FunctionSnapshot*> functions_by_id;
        functions_by_id.reserve(input.functions.size());
        for (const auto& function : input.functions)
            if (!functions_by_id.emplace(function.key.entity.value(), std::addressof(function)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Materialization input contains duplicate function identities",
                                                   {}});
        std::unordered_map<std::string, const core::Decompilation*> decompilations_by_id;
        decompilations_by_id.reserve(input.decompilations.size());
        for (const auto& decompilation : input.decompilations)
            if (!decompilations_by_id.emplace(decompilation.function.entity.value(), std::addressof(decompilation))
                     .second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Materialization input contains duplicate decompilation identities",
                                                   {}});
        std::unordered_map<std::string, const core::SourceMaterializationFunctionArtifact*> artifacts_by_id;
        artifacts_by_id.reserve(input.function_artifacts.size());
        for (const auto& artifact : input.function_artifacts)
            if (!artifacts_by_id.emplace(artifact.function_id, std::addressof(artifact)).second)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Materialization input contains duplicate function artifacts",
                                                   {}});

        std::vector<const core::DataTypeDescriptor*> source_name_types;
        source_name_types.reserve(input.types.size());
        for (const auto& type : input.types)
            if (render_context.type_source_paths_by_id.contains(type.id))
                source_name_types.push_back(std::addressof(type));
        std::ranges::sort(source_name_types, [](const auto* left, const auto* right) {
            return std::tie(left->name, left->namespace_name, left->id) <
                   std::tie(right->name, right->namespace_name, right->id);
        });

        std::set<std::string> includes;
        std::unordered_set<std::string> current_function_header_paths;
        std::filesystem::path header_path;
        if (input.include_paired_header) {
            header_path = input.paired_header_relative_path.empty()
                              ? std::filesystem::path{input.file.relative_path}.replace_extension(".h")
                              : std::filesystem::path{input.paired_header_relative_path};
            if (header_path.empty() || header_path.is_absolute() || header_path.has_root_name())
                return std::unexpected(
                    core::Error{core::DiagnosticCode::invalid_argument,
                                "Function implementation requires a project-relative declaration header",
                                {}});
            includes.emplace("#include \"" + header_path.generic_string() + "\"");
            current_function_header_paths.emplace(header_path.generic_string());
        }
        for (const auto& dependency : input.dependency_files) {
            if (stop.stop_requested())
                return std::unexpected(
                    core::Error{core::DiagnosticCode::cancelled, "Source materialization was cancelled", {}});
            if (dependency.relative_path.empty() || !dependency.relative_path.ends_with(".h"))
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function dependencies must be generated header files",
                                                   {}});
            if (!input.include_paired_header || dependency.relative_path != header_path.generic_string())
                includes.emplace("#include \"" + dependency.relative_path + "\"");
            if (dependency.relative_path.ends_with(".h"))
                current_function_header_paths.emplace(std::filesystem::path{dependency.relative_path}.generic_string());
        }

        const auto collect_source_includes = [&](std::string_view source, std::string_view current_path) {
            std::unordered_set<std::string> current_dependency_header_names;
            for (const auto& dependency : input.dependency_files) {
                if (dependency.relative_path.ends_with(".h"))
                    current_dependency_header_names.emplace(
                        std::filesystem::path{dependency.relative_path}.filename().generic_string());
            }
            std::istringstream lines{std::string{source}};
            std::string line;
            while (std::getline(lines, line)) {
                if (!line.empty() && line.back() == '\r')
                    line.pop_back();
                const auto first = line.find_first_not_of(" \t");
                if (first == std::string::npos || !std::string_view{line}.substr(first).starts_with("#include"))
                    continue;
                const auto directive = line.substr(first);
                const auto quote_start = directive.find('"');
                const auto quote_end =
                    quote_start == std::string::npos ? std::string::npos : directive.find('"', quote_start + 1U);
                if (quote_start != std::string::npos && quote_end != std::string::npos &&
                    std::filesystem::path{directive.substr(quote_start + 1U, quote_end - quote_start - 1U)}
                            .generic_string() == current_path)
                    continue;
                if (quote_start != std::string::npos && quote_end != std::string::npos) {
                    const auto include_path =
                        std::filesystem::path{directive.substr(quote_start + 1U, quote_end - quote_start - 1U)}
                            .generic_string();
                    if (include_path.starts_with("functions/") && include_path.ends_with(".h") &&
                        !current_function_header_paths.contains(include_path))
                        continue; // The prepared artifact may still name a function's former standalone header.
                    const auto path = std::filesystem::path{include_path};
                    if ((include_path.starts_with("classes/") || include_path.starts_with("types/") ||
                         include_path.starts_with("globals/")) && include_path.ends_with(".h") &&
                        current_dependency_header_names.contains(path.filename().generic_string()) &&
                        std::none_of(input.dependency_files.begin(), input.dependency_files.end(),
                                     [&](const auto& dependency) {
                                         return std::filesystem::path{dependency.relative_path}.generic_string() ==
                                                include_path;
                                     }))
                        continue; // Grouping can move a generated header while a prepared body retains its old path.
                }
                includes.emplace(directive);
            }
        };
        std::set<std::string> implicit_global_declarations;
        // Return address-cell evidence for this member only; a later member can declare a same-named local.
        const auto remove_source_preamble = [&](std::string_view source, std::vector<std::string>& address_cells) {
            std::string body;
            std::istringstream lines{std::string{source}};
            std::string line;
            bool in_preamble = true;
            while (std::getline(lines, line)) {
                const auto first = line.find_first_not_of(" \t");
                if (first != std::string::npos && std::string_view{line}.substr(first).starts_with("#include"))
                    continue;
                if (in_preamble && !line.empty()) {
                    // The artifact composer emits address-backed implicit storage before its namespace and body.
                    // Keep it at file scope when multiple prepared functions are collected in one physical file.
                    constexpr std::string_view prefix{"inline ::std::uintptr_t "};
                    constexpr std::string_view suffix{"{};"};
                    const auto end = line.find_last_not_of(" \t\r");
                    const auto declaration = end == std::string::npos ? std::string_view{}
                                                                     : std::string_view{line}.substr(0U, end + 1U);
                    if (declaration.starts_with(prefix) && declaration.ends_with(suffix)) {
                        const auto name = declaration.substr(prefix.size(), declaration.size() - prefix.size() -
                                                                         suffix.size());
                        if (!name.empty() && TypeRendering::source_identifier(name) == name) {
                            implicit_global_declarations.emplace(declaration);
                            address_cells.emplace_back(name);
                            continue;
                        }
                    }
                    const auto pointer_marker = declaration.find(verified_pointer_fallback_comment);
                    if (declaration.starts_with("inline constexpr unsigned char ") &&
                        declaration.ends_with(verified_byte_storage_comment)) {
                        implicit_global_declarations.emplace(declaration);
                        continue;
                    }
                    if (pointer_marker != std::string_view::npos &&
                        pointer_marker + verified_pointer_fallback_comment.size() == declaration.size()) {
                        // The marker distinguishes this generated file-scope declaration from arbitrary function text.
                        const auto pointer_declaration = declaration.substr(0U, pointer_marker);
                        if (pointer_declaration.starts_with("inline ") && pointer_declaration.ends_with(suffix)) {
                            const auto body = pointer_declaration.substr(
                                std::string_view{"inline "}.size(), pointer_declaration.size() -
                                                                       std::string_view{"inline "}.size() -
                                                                       suffix.size());
                            const auto name_start = body.find_last_of(" \t");
                            if (name_start != std::string_view::npos && name_start + 1U < body.size()) {
                                const auto type_spelling = body.substr(0U, name_start);
                                const auto name = body.substr(name_start + 1U);
                                if (is_safe_pointer_type_spelling(type_spelling) &&
                                    TypeRendering::source_identifier(name) == name) {
                                    implicit_global_declarations.emplace(declaration);
                                    continue;
                                }
                            }
                        }
                    }
                    if (first != std::string::npos && line[first] != '\r' &&
                        !std::string_view{line}.substr(first).starts_with("//"))
                        in_preamble = false;
                }
                body += line + "\n";
            }
            return body;
        };
        const auto strip_function_namespace = [](std::string& body, std::string_view name_space) {
            if (name_space.empty())
                return;
            const auto opening = TypeRendering::open_source_namespace(name_space);
            if (!opening.empty())
                if (const auto position = body.find(opening); position != std::string::npos)
                    body.erase(position, opening.size());
            const auto closing = TypeRendering::close_source_namespace(name_space);
            if (!closing.empty())
                if (const auto position = body.rfind(closing); position != std::string::npos)
                    body.erase(position, closing.size());
        };
        const auto leading_function_namespace = [](std::string_view body) {
            std::istringstream lines{std::string{body}};
            std::string line;
            while (std::getline(lines, line)) {
                const auto first = line.find_first_not_of(" \t\r");
                if (first == std::string::npos)
                    continue;
                const auto content = std::string_view{line}.substr(first);
                if (content.starts_with("//") || content.starts_with("#include"))
                    continue;
                if (!content.starts_with("namespace ") || !content.ends_with("{"))
                    return std::string{};
                const auto name_begin = std::string_view{"namespace "}.size();
                auto name_end = content.size() - 1U;
                while (name_end > name_begin && (content[name_end - 1U] == ' ' || content[name_end - 1U] == '\t'))
                    --name_end;
                return name_end <= name_begin ? std::string{}
                                              : std::string{content.substr(name_begin, name_end - name_begin)};
            }
            return std::string{};
        };
        const auto strip_leading_function_namespace_wrappers =
            [&strip_function_namespace, &leading_function_namespace](std::string& body) {
            while (true) {
                const auto wrapped_namespace = leading_function_namespace(body);
                if (wrapped_namespace.empty())
                    return;
                const auto opening = TypeRendering::open_source_namespace(wrapped_namespace);
                const auto closing = TypeRendering::close_source_namespace(wrapped_namespace);
                if (opening.empty() || closing.empty() || body.find(opening) == std::string::npos ||
                    body.rfind(closing) == std::string::npos)
                    return;
                strip_function_namespace(body, wrapped_namespace);
            }
        };

        struct RenderedDefinition final {
            std::string entity_id;
            std::string name_space;
            std::string name;
            std::string body;
            std::vector<core::SourceMaterializationFunctionFieldMapping> fields;
            std::size_t source_offset{};
            std::size_t source_end{};
            std::size_t manual_order{};
        };
        FunctionRenderResult result;
        std::optional<std::string> preferred_function_namespace;
        bool has_function_namespace{};
        bool mixed_function_namespaces{};
        for (const auto& member : input.file.members) {
            const auto function = functions_by_id.find(member.entity_id);
            if (function == functions_by_id.end())
                continue;
            if (!has_function_namespace) {
                preferred_function_namespace = function->second->namespace_name;
                has_function_namespace = true;
            } else if (preferred_function_namespace != function->second->namespace_name) {
                mixed_function_namespaces = true;
                break;
            }
        }
        if (mixed_function_namespaces)
            preferred_function_namespace.reset();
        const auto preferred_namespace = preferred_function_namespace
                                             ? std::optional<std::string_view>{*preferred_function_namespace}
                                             : std::nullopt;
        const auto native_spellings = native_type_spellings(input.types, render_context, preferred_namespace);
        if (native_spellings.truncated)
            result.diagnostics.push_back(
                "Native C type spelling adaptation reached the 8,192-name per-file budget");
        // Raw-offset spellings are a Ghidra fallback for members missing from the selected type closure. Preserve
        // any field already declared by a structure in this bounded closure so edited/imported types stay usable.
        std::vector<std::string_view> declared_member_names;
        constexpr std::size_t maximum_declared_member_names{131072U};
        bool declared_member_names_truncated{};
        for (const auto& type : input.types) {
            if (type.kind != core::DataTypeKind::structure && type.kind != core::DataTypeKind::union_type)
                continue;
            for (const auto& field : type.fields) {
                if (!field.name.empty()) {
                    if (declared_member_names.size() >= maximum_declared_member_names) {
                        declared_member_names_truncated = true;
                        break;
                    }
                    declared_member_names.push_back(field.name);
                }
            }
            if (declared_member_names_truncated)
                break;
        }
        if (declared_member_names_truncated)
            result.diagnostics.push_back(
                "Declared member-name preservation reached the 131,072-name per-file budget");
        std::ranges::sort(declared_member_names);
        declared_member_names.erase(std::unique(declared_member_names.begin(), declared_member_names.end()),
                                    declared_member_names.end());
        std::vector<RenderedDefinition> definitions;
        definitions.reserve(input.file.members.size());
        std::vector<core::FunctionSnapshot> map_functions;
        map_functions.reserve(input.file.members.size());
        for (std::size_t ordinal{}; ordinal < input.file.members.size(); ++ordinal) {
            const auto& member = input.file.members[ordinal];
            if (stop.stop_requested())
                return std::unexpected(
                    core::Error{core::DiagnosticCode::cancelled, "Source materialization was cancelled", {}});
            if (member.role != core::GeneratedSourceEntityRole::definition)
                return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                   "Function implementation files accept definition memberships only",
                                                   {}});
            const auto function = functions_by_id.find(member.entity_id);
            const auto artifact = artifacts_by_id.find(member.entity_id);
            const auto decompilation = decompilations_by_id.find(member.entity_id);
            if (function == functions_by_id.end() ||
                (artifact == artifacts_by_id.end() &&
                 (decompilation == decompilations_by_id.end() ||
                  decompilation->second->status != core::DecompilationStatus::complete ||
                  decompilation->second->c_source.empty())) ||
                (artifact != artifacts_by_id.end() && artifact->second->source.empty())) {
                result.native_refresh_entities.push_back(member.entity_id);
                continue;
            }
            auto mapped_function = *function->second;
            const auto signature =
                mapped_function.signature ? mapped_function.signature
                : artifact != artifacts_by_id.end() && artifact->second->signature ? artifact->second->signature
                : decompilation != decompilations_by_id.end() ? decompilation->second->recovered_signature
                                                              : std::nullopt;
            const bool artifact_signature_differs = signature && artifact != artifacts_by_id.end() &&
                artifact->second->signature &&
                (signature->return_type.value() != artifact->second->signature->return_type.value() ||
                 signature->parameters.size() != artifact->second->signature->parameters.size() ||
                 !std::ranges::equal(signature->parameters, artifact->second->signature->parameters,
                                     [](const auto& left, const auto& right) {
                                         return left.type.value() == right.type.value();
                                     }));
            mapped_function.signature = signature;
            const auto source = artifact != artifacts_by_id.end() ? std::string_view{artifact->second->source}
                                                                  : std::string_view{decompilation->second->c_source};
            const bool uses_wrapped_array_signature = signature && !mapped_function.external &&
                render_context.find_type &&
                (TypeRendering::fixed_byte_array_pointer_extent(signature->return_type.value(),
                                                                 render_context.find_type).has_value() ||
                 std::ranges::any_of(signature->parameters, [&](const auto& parameter) {
                     return TypeRendering::fixed_byte_array_pointer_extent(parameter.type.value(),
                                                                            render_context.find_type).has_value();
                 }));
            collect_source_includes(source, input.file.relative_path);
            if (artifact != artifacts_by_id.end()) {
                for (const auto& imported_header : artifact->second->imported_library_header_paths) {
                    const std::filesystem::path path{imported_header};
                    if (imported_header.empty() || imported_header.find_first_of("\"\r\n") != std::string::npos ||
                        path.is_absolute() || path.has_root_name() ||
                        std::ranges::any_of(path, [](const auto& component) { return component == ".."; }))
                        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument,
                                                           "Imported library header path is invalid", {}});
                    includes.emplace("#include \"" + path.generic_string() + "\"");
                }
            }
            const auto declaration_start = GeneratedSourceTextBuilder::function_body_start(source);
            const auto definition_open = source.find('{', declaration_start);
            const auto declaration = source.substr(declaration_start, definition_open - declaration_start);
            const bool re_render_declaration = uses_wrapped_array_signature || artifact_signature_differs ||
                                               declaration.find("(void...)") != std::string_view::npos;
            const bool has_hidden_return =
                (artifact != artifacts_by_id.end() && artifact->second->has_hidden_return_parameter) ||
                (decompilation != decompilations_by_id.end() && decompilation->second->has_hidden_return_parameter);
            auto definition = artifact != artifacts_by_id.end() && !re_render_declaration
                                  ? std::string{source}
                                  : GeneratedSourceTextBuilder::render_function_definition(
                                        mapped_function, source, signature, render_context, has_hidden_return);
            if (definition.empty()) {
                result.native_refresh_entities.push_back(member.entity_id);
                result.diagnostics.push_back("No complete native C function definition was available for " +
                                             member.entity_id);
                continue;
            }
            definition = GeneratedSourceTextBuilder::rewrite_nested_parameter_member_paths_in_function(
                definition, signature, render_context);
            std::vector<std::string> address_cells;
            definition = remove_source_preamble(definition, address_cells);
            std::ranges::sort(address_cells);
            static_cast<void>(SourceTextRewriter::rewrite_native_type_id_spellings(definition));
            constexpr std::size_t maximum_definition_bytes = 72U * 1024U * 1024U;
            if (decompilation != decompilations_by_id.end()) {
                const auto opaque_pointer_facts =
                    core::source_materialization_opaque_pointer_facts(*decompilation->second);
                static_cast<void>(SourceTextRewriter::rewrite_opaque_void_pointer_expressions(
                    definition, opaque_pointer_facts, maximum_definition_bytes));
            }
            std::vector<std::string> enum_index_variables;
            const auto find_type_by_identity_or_source_name = [&render_context, &source_name_types](
                                                                  std::string_view type_name)
                -> const core::DataTypeDescriptor* {
                if (render_context.find_type)
                    if (const auto* found = render_context.find_type(type_name))
                        return found;

                while (type_name.starts_with("::"))
                    type_name.remove_prefix(2U);

                // Some recovered temporary locals retain only the rendered type spelling, while parameters and
                // committed locals carry the stable descriptor ID. Resolve that exact qualified name inside this
                // file's already bounded type closure; do not scan the project catalog or guess an unqualified name.
                const auto separator = type_name.rfind("::");
                const auto name_space = separator == std::string_view::npos
                                            ? std::string_view{}
                                            : type_name.substr(0U, separator);
                const auto name = separator == std::string_view::npos ? type_name : type_name.substr(separator + 2U);
                const auto exact = std::lower_bound(
                    source_name_types.begin(), source_name_types.end(), std::pair{name, name_space},
                    [](const core::DataTypeDescriptor* type, const auto& key) {
                        return std::tuple{std::string_view{type->name}, std::string_view{type->namespace_name}} <
                               std::tuple{key.first, key.second};
                    });
                const auto duplicate = exact == source_name_types.end() ? source_name_types.end() : std::next(exact);
                if (exact != source_name_types.end() && (*exact)->name == name &&
                    (*exact)->namespace_name == name_space &&
                    (duplicate == source_name_types.end() || (*duplicate)->name != name ||
                     (*duplicate)->namespace_name != name_space))
                    return *exact;

                // When multiple imports share a display name, use the complete spelling emitted by the same type
                // renderer that produced this declaration. Do not guess from an unqualified leaf name.
                if (!render_context.source_type_spelling)
                    return nullptr;
                auto normalized = type_name;
                while (normalized.starts_with("::"))
                    normalized.remove_prefix(2U);
                const core::DataTypeDescriptor* match{};
                for (const auto* candidate : source_name_types) {
                    const auto spelling_storage = render_context.source_type_spelling(candidate->id);
                    auto spelling = std::string_view{spelling_storage};
                    while (spelling.starts_with("::"))
                        spelling.remove_prefix(2U);
                    if (spelling != normalized)
                        continue;
                    if (match != nullptr)
                        return nullptr;
                    match = candidate;
                }
                return match;
            };
            const auto is_enum_type = [&render_context, &find_type_by_identity_or_source_name](
                                          std::string_view type_id) {
                std::set<std::string> visited;
                auto current = std::string{type_id};
                while (!current.empty() && visited.emplace(current).second) {
                    const auto* type = find_type_by_identity_or_source_name(current);
                    if (!type)
                        return false;
                    if (type->kind == core::DataTypeKind::enumeration)
                        return true;
                    if (type->kind != core::DataTypeKind::typedef_type)
                        return false;
                    current = type->element_type;
                }
                return false;
            };
            const std::function<const core::DataTypeDescriptor*(std::string_view)> find_expression_type =
                find_type_by_identity_or_source_name;
            const auto resolved_namespace =
                artifact != artifacts_by_id.end() ? std::string_view{artifact->second->resolved_namespace}
                                                  : std::string_view{};
            const auto qualified_name = resolved_namespace.empty()
                                            ? TypeRendering::source_qualified_function_name(
                                                  mapped_function.name, mapped_function.namespace_name,
                                                  render_context.source_namespace_name)
                                            : TypeRendering::source_qualified_function_name(
                                                  TypeRendering::source_function_identifier(mapped_function.name),
                                                  resolved_namespace);
            const auto namespace_separator = qualified_name.rfind("::");
            const auto lookup_namespace = !(signature && signature->this_call) &&
                                          namespace_separator != std::string::npos
                ? std::string_view{qualified_name}.substr(0U, namespace_separator)
                : std::string_view{};
            FunctionExpressionTypes expression_types{find_expression_type, render_context.target_pointer_size,
                                                     lookup_namespace};
            for (const auto& variable : mapped_function.variables)
                expression_types.add(TypeRendering::source_identifier(variable.name), variable.type.value());
            if (signature)
                for (const auto& parameter : signature->parameters)
                    expression_types.add(TypeRendering::source_identifier(parameter.name), parameter.type.value());
            if (const auto receiver = GeneratedSourceTextBuilder::native_thiscall_receiver_pointee_name(definition))
                expression_types.add("this_", *receiver + "*");
            const auto native_locals = SourceTextRewriter::collect_simple_declared_variables(
                definition, maximum_definition_bytes);
            for (const auto& local : native_locals)
                expression_types.add(local.name, local.type_spelling, local.array_rank);
            for (const auto& global : input.globals) {
                auto type = global.type_id;
                const auto* descriptor = type.empty() ? nullptr : find_type_by_identity_or_source_name(type);
                if ((type.empty() || !descriptor || descriptor->kind == core::DataTypeKind::void_type ||
                     (descriptor->kind == core::DataTypeKind::unknown && descriptor->size == 0U)) &&
                    (global.size == 1U || global.size == 2U || global.size == 4U || global.size == 8U))
                    type = "type.uint" + std::to_string(global.size);
                expression_types.add_global(TypeRendering::source_global_qualified_name(
                    global.name, global.namespace_name, global.id, render_context.source_namespace_name), type);
            }
            const auto resolve_alias = [&find_type_by_identity_or_source_name](
                                           const core::DataTypeDescriptor* type) {
                for (std::size_t depth{}; type && type->kind == core::DataTypeKind::typedef_type && depth < 32U;
                     ++depth)
                    type = find_type_by_identity_or_source_name(type->element_type);
                return type;
            };
            std::vector<std::pair<std::string, std::string>> single_function_pointer_wrappers;
            single_function_pointer_wrappers.reserve(native_locals.size());
            for (const auto& local : native_locals) {
                auto type_spelling = std::string_view{local.type_spelling};
                while (!type_spelling.empty() && std::isspace(static_cast<unsigned char>(type_spelling.back())) != 0)
                    type_spelling.remove_suffix(1U);
                std::size_t pointer_depth{};
                while (!type_spelling.empty() && type_spelling.back() == '*') {
                    type_spelling.remove_suffix(1U);
                    ++pointer_depth;
                    while (!type_spelling.empty() &&
                           std::isspace(static_cast<unsigned char>(type_spelling.back())) != 0)
                        type_spelling.remove_suffix(1U);
                }
                if (pointer_depth != 1U)
                    continue;
                while (type_spelling.starts_with("const "))
                    type_spelling.remove_prefix(6U);
                while (type_spelling.starts_with("volatile "))
                    type_spelling.remove_prefix(9U);
                const auto* wrapper = resolve_alias(find_type_by_identity_or_source_name(type_spelling));
                if (wrapper == nullptr || wrapper->kind != core::DataTypeKind::structure || wrapper->fields.size() != 1U)
                    continue;
                const auto& slot_field = wrapper->fields.front();
                if (slot_field.name.empty() || slot_field.offset != 0U || slot_field.bit_size != 0U)
                    continue;
                const auto* slots = resolve_alias(find_type_by_identity_or_source_name(slot_field.type_id));
                if (slots == nullptr || slots->kind != core::DataTypeKind::array || slots->element_count != 1U ||
                    slots->element_type.empty())
                    continue;
                const auto* slot = resolve_alias(find_type_by_identity_or_source_name(slots->element_type));
                if (slot == nullptr || slot->kind != core::DataTypeKind::pointer || slot->element_type.empty())
                    continue;
                const auto* pointee = resolve_alias(find_type_by_identity_or_source_name(slot->element_type));
                if (pointee == nullptr || pointee->kind != core::DataTypeKind::function_definition)
                    continue;
                single_function_pointer_wrappers.emplace_back(
                    local.name, TypeRendering::source_identifier(slot_field.name));
            }
            const auto resolve_member = [&expression_types](auto receiver, auto member, bool pointer) {
                return expression_types.member_of(receiver, member, pointer);
            };
            const auto omitted_aggregate_member_accesses = [&render_context, &find_type_by_identity_or_source_name](
                                                                std::string_view root_name,
                                                                std::string_view root_type_id,
                                                                bool root_is_pointer_override = false)
                -> std::vector<OmittedAggregateMemberAccess> {
                std::vector<OmittedAggregateMemberAccess> result;
                if (root_name.empty() || root_type_id.empty() || !render_context.find_type_source_path ||
                    !render_context.source_type_spelling)
                    return result;
                const auto resolve_typedef = [&find_type_by_identity_or_source_name](std::string_view identity) {
                    std::set<std::string> visited;
                    auto current = std::string{identity};
                    while (!current.empty() && visited.emplace(current).second) {
                        const auto* type = find_type_by_identity_or_source_name(current);
                        if (type == nullptr || type->kind != core::DataTypeKind::typedef_type)
                            return type;
                        current = type->element_type;
                    }
                    return static_cast<const core::DataTypeDescriptor*>(nullptr);
                };
                const auto* root_type = resolve_typedef(root_type_id);
                if (root_type == nullptr)
                    return result;
                const bool root_is_pointer = root_is_pointer_override ||
                                             root_type->kind == core::DataTypeKind::pointer;
                if (root_type->kind == core::DataTypeKind::pointer)
                    root_type = resolve_typedef(root_type->element_type);
                if (root_type == nullptr ||
                    (root_type->kind != core::DataTypeKind::structure &&
                     root_type->kind != core::DataTypeKind::union_type))
                    return result;
                const auto owner_path = render_context.find_type_source_path(root_type->id);
                if (!owner_path)
                    return result;
                const auto omitted = render_context.omitted_header_dependencies.find(*owner_path);
                if (omitted == render_context.omitted_header_dependencies.end())
                    return result;
                const auto emitted_root_name = TypeRendering::source_identifier(root_name);
                for (const auto& field : root_type->fields) {
                    if (field.name.empty() || field.type_id.empty())
                        continue;
                    const auto* field_type = resolve_typedef(field.type_id);
                    if (field_type == nullptr ||
                        (field_type->kind != core::DataTypeKind::structure &&
                         field_type->kind != core::DataTypeKind::union_type))
                        continue;
                    const auto field_path = render_context.find_type_source_path(field_type->id);
                    if (!field_path || !omitted->second.contains(*field_path))
                        continue;
                    result.push_back({.root_name = emitted_root_name,
                                      .member_name = TypeRendering::source_identifier(field.name),
                                      .aggregate_type = render_context.source_type_spelling(field.type_id),
                                      .root_is_pointer = root_is_pointer});
                }
                return result;
            };
            std::vector<OmittedAggregateMemberAccess> erased_aggregate_members;
            for (const auto& variable : mapped_function.variables) {
                const auto additions = omitted_aggregate_member_accesses(variable.name, variable.type.value());
                erased_aggregate_members.insert(erased_aggregate_members.end(), additions.begin(), additions.end());
            }
            if (signature)
                for (const auto& parameter : signature->parameters) {
                    const auto additions = omitted_aggregate_member_accesses(parameter.name, parameter.type.value());
                    erased_aggregate_members.insert(erased_aggregate_members.end(), additions.begin(), additions.end());
                }
            for (const auto& local : native_locals) {
                auto type_spelling = std::string_view{local.type_spelling};
                while (!type_spelling.empty() && std::isspace(static_cast<unsigned char>(type_spelling.back())) != 0)
                    type_spelling.remove_suffix(1U);
                bool pointer{};
                while (!type_spelling.empty() && type_spelling.back() == '*') {
                    pointer = true;
                    type_spelling.remove_suffix(1U);
                    while (!type_spelling.empty() &&
                           std::isspace(static_cast<unsigned char>(type_spelling.back())) != 0)
                        type_spelling.remove_suffix(1U);
                }
                if (!pointer)
                    continue;
                while (type_spelling.starts_with("const "))
                    type_spelling.remove_prefix(6U);
                while (type_spelling.starts_with("volatile "))
                    type_spelling.remove_prefix(9U);
                const auto* local_type = find_type_by_identity_or_source_name(type_spelling);
                if (local_type == nullptr)
                    continue;
                const auto additions = omitted_aggregate_member_accesses(local.name, local_type->id, true);
                erased_aggregate_members.insert(erased_aggregate_members.end(), additions.begin(), additions.end());
            }
            const auto add_enum_index_variable = [&enum_index_variables, &is_enum_type](std::string_view name,
                                                                                        std::string_view type_id) {
                if (name.empty() || !is_enum_type(type_id))
                    return;
                const auto emitted_name = TypeRendering::source_identifier(name);
                if (!emitted_name.empty() && std::ranges::find(enum_index_variables, emitted_name) ==
                                                 enum_index_variables.end())
                    enum_index_variables.push_back(emitted_name);
            };
            for (const auto& variable : mapped_function.variables)
                add_enum_index_variable(variable.name, variable.type.value());
            if (signature)
                for (const auto& parameter : signature->parameters)
                    add_enum_index_variable(parameter.name, parameter.type.value());
            const auto recovered_enum_locals = SourceTextRewriter::collect_declared_variables_of_type(
                definition, is_enum_type, maximum_definition_bytes);
            for (const auto& name : recovered_enum_locals)
                if (std::ranges::find(enum_index_variables, name) == enum_index_variables.end())
                    enum_index_variables.push_back(name);
            if (!native_spellings.namespace_paths.current_by_original.empty()) {
                const auto render_source_namespace = [&](std::string_view name_space) {
                    return render_context.source_namespace_name
                               ? render_context.source_namespace_name(name_space)
                               : TypeRendering::source_namespace_name(name_space);
                };
                auto rewritten = SourceTextRewriter::rewrite_namespace_qualified_names_bounded(
                    std::move(definition), native_spellings.namespace_paths, render_source_namespace,
                    maximum_definition_bytes);
                if (rewritten)
                    definition = std::move(*rewritten);
                else
                    result.diagnostics.push_back(
                        "Native type namespace adaptation exceeded the 72 MiB definition budget for " +
                        member.entity_id);
            }
            static_cast<void>(SourceTextRewriter::rewrite_native_type_spellings(
                definition, native_spellings.values, maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_single_field_pointer_aggregate_assignments(
                definition, single_function_pointer_wrappers, maximum_definition_bytes));
            const auto collect_global_spellings = [&](bool string_globals) {
                std::map<std::string, std::string, std::less<>> unique_spellings;
                std::set<std::string, std::less<>> ambiguous_spellings;
                for (const auto& global : input.globals) {
                    const auto* type = resolve_alias(find_type_by_identity_or_source_name(global.type_id));
                    if (type == nullptr)
                        continue;
                    const bool is_string = TypeRendering::is_string_type_name(type->name);
                    bool matches = string_globals ? is_string : false;
                    if (!string_globals && type->kind == core::DataTypeKind::array && !type->element_type.empty()) {
                        const auto* element = resolve_alias(find_type_by_identity_or_source_name(type->element_type));
                        matches = element != nullptr && element->kind == core::DataTypeKind::pointer;
                    }
                    if (!matches)
                        continue;
                    auto qualified = TypeRendering::source_global_qualified_name(
                        global.name, global.namespace_name, global.id, render_context.source_namespace_name);
                    const auto separator = qualified.rfind("::");
                    const auto identifier = separator == std::string::npos ? qualified
                                                                           : qualified.substr(separator + 2U);
                    if (identifier.empty() || ambiguous_spellings.contains(identifier))
                        continue;
                    const auto [found, inserted] = unique_spellings.emplace(identifier, qualified);
                    if (!inserted && found->second != qualified) {
                        unique_spellings.erase(found);
                        ambiguous_spellings.emplace(identifier);
                    }
                }
                std::vector<std::pair<std::string, std::string>> result;
                result.reserve(unique_spellings.size());
                for (auto& [identifier, qualified] : unique_spellings)
                    result.emplace_back(identifier, std::move(qualified));
                return result;
            };
            const auto pointer_array_globals = collect_global_spellings(false);
            const auto string_globals = collect_global_spellings(true);
            static_cast<void>(SourceTextRewriter::rewrite_pointer_array_global_assignment_targets(
                definition, pointer_array_globals, maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_string_global_references(
                definition, string_globals, maximum_definition_bytes));
            if (signature && render_context.find_type && render_context.source_type_spelling) {
                const auto resolve_alias = [&render_context](std::string_view id) {
                    std::set<std::string_view> visited;
                    while (!id.empty() && visited.emplace(id).second) {
                        const auto* type = render_context.find_type(id);
                        if (!type || type->kind != core::DataTypeKind::typedef_type)
                            return type;
                        id = type->element_type;
                    }
                    return static_cast<const core::DataTypeDescriptor*>(nullptr);
                };
                const auto union_member = [&](std::string_view spelling, std::string_view operand) -> std::string {
                    if (spelling.starts_with("::"))
                        spelling.remove_prefix(2U);
                    const auto parameter = std::ranges::find_if(signature->parameters, [&](const auto& candidate) {
                        return TypeRendering::source_identifier(candidate.name) == operand;
                    });
                    if (parameter == signature->parameters.end())
                        return {};
                    const auto* source_type = resolve_alias(parameter->type.value());
                    if (!source_type || (source_type->kind != core::DataTypeKind::signed_integer &&
                                         source_type->kind != core::DataTypeKind::unsigned_integer))
                        return {};
                    std::vector<const core::DataTypeDescriptor*> targets;
                    for (const auto& type : input.types) {
                        if (type.kind != core::DataTypeKind::typedef_type &&
                            type.kind != core::DataTypeKind::union_type)
                            continue;
                        const auto name = render_context.source_type_spelling(type.id);
                        auto unrooted = std::string_view{name};
                        if (unrooted.starts_with("::"))
                            unrooted.remove_prefix(2U);
                        auto declared_name = render_context.source_type_name
                                                 ? render_context.source_type_name(type)
                                                 : TypeRendering::source_identifier(type.name);
                        auto declared_namespace = render_context.source_namespace_name
                                                      ? render_context.source_namespace_name(type.namespace_name)
                                                      : TypeRendering::source_namespace_name(type.namespace_name);
                        if (!declared_namespace.empty())
                            declared_name = declared_namespace + "::" + declared_name;
                        if (declared_name.starts_with("::"))
                            declared_name.erase(0U, 2U);
                        // Native decompiler C text retains the archived cast spelling even when project-wide source
                        // collision handling assigns a different emitted alias to this descriptor. Match the exact
                        // persisted name and namespace as a final lookup key; later layout checks still require every
                        // matching identity to prove the same unique scalar member before rewriting the cast.
                        auto archived_name = TypeRendering::source_qualified_name(type.name, type.namespace_name);
                        if (archived_name.starts_with("::"))
                            archived_name.erase(0U, 2U);
                        if (unrooted != spelling && declared_name != spelling && archived_name != spelling)
                            continue;
                        const auto* resolved = resolve_alias(type.id);
                        if (!resolved || resolved->kind != core::DataTypeKind::union_type)
                            continue;
                        if (std::ranges::find(targets, resolved) == targets.end())
                            targets.push_back(resolved);
                    }
                    std::string selected_name;
                    for (const auto* target : targets) {
                        if (target->size != source_type->size || target->size == 0U)
                            continue;
                        const core::DataTypeField* selected{};
                        for (const auto& field : target->fields) {
                            if (field.offset != 0U || field.bit_size != 0U)
                                continue;
                            const auto* field_type = resolve_alias(field.type_id);
                            if (!field_type || field_type->kind != source_type->kind ||
                                field_type->size != source_type->size)
                                continue;
                            const auto member_size = TypeRendering::source_object_size(
                                field.type_id, render_context.find_type, render_context.target_pointer_size,
                                render_context.target_wchar_size);
                            const auto recovered_member_size = member_size.value_or(field.length);
                            if (recovered_member_size != target->size ||
                                (field.length != 0U && field.length != target->size))
                                continue;
                            if (selected || field.name.empty()) {
                                selected = nullptr;
                                break;
                            }
                            selected = &field;
                        }
                        if (selected == nullptr)
                            continue;
                        const auto member_name = TypeRendering::source_identifier(selected->name);
                        if (selected_name.empty())
                            selected_name = member_name;
                        else if (selected_name != member_name)
                            return {};
                    }
                    return selected_name;
                };
                if (const auto body = definition.find('{'); body != std::string::npos)
                    static_cast<void>(SourceTextRewriter::rewrite_integral_union_casts(
                        definition, body + 1U, maximum_definition_bytes, union_member));
            }
            static_cast<void>(SourceTextRewriter::rewrite_duplicate_namespace_qualifiers(
                definition, maximum_definition_bytes));
            if (signature && is_enum_type(signature->return_type.value()))
                static_cast<void>(SourceTextRewriter::rewrite_enum_class_integer_returns(
                    definition, render_context.source_type_spelling(signature->return_type.value()),
                    maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_raw_subpiece_accesses(
                definition, maximum_definition_bytes, [&](auto receiver, auto member_name, bool pointer) {
                    return resolve_member(receiver, member_name, pointer) != nullptr;
                }));
            static_cast<void>(SourceTextRewriter::rewrite_typed_member_assignments(
                definition, maximum_definition_bytes, [&](auto receiver, auto member_name, bool pointer) {
                    const auto* selected = resolve_member(receiver, member_name, pointer);
                    if (selected == nullptr || !is_enum_type(selected->type_id) || !render_context.source_type_spelling)
                        return std::string{};
                    return render_context.source_type_spelling(selected->type_id);
                 }, [&](auto receiver, auto member_name, bool pointer, std::size_t width) {
                     // `decltype(member)` also works for anonymous pointer descriptors, which need not own a
                     // name or a header. The selected field and slice width still have to prove a complete store.
                     return width == render_context.target_pointer_size
                                ? expression_types.pointer_field_cast(receiver, member_name, pointer, width)
                                : std::string{};
                }));
            static_cast<void>(SourceTextRewriter::rewrite_invalid_integral_reinterpret_casts(
                definition, maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_omitted_aggregate_member_accesses(
                definition, erased_aggregate_members, maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_raw_offset_members(
                definition, maximum_definition_bytes, declared_member_names,
                [&expression_types](std::string_view receiver, std::string_view member, bool pointer) {
                    const auto* resolved = expression_types.member_of(receiver, member, pointer);
                    return resolved == nullptr ? std::string{} : TypeRendering::source_identifier(resolved->name);
                }));
            static_cast<void>(SourceTextRewriter::rewrite_fixed_undefined1_arrays(
                definition, maximum_definition_bytes, GeneratedSourceTextBuilder::function_body_start(definition)));
            static_cast<void>(SourceTextRewriter::rewrite_integer_casted_assignment_targets(
                definition, maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_enum_class_array_indices(
                definition, enum_index_variables, maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_ghidra_float_constants(
                definition, maximum_definition_bytes));
            if (signature && (signature->this_call || signature->calling_convention.name == "__thiscall" ||
                              signature->calling_convention.name == "thiscall")) {
                // Receiver aliases all share the same valid emitted identifier. Imported parameter names can
                // contain invalid prefix bytes and must not be copied into generated C++.
                constexpr std::string_view emitted_receiver_name{"this_"};
                static_cast<void>(SourceTextRewriter::rewrite_implicit_this_identifier(
                    definition, emitted_receiver_name));
            }
            if (artifact != artifacts_by_id.end())
                for (const auto& binding : artifact->second->imported_function_calls)
                    expression_types.add_call_result(binding.call_name, binding.return_type_id);
            static_cast<void>(SourceTextRewriter::rewrite_imported_function_calls(
                definition, artifact != artifacts_by_id.end()
                                ? std::span<const core::SourceMaterializationImportedFunctionCall>{
                                      artifact->second->imported_function_calls}
                                : std::span<const core::SourceMaterializationImportedFunctionCall>{},
                 [&expression_types](auto expression) { return expression_types.is_integral_member(expression); },
                  [&expression_types](auto name) { return expression_types.is_pointer(name); }, address_cells,
                  [&expression_types](auto spelling) { return expression_types.is_pointer_alias(spelling); },
                  [&expression_types](auto name) { return expression_types.is_pointer_width_integer(name); },
                  signature && render_context.source_type_spelling
                      ? render_context.source_type_spelling(signature->return_type.value()) : std::string{},
                  [&expression_types](auto name) { return expression_types.is_global(name); },
                  !input.globals.empty() || source.find("#include \"globals/") != std::string_view::npos));
            if (definition.contains("::re::address_store_value<"))
                includes.emplace("#include \"types/builtins.h\"");
            static_cast<void>(SourceTextRewriter::rewrite_unknown_byte_casts(
                definition, [&expression_types](auto spelling) {
                    return expression_types.is_unknown_byte_type(spelling);
                }, [&expression_types](auto expression) {
                    return expression_types.is_unknown_byte_operand(expression);
                }, [&expression_types](auto spelling) {
                    return expression_types.is_pointer_cast_type(spelling);
                }));
            const auto typed_parameters = typed_function_pointer_parameters(signature, render_context);
            static_cast<void>(SourceTextRewriter::rewrite_erased_indirect_calls(
                definition, maximum_definition_bytes, typed_parameters));
            static_cast<void>(SourceTextRewriter::rewrite_explicit_indirect_string_literal_arguments(definition));
            static_cast<void>(SourceTextRewriter::rewrite_erased_user_operation_calls(
                definition, input.builtin_user_operation_names, maximum_definition_bytes));
            // Native type-namespace adaptation can rewrite the owner path around lambda call operators after the
            // RPC artifact builder has already normalized them. Reapply the token-aware lambda rule at the final
            // materialization layer so a later type-name rewrite cannot restore an invalid `::::owner::` scope.
            if (const auto function_body_open = definition.find('{'); function_body_open != std::string::npos)
                static_cast<void>(SourceTextRewriter::rewrite_lambda_operator_address_qualifiers(
                    definition, function_body_open + 1U));
            static_cast<void>(SourceTextRewriter::rewrite_duplicate_namespace_qualifiers(
                definition, maximum_definition_bytes));
            static_cast<void>(SourceTextRewriter::rewrite_lambda_type_scope_qualifiers(
                definition, maximum_definition_bytes));
            bool adapted_c_string_returns{};
            if (signature && render_context.find_type && render_context.source_type_spelling) {
                const auto* return_type = render_context.find_type(signature->return_type.value());
                const auto* character_type =
                    return_type != nullptr && return_type->kind == core::DataTypeKind::pointer
                        ? render_context.find_type(return_type->element_type)
                        : nullptr;
                // Imported pointers can retain a canonical builtin byte ID even when that child descriptor was
                // omitted from the bounded closure or normalized as unknown; the stable ID still determines the
                // emitted signed/unsigned byte-pointer spelling.
                const auto builtin_byte_target =
                    return_type != nullptr &&
                    return_type->kind == core::DataTypeKind::pointer &&
                    (return_type->element_type == "type.int1" || return_type->element_type == "type.uint1");
                if ((character_type != nullptr && character_type->size == 1U &&
                     (character_type->kind == core::DataTypeKind::signed_integer ||
                      character_type->kind == core::DataTypeKind::unsigned_integer)) ||
                    builtin_byte_target) {
                    const auto pointer_spelling =
                        builtin_byte_target
                            ? (return_type->element_type == "type.int1" ? std::string{"int1*"}
                                                                         : std::string{"uint1*"})
                            : render_context.source_type_spelling(signature->return_type.value());
                    adapted_c_string_returns =
                        SourceTextRewriter::rewrite_c_character_string_returns(definition, pointer_spelling);
                }
            }
            // Some imported GZF artifacts carry the recovered pointer spelling in the native definition but omit
            // the FunctionSignature from both the artifact and its indexed snapshot. Preserve that emitted ABI when
            // adapting a direct C string literal return; only inspect the declaration prefix before its parameter
            // list so a byte-pointer parameter cannot trigger a rewrite on an unrelated return type.
            if (!adapted_c_string_returns) {
                const auto parameter_list = definition.find('(');
                if (parameter_list != std::string::npos) {
                    const auto declaration_prefix = std::string_view{definition}.substr(0U, parameter_list);
                    const auto has_emitted_return_type = [&](std::string_view type) {
                        auto declaration_start = declaration_prefix.find_first_not_of(" \t\r\n");
                        while (declaration_start != std::string_view::npos &&
                               declaration_prefix.substr(declaration_start).starts_with("//")) {
                            const auto line_end = declaration_prefix.find('\n', declaration_start);
                            if (line_end == std::string_view::npos)
                                return false;
                            declaration_start = declaration_prefix.find_first_not_of(" \t\r\n", line_end + 1U);
                        }
                        if (declaration_start == std::string_view::npos)
                            return false;
                        const auto emitted = declaration_prefix.substr(declaration_start);
                        if (!emitted.starts_with(type))
                            return false;
                        if (emitted.size() == type.size())
                            return true;
                        const auto type_end = static_cast<unsigned char>(type.back());
                        if (type_end == '*')
                            return emitted[type.size()] != '*' && emitted[type.size()] != '&';
                        return !std::isalnum(static_cast<unsigned char>(emitted[type.size()])) &&
                               emitted[type.size()] != '_';
                    };
                    const auto fallback_pointer = has_emitted_return_type("int1*") ? std::string_view{"int1*"}
                                                  : has_emitted_return_type("int1 *") ? std::string_view{"int1 *"}
                                                  : has_emitted_return_type("uint1*") ? std::string_view{"uint1*"}
                                                  : has_emitted_return_type("uint1 *") ? std::string_view{"uint1 *"}
                                                                                         : std::string_view{};
                    if (!fallback_pointer.empty())
                        static_cast<void>(SourceTextRewriter::rewrite_c_character_string_returns(
                            definition, fallback_pointer));
                }
            }
            static_cast<void>(SourceTextRewriter::rewrite_native_character_string_returns(definition));
            const bool member_function = signature && signature->this_call &&
                                         leading_function_namespace(definition).empty();
            auto original_namespace = mapped_function.namespace_name;
            const auto function_name_separator = mapped_function.name.rfind("::");
            if (function_name_separator != std::string::npos) {
                const auto embedded_namespace = mapped_function.name.substr(0U, function_name_separator);
                if (original_namespace.empty() || embedded_namespace == original_namespace ||
                    embedded_namespace.starts_with(original_namespace + "::") ||
                    original_namespace.starts_with(embedded_namespace + "::"))
                    original_namespace = embedded_namespace;
            }
            // Stored artifacts can still carry namespace wrappers from earlier renderers. Strip the archived
            // spelling (which may begin with reserved underscores), the sanitized spelling, and any prior
            // collision-resolved spelling before wrapping the unchanged definition with the current namespace.
            if (!member_function) {
                strip_function_namespace(definition, original_namespace);
                const auto sanitized_original_namespace = TypeRendering::source_namespace_name(original_namespace);
                if (sanitized_original_namespace != original_namespace)
                    strip_function_namespace(definition, sanitized_original_namespace);
                strip_leading_function_namespace_wrappers(definition);
            }
            const auto name_space = !member_function && namespace_separator != std::string::npos
                                        ? qualified_name.substr(0U, namespace_separator)
                                        : std::string{};
            if (!member_function && !name_space.empty() && name_space != original_namespace)
                strip_function_namespace(definition, name_space);
            static_cast<void>(SourceTextRewriter::normalize_function_definition_whitespace(definition));

            std::vector<core::SourceMaterializationFunctionFieldMapping> field_mappings;
            std::vector<core::SourceMaterializationFunctionVariableTypeCandidate> member_variables;
            const auto& member_mapping_signature = function->second->signature ? function->second->signature : signature;
            if (member_mapping_signature) {
                member_variables.reserve(member_mapping_signature->parameters.size() + mapped_function.variables.size());
                for (const auto& parameter : member_mapping_signature->parameters)
                    if (!parameter.name.empty() && !parameter.type.value().empty())
                        member_variables.push_back({TypeRendering::source_identifier(parameter.name),
                                                    render_context.member_mapping_type_id
                                                        ? render_context.member_mapping_type_id(parameter.type.value())
                                                        : parameter.type.value()});
            }
            for (const auto& variable : mapped_function.variables)
                if (!variable.name.empty() && !variable.type.value().empty())
                    member_variables.push_back({TypeRendering::source_identifier(variable.name),
                                                render_context.member_mapping_type_id
                                                    ? render_context.member_mapping_type_id(variable.type.value())
                                                    : variable.type.value()});
            if (!member_variables.empty() && render_context.find_type) {
                const auto body_start = definition.find('{');
                if (body_start != std::string::npos) {
                    const auto mapped_fields = FunctionSourceMapBuilder::map_function_member_accesses(
                        core::SourceMaterializationFunctionMemberAccessMapRequest{
                            .source = definition,
                            .search_start = body_start + 1U,
                            .variables = member_variables,
                            .find_type = render_context.find_type,
                            .maximum_source_bytes = 64U * 1024U * 1024U,
                            .maximum_candidates = 16384U,
                            .maximum_candidate_bytes = 64U * 1024U,
                            .maximum_output_entries = 250000U,
                            .maximum_output_bytes = 16U * 1024U * 1024U,
                        });
                    if (!mapped_fields)
                        return std::unexpected(mapped_fields.error());
                    field_mappings = std::move(*mapped_fields);
                }
            }
            const auto name = namespace_separator == std::string::npos
                                  ? qualified_name
                                  : qualified_name.substr(namespace_separator + 2U);
            definitions.push_back({member.entity_id, name_space, name, std::move(definition),
                                   std::move(field_mappings), 0U, ordinal});
            map_functions.push_back(std::move(mapped_function));
        }
        if (!result.native_refresh_entities.empty())
            return result;

        const bool group_by_namespace =
            input.file.order_mode == core::GeneratedSourceOrderMode::automatic && input.file.group_by_namespace;
        const auto namespace_rank = [&](std::string_view name_space) {
            if (!group_by_namespace)
                return std::size_t{};
            const auto explicit_order = std::ranges::find(input.file.namespace_order, name_space);
            return explicit_order == input.file.namespace_order.end()
                       ? input.file.namespace_order.size()
                       : static_cast<std::size_t>(explicit_order - input.file.namespace_order.begin());
        };
        if (input.file.order_mode == core::GeneratedSourceOrderMode::automatic) {
            std::ranges::stable_sort(definitions, [&](const auto& left, const auto& right) {
                if (group_by_namespace) {
                    const auto left_rank = namespace_rank(left.name_space);
                    const auto right_rank = namespace_rank(right.name_space);
                    if (left_rank != right_rank)
                        return left_rank < right_rank;
                    if (left.name_space != right.name_space)
                        return left.name_space < right.name_space;
                }
                return std::tie(left.name, left.entity_id) < std::tie(right.name, right.entity_id);
            });
        } else {
            std::ranges::stable_sort(definitions, [](const auto& left, const auto& right) {
                return left.manual_order < right.manual_order;
            });
        }

        result.content = "// Generated by ReCode C++23 source projection.\n";
        for (const auto& include : includes)
            result.content += include + "\n";
        if (!includes.empty())
            result.content.push_back('\n');
        for (const auto& declaration : implicit_global_declarations)
            result.content += declaration + "\n";
        if (!implicit_global_declarations.empty())
            result.content.push_back('\n');
        std::vector<std::string> open_namespace_components;
        for (auto& definition : definitions) {
            result.content += transition_source_namespace(open_namespace_components, definition.name_space);
            result.content += "// <recode-function id=\"" + definition.entity_id + "\">\n";
            definition.source_offset = result.content.size();
            result.content += definition.body;
            if (!result.content.ends_with('\n'))
                result.content.push_back('\n');
            definition.source_end = result.content.size();
            result.content += "// </recode-function>\n\n";
        }
        result.content += close_source_namespaces(open_namespace_components);
        if (input.include_source_map) {
            const auto map = SourceMapBuilder::map_function_header(
                result.content, map_functions, map_context(input, render_context.source_namespace_name));
            if (!map)
                return std::unexpected(map.error());
            result.map = *map;

            constexpr std::size_t maximum_field_map_entries{250000U};
            std::size_t field_entry_count{};
            for (const auto& definition : definitions)
                if (definition.fields.size() > maximum_field_map_entries - field_entry_count)
                    return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                                       "Function field source map exceeds its bounded entry budget", {}});
                else
                    field_entry_count += definition.fields.size();
            if (result.map.size() > input.maximum_map_entries ||
                definitions.size() > input.maximum_map_entries - result.map.size() ||
                field_entry_count > input.maximum_map_entries - result.map.size() - definitions.size())
                return std::unexpected(core::Error{core::DiagnosticCode::resource_unavailable,
                                                   "Function source map exceeds its configured entry budget", {}});

            std::vector<std::size_t> line_starts{0U};
            for (std::size_t offset{}; offset < result.content.size(); ++offset)
                if (result.content[offset] == '\n')
                    line_starts.push_back(offset + 1U);
            const auto position = [&line_starts, &content = result.content](std::size_t offset) {
                offset = std::min(offset, content.size());
                const auto line = static_cast<std::size_t>(
                    std::upper_bound(line_starts.begin(), line_starts.end(), offset) - line_starts.begin() - 1U);
                return std::pair{static_cast<std::uint32_t>(line),
                                 static_cast<std::uint32_t>(offset - line_starts[line])};
            };
            const auto context = map_context(input, render_context.source_namespace_name);
            for (const auto& definition : definitions) {
                const auto [body_start_line, body_start_column] = position(definition.source_offset);
                const auto [body_end_line, body_end_column] = position(definition.source_end);
                result.map.push_back(core::SourceMapEntry{
                    .file_id = context.file_id,
                    .relative_path = context.relative_path,
                    .entity_id = definition.entity_id,
                    .entity_kind = core::SourceMaterializationEntityKind::function,
                    .role = core::SourceMaterializationRangeRole::definition,
                    .name = definition.name,
                    .start_line = body_start_line,
                    .start_column = body_start_column,
                    .end_line = body_end_line,
                    .end_column = body_end_column,
                    .column_encoding = core::SourceMaterializationColumnEncoding::utf8_byte,
                    .file_generation = input.file_generation,
                });
            }
            for (const auto& definition : definitions)
                for (const auto& mapping : definition.fields) {
                    const auto absolute_start = definition.source_offset + mapping.range.first;
                    const auto absolute_end = definition.source_offset + mapping.range.second;
                    const auto [start_line, start_column] = position(absolute_start);
                    const auto [end_line, end_column] = position(absolute_end);
                    result.map.push_back(core::SourceMapEntry{
                        .file_id = context.file_id,
                        .relative_path = context.relative_path,
                        .entity_id = mapping.entity_id,
                        .entity_kind = core::SourceMaterializationEntityKind::field,
                        .role = core::SourceMaterializationRangeRole::use,
                        .owner_id = definition.entity_id,
                        .referenced_type_id = mapping.type_id,
                        .name = mapping.name,
                        .start_line = start_line,
                        .start_column = start_column,
                        .end_line = end_line,
                        .end_column = end_column,
                        .column_encoding = core::SourceMaterializationColumnEncoding::utf8_byte,
                        .file_generation = input.file_generation,
                    });
                }
        }
        result.diagnostics.push_back(
            "Function declarations and bodies are materialized; instruction, local, and P-Code range maps remain in "
            "the runtime artifact adapter during staged extraction.");
        return result;
    }
};

} // namespace recode::services::source_materialization
