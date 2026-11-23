// Module purpose: Produces supported MSVC x64 decorated names from generated C++ spellings and canonical type facts.
export module recode.source_materialization.msvc_name_mangler;

import std;
import recode.core.data_type;
import recode.core.diagnostics;
import recode.core.function_signature;

export namespace recode::source_materialization::masm {

/// Pure MSVC x64 C++ name mangler for ordinary external function and data definitions.
class MsvcNameMangler final {
public:
    /// Decorates one function using the same free-function form emitted by C++ materialization.
    /// The source renderer spells recovered `thiscall` receivers as explicit parameters inside namespaces.
    [[nodiscard]] core::Result<std::string> function(std::string_view qualified_name,
                                                      const core::FunctionSignature* signature,
                                                      std::span<const core::DataTypeDescriptor> types) const {
        const auto parts = split_qualified_name(qualified_name);
        if (parts.empty())
            return unsupported("Function name is empty or not a canonical qualified C++ identifier");
        if (signature == nullptr)
            return unsupported("An exact function signature is required to produce an MSVC linker identity");
        if (signature->variadic)
            return unsupported("Variadic function name decoration is not supported by the current MSVC profile");

        TypeEncodingContext context;
        std::string result{"?"};
        result += parts.back();
        context.name_back_references.emplace_back(parts.back());
        for (std::size_t index = parts.size() - 1U; index-- > 0U;) {
            result.push_back('@');
            result.append(parts[index]);
            context.name_back_references.emplace_back(parts[index]);
        }
        result += "@@YA";

        const auto return_code = type_code(signature->return_type.value(), types, false, context);
        if (!return_code)
            return unsupported("The function return type has no supported MSVC x64 type encoding");
        result += *return_code;

        if (signature->parameters.empty()) {
            result += "XZ";
            return result;
        }
        for (const auto& parameter : signature->parameters) {
            const auto parameter_code = type_code(parameter.type.value(), types, true, context);
            if (!parameter_code)
                return unsupported("A function parameter has no supported MSVC x64 type encoding: " +
                                   parameter.name);
            result += *parameter_code;
        }
        result += "@Z";
        return result;
    }

    /// Decorates one ordinary externally linked global definition.
    /// @param cpp_declaration Optional exact emitted definition used only when the canonical type is incomplete.
    [[nodiscard]] core::Result<std::string> global(std::string_view qualified_name, std::string_view type_id,
                                                   std::span<const core::DataTypeDescriptor> types,
                                                   std::string_view cpp_declaration = {}) const {
        const auto parts = split_qualified_name(qualified_name);
        if (parts.empty())
            return unsupported("Global name is empty or not a canonical qualified C++ identifier");

        TypeEncodingContext context;
        for (auto component = parts.rbegin(); component != parts.rend(); ++component)
            context.name_back_references.emplace_back(*component);
        const auto parsed_declaration = cpp_declaration.empty()
                                            ? std::optional<SourceGlobalType>{}
                                            : source_global_type(parts.back(), cpp_declaration);
        const auto declaration_base_code = parsed_declaration
                                               ? transient_type_code(parsed_declaration->base_name, false)
                                               : std::optional<std::string>{};
        const bool declaration_has_intrinsic_type = declaration_base_code &&
                                                    declaration_base_code->front() != 'U' &&
                                                    declaration_base_code->front() != 'T' &&
                                                    declaration_base_code->front() != 'W';
        std::optional<std::string> code;
        bool pointer_object = is_pointer_object(type_id, types);
        bool top_level_const{};
        if (parsed_declaration && declaration_has_intrinsic_type) {
            code = source_global_type_code(*parsed_declaration);
            pointer_object = parsed_declaration->array_extents.empty() &&
                             parsed_declaration->pointer_depth != 0U;
            top_level_const = parsed_declaration->top_level_const ||
                              (!parsed_declaration->array_extents.empty() && parsed_declaration->base_const);
        }
        if (!code)
            code = global_type_code(type_id, types, context);
        if (!code && parsed_declaration) {
            code = source_global_type_code(*parsed_declaration);
            pointer_object = parsed_declaration->array_extents.empty() &&
                             parsed_declaration->pointer_depth != 0U;
            top_level_const = parsed_declaration->top_level_const ||
                              (!parsed_declaration->array_extents.empty() && parsed_declaration->base_const);
        }
        if (!code)
            return unsupported("The global type has no supported MSVC x64 type encoding");

        std::string result{"?"};
        result += parts.back();
        for (std::size_t index = parts.size() - 1U; index-- > 0U;) {
            result.push_back('@');
            result.append(parts[index]);
        }
        result += "@@3";
        result += *code;
        if (pointer_object)
            result += top_level_const ? "EB" : "EA";
        else
            result += top_level_const ? "B" : "A";
        return result;
    }

private:
    struct TypeEncodingContext final {
        std::vector<std::string> back_references;
        std::vector<std::string> name_back_references;
    };

    struct SourceGlobalType final {
        std::string base_name;
        std::size_t pointer_depth{};
        std::vector<std::uint64_t> array_extents;
        bool base_const{};
        bool top_level_const{};
        char aggregate_tag{'U'};
    };

    [[nodiscard]] static core::Result<std::string> unsupported(std::string message) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::unsupported, std::move(message)));
    }

    [[nodiscard]] static std::string_view trim(std::string_view value) noexcept {
        const auto first = value.find_first_not_of(" \t\r\n");
        if (first == std::string_view::npos)
            return {};
        const auto last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1U);
    }

    [[nodiscard]] static std::vector<std::string_view> split_qualified_name(std::string_view name) {
        name = trim(name);
        if (name.starts_with("::"))
            name.remove_prefix(2U);
        std::vector<std::string_view> parts;
        std::size_t begin{};
        while (begin < name.size()) {
            const auto separator = name.find("::", begin);
            const auto end = separator == std::string_view::npos ? name.size() : separator;
            const auto part = name.substr(begin, end - begin);
            if (part.empty() || !valid_identifier(part))
                return {};
            parts.push_back(part);
            if (separator == std::string_view::npos)
                break;
            begin = separator + 2U;
        }
        return parts;
    }

    [[nodiscard]] static bool valid_identifier(std::string_view name) noexcept {
        if (name.empty())
            return false;
        return std::ranges::all_of(name, [](unsigned char character) {
            return (character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') ||
                   (character >= '0' && character <= '9') || character == '_';
        });
    }

    [[nodiscard]] static const core::DataTypeDescriptor* find_type(
        std::string_view id, std::span<const core::DataTypeDescriptor> types) {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    }

    [[nodiscard]] static bool is_referenceable(std::string_view code) noexcept {
        // MSVC only emits back-references for compound encodings and extended built-in encodings. One-letter
        // fundamental types stay literal even when repeated (for example, two `int` parameters are `HH`).
        return code.size() > 1U;
    }

    [[nodiscard]] static std::string use_or_record_back_reference(std::string code,
                                                                  TypeEncodingContext& context) {
        if (!is_referenceable(code))
            return code;
        const auto found = std::ranges::find(context.back_references, code);
        if (found != context.back_references.end()) {
            const auto index = static_cast<std::size_t>(std::distance(context.back_references.begin(), found));
            if (index < 10U)
                return std::string(1U, static_cast<char>('0' + index));
            if (index < 36U)
                return std::string(1U, static_cast<char>('A' + index - 10U));
        }
        if (context.back_references.size() < 36U)
            context.back_references.push_back(code);
        return code;
    }

    [[nodiscard]] static std::optional<std::string> aggregate_code(
        std::string_view name, char tag, const TypeEncodingContext* context = nullptr) {
        const auto parts = split_qualified_name(name);
        if (parts.empty())
            return std::nullopt;
        std::string code(1U, tag);
        const auto terminal = parts.back();
        const auto terminal_reference = context == nullptr
                                            ? std::vector<std::string>::const_iterator{}
                                            : std::ranges::find(context->name_back_references, terminal);
        const bool terminal_is_back_reference = context != nullptr &&
                                                terminal_reference != context->name_back_references.end() &&
                                                std::distance(context->name_back_references.begin(),
                                                              terminal_reference) < 10;
        if (terminal_is_back_reference) {
            const auto reference_index = static_cast<std::size_t>(
                std::distance(context->name_back_references.begin(), terminal_reference));
            code.push_back(static_cast<char>('0' + reference_index));
        } else {
            code.append(terminal);
        }
        bool previous_component_was_back_reference{};
        for (std::size_t index = parts.size() - 1U; index-- > 0U;) {
            const auto component = parts[index];
            if (terminal_is_back_reference && index + 1U == parts.size() - 1U) {
                code.append(component);
                continue;
            }
            const auto found = context == nullptr
                                   ? std::vector<std::string>::const_iterator{}
                                   : std::ranges::find(context->name_back_references, component);
            if (context != nullptr && found != context->name_back_references.end()) {
                const auto reference_index = static_cast<std::size_t>(
                    std::distance(context->name_back_references.begin(), found));
                if (reference_index < 10U) {
                    if (!previous_component_was_back_reference)
                        code.push_back('@');
                    code.push_back(static_cast<char>('0' + reference_index));
                    previous_component_was_back_reference = true;
                    continue;
                }
            }
            code.push_back('@');
            code.append(component);
            previous_component_was_back_reference = false;
        }
        code += previous_component_was_back_reference ? "@" : "@@";
        return code;
    }

    [[nodiscard]] static std::string qualified_type_name(const core::DataTypeDescriptor& type) {
        if (type.namespace_name.empty())
            return type.name;
        std::string namespace_name = type.namespace_name;
        if (namespace_name == "std")
            namespace_name = "std_";
        else if (namespace_name.starts_with("std::"))
            namespace_name.replace(0U, 3U, "std_");
        if (type.name.starts_with(type.namespace_name + "::")) {
            if (namespace_name == type.namespace_name)
                return type.name;
            return namespace_name + type.name.substr(type.namespace_name.size());
        }
        return namespace_name + "::" + type.name;
    }

    [[nodiscard]] static std::optional<char> function_pointer_calling_convention(std::string_view spelling) {
        std::string normalized;
        normalized.reserve(spelling.size());
        for (const unsigned char character : spelling)
            if (character != '_' && character != ' ')
                normalized.push_back(static_cast<char>(std::tolower(character)));
        if (normalized.empty() || normalized == "unknown" || normalized == "cdecl" || normalized == "stdcall" ||
            normalized == "fastcall" || normalized == "thiscall" || normalized == "clrcall")
            return 'A';
        if (normalized == "vectorcall")
            return 'I';
        return std::nullopt;
    }

    [[nodiscard]] static std::optional<std::string> function_type_code(
        const core::DataTypeFunctionSignature& signature, std::span<const core::DataTypeDescriptor> types,
        TypeEncodingContext& context) {
        if (signature.variadic)
            return std::nullopt;
        const auto convention = function_pointer_calling_convention(signature.calling_convention);
        if (!convention)
            return std::nullopt;
        const auto return_code = type_code(signature.return_type, types, false, context);
        if (!return_code)
            return std::nullopt;
        std::string code{"P6"};
        code.push_back(*convention);
        code += *return_code;
        if (signature.parameters.empty()) {
            code += "XZ";
            return code;
        }
        for (const auto& parameter : signature.parameters) {
            const auto parameter_code = type_code(parameter.type_id, types, true, context);
            if (!parameter_code)
                return std::nullopt;
            code += *parameter_code;
        }
        code += "@Z";
        return code;
    }

    [[nodiscard]] static std::optional<std::string> type_code(
        std::string_view type_id, std::span<const core::DataTypeDescriptor> types, bool parameter_position,
        TypeEncodingContext& context, std::unordered_set<std::string_view>* path = nullptr) {
        std::unordered_set<std::string_view> owned_path;
        if (path == nullptr)
            path = std::addressof(owned_path);
        if (!path->emplace(type_id).second)
            return std::nullopt;

        const auto* type = find_type(type_id, types);
        if (type == nullptr) {
            auto transient = transient_type_code(type_id, parameter_position, std::addressof(context));
            return transient ? std::optional<std::string>{use_or_record_back_reference(std::move(*transient), context)}
                             : std::nullopt;
        }

        switch (type->kind) {
            case core::DataTypeKind::void_type:
                return parameter_position ? std::nullopt : std::optional<std::string>{"X"};
            case core::DataTypeKind::boolean:
                return use_or_record_back_reference("_N", context);
            case core::DataTypeKind::signed_integer:
                if (type->name == "char") return "D";
                if (type->size == 1U) return "C";
                if (type->size == 2U) return "F";
                if (type->size == 4U) return type->name == "long" ? "J" : "H";
                if (type->size == 8U) return use_or_record_back_reference("_J", context);
                return std::nullopt;
            case core::DataTypeKind::unsigned_integer:
                if (type->name == "wchar_t" || type->name == "wchar" || type->name == "wchar_t_" ||
                    type->source_name == "wchar_t" || type->source_name == "wchar_t_" ||
                    type->source_name == "wchar")
                    return use_or_record_back_reference("_W", context);
                if (type->size == 1U) return "E";
                if (type->size == 2U) return "G";
                if (type->size == 4U)
                    // Ghidra archives preserve Windows' distinct unsigned-long type under the spelling `ulong`.
                    // The C++ source renderer intentionally emits that type as `unsigned long` on Windows, whose
                    // MSVC code is K; encoding it as uint4/I makes MASM references miss the compiled C++ symbol.
                    return type->name == "unsigned long" || type->source_name == "ulong" ? "K" : "I";
                if (type->size == 8U) return use_or_record_back_reference("_K", context);
                return std::nullopt;
            case core::DataTypeKind::floating_point:
                if (type->size == 4U) return "M";
                if (type->size == 8U) return "N";
                return std::nullopt;
            case core::DataTypeKind::pointer: {
                if (type->element_type.empty()) return std::nullopt;
                const auto* element_type = find_type(type->element_type, types);
                std::unordered_set<std::string_view> visited_aliases;
                while (element_type != nullptr && element_type->kind == core::DataTypeKind::typedef_type &&
                       !element_type->element_type.empty() && visited_aliases.emplace(element_type->id).second)
                    element_type = find_type(element_type->element_type, types);
                if (element_type != nullptr && element_type->function_signature) {
                    return function_type_code(*element_type->function_signature, types, context);
                }
                const auto element = type_code(type->element_type, types, false, context, path);
                return element ? std::optional<std::string>{use_or_record_back_reference("PEA" + *element, context)}
                               : std::nullopt;
            }
            case core::DataTypeKind::array: {
                if (!parameter_position || type->element_type.empty()) return std::nullopt;
                const auto element = type_code(type->element_type, types, false, context, path);
                return element ? std::optional<std::string>{use_or_record_back_reference("PEA" + *element, context)}
                               : std::nullopt;
            }
            case core::DataTypeKind::typedef_type:
                return type->element_type.empty()
                           ? std::nullopt
                           : type_code(type->element_type, types, parameter_position, context, path);
            case core::DataTypeKind::structure:
            case core::DataTypeKind::union_type:
            case core::DataTypeKind::enumeration: {
                if (type->name.empty() || type->name.size() > 4096U)
                    return std::nullopt;
                const char tag = type->kind == core::DataTypeKind::enumeration
                                     ? 'W'
                                     : type->kind == core::DataTypeKind::union_type ? 'T' : 'U';
                auto code = aggregate_code(qualified_type_name(*type), tag, std::addressof(context));
                if (!code) return std::nullopt;
                if (type->kind == core::DataTypeKind::enumeration)
                    *code = "W4" + code->substr(1U);
                return use_or_record_back_reference(std::move(*code), context);
            }
            case core::DataTypeKind::unknown:
                if (type->size == 1U) return type->signed_value ? "C" : "E";
                if (type->size == 2U) return type->signed_value ? "F" : "G";
                if (type->size == 4U) return type->signed_value ? "H" : "I";
                if (type->size == 8U)
                    return use_or_record_back_reference(type->signed_value ? "_J" : "_K", context);
                return std::nullopt;
            case core::DataTypeKind::function_definition:
                if (!parameter_position || !type->function_signature)
                    return std::nullopt;
                return function_type_code(*type->function_signature, types, context);
        }
        return std::nullopt;
    }

    [[nodiscard]] static std::optional<std::string> global_type_code(
        std::string_view type_id, std::span<const core::DataTypeDescriptor> types, TypeEncodingContext& context) {
        const auto* type = find_type(type_id, types);
        if (type == nullptr)
            return std::nullopt;
        if (type->kind == core::DataTypeKind::array) {
            if (type->element_type.empty())
                return std::nullopt;
            const auto element = type_code(type->element_type, types, false, context);
            return element ? std::optional<std::string>{"PA" + *element} : std::nullopt;
        }
        return type_code(type_id, types, false, context);
    }

    [[nodiscard]] static bool is_pointer_object(std::string_view type_id,
                                                 std::span<const core::DataTypeDescriptor> types) {
        const auto* type = find_type(type_id, types);
        std::unordered_set<std::string_view> visited;
        while (type != nullptr && type->kind == core::DataTypeKind::typedef_type) {
            if (type->element_type.empty() || !visited.emplace(type->id).second)
                return false;
            type = find_type(type->element_type, types);
        }
        return type != nullptr && type->kind == core::DataTypeKind::pointer;
    }

    [[nodiscard]] static std::optional<SourceGlobalType> source_global_type(
        std::string_view variable_name, std::string_view declaration) {
        if (!valid_identifier(variable_name))
            return std::nullopt;
        auto declarator_end = declaration.find_first_of("={");
        if (declarator_end == std::string_view::npos)
            declarator_end = declaration.size();
        std::size_t name_position{};
        std::optional<std::size_t> declarator_position;
        while ((name_position = declaration.find(variable_name, name_position)) != std::string_view::npos &&
               name_position < declarator_end) {
            const auto before_ok = name_position == 0U ||
                !((declaration[name_position - 1U] >= 'a' && declaration[name_position - 1U] <= 'z') ||
                  (declaration[name_position - 1U] >= 'A' && declaration[name_position - 1U] <= 'Z') ||
                  (declaration[name_position - 1U] >= '0' && declaration[name_position - 1U] <= '9') ||
                  declaration[name_position - 1U] == '_');
            const auto end = name_position + variable_name.size();
            const auto after_ok = end == declaration.size() ||
                !((declaration[end] >= 'a' && declaration[end] <= 'z') ||
                  (declaration[end] >= 'A' && declaration[end] <= 'Z') ||
                  (declaration[end] >= '0' && declaration[end] <= '9') || declaration[end] == '_');
            if (before_ok && after_ok) {
                declarator_position = name_position;
            }
            name_position += variable_name.size();
        }
        if (!declarator_position)
            return std::nullopt;
        name_position = *declarator_position;

        auto before = trim(declaration.substr(0U, name_position));
        const auto last_line = before.find_last_of("\n;");
        if (last_line != std::string_view::npos)
            before = trim(before.substr(last_line + 1U));
        while (before.starts_with("static ") || before.starts_with("extern ") ||
               before.starts_with("inline ") || before.starts_with("constexpr ") ||
               before.starts_with("constinit ")) {
            const auto separator = before.find(' ');
            before = trim(before.substr(separator + 1U));
        }

        SourceGlobalType parsed;
        auto declaration_tail = declaration.substr(name_position + variable_name.size());
        declaration_tail = trim(declaration_tail);
        while (declaration_tail.starts_with("[")) {
            const auto close = declaration_tail.find(']');
            if (close == std::string_view::npos)
                return std::nullopt;
            const auto extent_text = trim(declaration_tail.substr(1U, close - 1U));
            std::uint64_t extent{1U};
            if (!extent_text.empty()) {
                const auto [end, error] = std::from_chars(extent_text.data(), extent_text.data() + extent_text.size(), extent);
                if (error != std::errc{} || end != extent_text.data() + extent_text.size() || extent == 0U)
                    return std::nullopt;
            }
            parsed.array_extents.push_back(extent);
            declaration_tail = trim(declaration_tail.substr(close + 1U));
        }

        std::string cleaned;
        cleaned.reserve(before.size());
        std::size_t cursor{};
        while (cursor < before.size()) {
            const auto character = before[cursor];
            if (character == '*') {
                ++parsed.pointer_depth;
                cleaned.push_back(' ');
                ++cursor;
                continue;
            }
            if ((character >= 'a' && character <= 'z') || (character >= 'A' && character <= 'Z') || character == '_') {
                const auto begin = cursor++;
                while (cursor < before.size() &&
                       ((before[cursor] >= 'a' && before[cursor] <= 'z') ||
                        (before[cursor] >= 'A' && before[cursor] <= 'Z') ||
                        (before[cursor] >= '0' && before[cursor] <= '9') || before[cursor] == '_'))
                    ++cursor;
                const auto token = before.substr(begin, cursor - begin);
                if (token == "const") {
                    parsed.base_const = true;
                    parsed.top_level_const = parsed.pointer_depth != 0U;
                } else if (token == "volatile" || token == "static" || token == "extern" ||
                           token == "inline" || token == "constexpr" || token == "constinit") {
                    // These declaration modifiers do not contribute an ABI type component.
                } else if ((token == "struct" || token == "class") && parsed.aggregate_tag != 'W') {
                    parsed.aggregate_tag = 'U';
                } else if (token == "union") {
                    parsed.aggregate_tag = 'T';
                } else if (token == "enum") {
                    parsed.aggregate_tag = 'W';
                } else {
                    if (!cleaned.empty() && cleaned.back() != ' ' && !cleaned.ends_with("::"))
                        cleaned.push_back(' ');
                    cleaned.append(token);
                }
                continue;
            }
            if (character == ':' && cursor + 1U < before.size() && before[cursor + 1U] == ':') {
                cleaned += "::";
                cursor += 2U;
                continue;
            }
            if (character == ' ' || character == '\t') {
                if (!cleaned.empty() && cleaned.back() != ' ')
                    cleaned.push_back(' ');
                ++cursor;
                continue;
            }
            // Attributes and reference declarators are intentionally not guessed.
            if (character != '&')
                return std::nullopt;
            ++cursor;
        }
        parsed.base_name = std::string{trim(cleaned)};
        if (parsed.base_name.empty())
            return std::nullopt;
        return parsed;
    }

    [[nodiscard]] static std::optional<std::string> source_global_type_code(const SourceGlobalType& type) {
        auto base_code = transient_type_code(type.base_name, false);
        if (!base_code)
            base_code = aggregate_code(type.base_name, type.aggregate_tag);
        if (!base_code)
            return std::nullopt;

        if (!type.array_extents.empty()) {
            std::string code{type.base_const ? "QB" : "PA"};
            if (type.array_extents.size() > 1U) {
                // C++ arrays decay one dimension at a time in the MSVC global-data type encoding.
                const auto inner_extent = type.array_extents[1U];
                code += "Y0";
                if (inner_extent <= 10U) {
                    code += static_cast<char>('0' + inner_extent - 1U);
                } else {
                    // MSVC encodes larger extents as hexadecimal nibbles A-P, then terminates the number.
                    std::array<char, 16U> digits{};
                    const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), inner_extent, 16);
                    if (error != std::errc{})
                        return std::nullopt;
                    for (auto digit = digits.data(); digit != end; ++digit) {
                        const auto nibble = (*digit >= '0' && *digit <= '9')
                            ? static_cast<unsigned char>(*digit - '0')
                            : static_cast<unsigned char>(*digit - 'a' + 10);
                        code.push_back(static_cast<char>('A' + nibble));
                    }
                    code.push_back('@');
                }
            }
            for (std::size_t pointer{}; pointer < type.pointer_depth; ++pointer)
                *base_code = "PEA" + *base_code;
            code += *base_code;
            return code;
        }

        auto code = *base_code;
        for (std::size_t pointer{}; pointer < type.pointer_depth; ++pointer) {
            if (pointer == 0U && type.base_const)
                code = "PEB" + code;
            else
                code = "PEA" + code;
        }
        return code;
    }

    /// Encodes bounded primitive spellings and forward-declared aggregate pointer spellings retained transiently by
    /// C++ signature recovery. These identities have no catalog descriptor, but they are exact emitted C++ names.
    [[nodiscard]] static std::optional<std::string> transient_type_code(std::string_view identity,
                                                                        bool parameter_position,
                                                                        const TypeEncodingContext* context = nullptr) {
        identity = trim(identity);
        std::size_t pointer_depth{};
        while (!identity.empty() && identity.back() == '*') {
            ++pointer_depth;
            identity.remove_suffix(1U);
            identity = trim(identity);
        }

        std::string base_code;
        if (identity.starts_with("const "))
            identity = trim(identity.substr(6U));
        if (identity == "void" || identity == "void_t") {
            if (pointer_depth == 0U)
                return parameter_position ? std::nullopt : std::optional<std::string>{"X"};
            base_code = "X";
        } else if (identity == "bool") {
            base_code = "_N";
        } else if (identity == "wchar_t" || identity == "wchar_t_" || identity == "wchar") {
            base_code = "_W";
        } else if (identity == "char") {
            base_code = "D";
        } else if (identity == "signed char" || identity == "int1" || identity == "int8_t" ||
                   identity == "std::int8_t") {
            base_code = "C";
        } else if (identity == "unsigned char" || identity == "uint1" || identity == "undefined1" ||
                   identity == "byte" || identity == "uint8_t" || identity == "std::uint8_t") {
            base_code = "E";
        } else if (identity == "short" || identity == "int2" || identity == "int16_t" ||
                   identity == "std::int16_t") {
            base_code = "F";
        } else if (identity == "unsigned short" || identity == "uint2" || identity == "undefined2" ||
                   identity == "uint16_t" || identity == "std::uint16_t") {
            base_code = "G";
        } else if (identity == "int" || identity == "int4" || identity == "int32_t" ||
                   identity == "std::int32_t") {
            base_code = "H";
        } else if (identity == "unsigned int" || identity == "uint4" || identity == "uint32_t" ||
                   identity == "std::uint32_t" || identity == "undefined4") {
            base_code = "I";
        } else if (identity == "long") {
            base_code = "J";
        } else if (identity == "unsigned long" || identity == "ulong") {
            base_code = "K";
        } else if (identity == "long long" || identity == "int8" || identity == "int64_t" ||
                   identity == "std::int64_t" ||
                   identity == "long64" || identity == "undefined8s") {
            base_code = "_J";
        } else if (identity == "unsigned long long" || identity == "uint8" || identity == "uint64_t" ||
                   identity == "std::uint64_t" ||
                   identity == "ulong64" || identity == "undefined8") {
            base_code = "_K";
        } else if (identity == "float" || identity == "float4") {
            base_code = "M";
        } else if (identity == "double" || identity == "float8") {
            base_code = "N";
        } else {
            char aggregate_tag{'U'};
            if (identity.starts_with("struct "))
                identity = trim(identity.substr(7U));
            else if (identity.starts_with("class "))
                identity = trim(identity.substr(6U));
            else if (identity.starts_with("union ")) {
                identity = trim(identity.substr(6U));
                aggregate_tag = 'T';
            } else if (identity.starts_with("enum ")) {
                identity = trim(identity.substr(5U));
                aggregate_tag = 'W';
            }
            auto aggregate = aggregate_code(identity, aggregate_tag, context);
            if (!aggregate)
                return std::nullopt;
            base_code = aggregate_tag == 'W' ? "W4" + aggregate->substr(1U) : std::move(*aggregate);
        }

        if (pointer_depth == 0U)
            return base_code;
        std::string result;
        result.reserve(pointer_depth * 3U + base_code.size());
        for (std::size_t index{}; index < pointer_depth; ++index)
            result += "PEA";
        result += base_code;
        return result;
    }
};

} // namespace recode::source_materialization::masm
