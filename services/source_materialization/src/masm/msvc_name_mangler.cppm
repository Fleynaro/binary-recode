// Module purpose: Produces supported MSVC x64 decorated names from emitted identifiers and typed ABI facts.
export module recode.source_materialization.msvc_name_mangler;

import std;
import recode.core.data_type;
import recode.core.diagnostics;
import recode.core.function_signature;
import recode.services.source_materialization.type_rendering;

export namespace recode::source_materialization::masm {

/// Typed facts from the emitted global declarator; this value avoids reparsing generated C++ text.
struct MsvcGlobalDeclarator final {
    /// Emitted base spelling for a renderer-selected fallback; empty selects the canonical type graph.
    std::string_view base_type_spelling;
    /// Emitted array extents, outermost first.
    std::span<const std::uint64_t> array_extents;
    /// Whether the first array element is const-qualified.
    bool base_const{};
    /// Pointer indirections around the base element type, captured from the same type graph as the C++ output.
    std::size_t pointer_depth{};
};

/// Pure MSVC x64 C++ name mangler for ordinary external function and data definitions.
class MsvcNameMangler final {
private:
    struct EmittedGlobalType final {
        std::string base_name;
        std::size_t pointer_depth{};
        std::vector<std::uint64_t> array_extents;
        bool base_const{};
        bool top_level_const{};
        char aggregate_tag{'U'};
    };

public:
    /// Decorates one ordinary function using the free-function form emitted by C++ materialization.
    /// @param qualified_name Exact emitted function spelling, optionally namespace-qualified with `::`.
    /// @param signature Recovered return and parameter types; null means the project has no prototype yet and uses
    /// the stable `void function()` linker spelling until structured ABI facts become available.
    /// @param types Type descriptors used to resolve canonical identities; transient spellings are also supported.
    /// @return The x64 MSVC linker name, or an unsupported diagnostic for an unrepresentable signature.
    /// The source renderer spells recovered `thiscall` receivers as explicit parameters inside namespaces.
    [[nodiscard]] core::Result<std::string> function(std::string_view qualified_name,
                                                      const core::FunctionSignature* signature,
                                                      std::span<const core::DataTypeDescriptor> types) const {
        const auto parts = split_qualified_name(qualified_name);
        if (parts.empty())
            return unsupported("Function name is empty or not a canonical qualified C++ identifier");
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

        // A missing prototype is normal before native decompilation has recovered a function signature. The
        // assembler still needs a stable COFF identity, so use the conventional empty-prototype spelling while
        // keeping the analyzed function name and namespace exactly as captured. Once a typed signature exists,
        // the normal path below emits its full ABI suffix.
        if (signature == nullptr) {
            result += "XXZ";
            return result;
        }

        const auto return_code = function_return_type_code(signature->return_type.value(), types, context, true);
        if (!return_code)
            return unsupported("The function return type has no supported MSVC x64 type encoding");
        result += *return_code;

        if (signature->parameters.empty() && !signature->variadic) {
            result += "XZ";
            return result;
        }
        for (const auto& parameter : signature->parameters) {
            const auto parameter_code = function_parameter_type_code(parameter.type.value(), types, context);
            if (!parameter_code) {
                std::string diagnostic = "A function parameter has no supported MSVC x64 type encoding: `" +
                                         parameter.name + "` (type id `" + parameter.type.value() + "`";
                if (const auto* descriptor = find_type(parameter.type.value(), types); descriptor != nullptr) {
                    const auto append_bounded = [&](std::string_view label, std::string_view value) {
                        if (value.empty())
                            return;
                        constexpr std::size_t maximum_diagnostic_field_bytes{128U};
                        diagnostic += ", ";
                        diagnostic += label;
                        diagnostic += " `";
                        diagnostic.append(value.substr(0U, maximum_diagnostic_field_bytes));
                        if (value.size() > maximum_diagnostic_field_bytes)
                            diagnostic += "...";
                        diagnostic += "`";
                    };
                    diagnostic += ", kind " + std::to_string(static_cast<unsigned>(descriptor->kind));
                    diagnostic += ", size " + std::to_string(descriptor->size);
                    diagnostic += descriptor->signed_value ? ", signed" : ", unsigned";
                    append_bounded("name", descriptor->name);
                    append_bounded("source name", descriptor->source_name);
                } else {
                    diagnostic += ", descriptor missing";
                }
                diagnostic += ")";
                return unsupported(std::move(diagnostic));
            }
            result += *parameter_code;
        }
        // MSVC terminates a variadic parameter sequence with Z, then emits the usual outer Z.
        // For example, `void f(char const*, ...)` is `?f@@YAXPEBDZZ`.
        if (signature->variadic)
            result.push_back('Z');
        else
            result.push_back('@');
        result.push_back('Z');
        return result;
    }

    /// Decorates one global from the canonical type graph when no emitted fallback declarator is needed.
    [[nodiscard]] core::Result<std::string> global(std::string_view qualified_name, std::string_view type_id,
                                                   std::span<const core::DataTypeDescriptor> types) const {
        return global_with_declarator(qualified_name, type_id, types, std::nullopt);
    }

    /// Decorates one global from the typed declarator facts captured by the source emitter.
    [[nodiscard]] core::Result<std::string> global(std::string_view qualified_name, std::string_view type_id,
                                                   std::span<const core::DataTypeDescriptor> types,
                                                   const MsvcGlobalDeclarator& declarator) const {
        std::optional<EmittedGlobalType> emitted_type;
        if (!declarator.base_type_spelling.empty()) {
            emitted_type.emplace();
            emitted_type->base_name = declarator.base_type_spelling;
            emitted_type->array_extents.assign(declarator.array_extents.begin(), declarator.array_extents.end());
            emitted_type->base_const = declarator.base_const;
            emitted_type->top_level_const = declarator.base_const;
            emitted_type->pointer_depth = declarator.pointer_depth;
            emitted_type->aggregate_tag = aggregate_type_tag(type_id, types).value_or('U');
        }
        return global_with_declarator(qualified_name, type_id, types, std::move(emitted_type));
    }

private:
    [[nodiscard]] core::Result<std::string> global_with_declarator(
        std::string_view qualified_name, std::string_view type_id,
        std::span<const core::DataTypeDescriptor> types,
        std::optional<EmittedGlobalType> emitted_declarator) const {
        const auto parts = split_qualified_name(qualified_name);
        if (parts.empty())
            return unsupported("Global name is empty or not a canonical qualified C++ identifier");
        TypeEncodingContext context;
        for (auto component = parts.rbegin(); component != parts.rend(); ++component)
            context.name_back_references.emplace_back(*component);
        const auto canonical_aggregate_tag = aggregate_type_tag(type_id, types);
        if (emitted_declarator && canonical_aggregate_tag)
            emitted_declarator->aggregate_tag = *canonical_aggregate_tag;
        const auto declaration_base_code = emitted_declarator
                                               ? transient_type_code(emitted_declarator->base_name, false)
                                               : std::optional<std::string>{};
        const bool declaration_has_intrinsic_type = declaration_base_code &&
                                                    declaration_base_code->front() != 'U' &&
                                                    declaration_base_code->front() != 'T' &&
                                                    declaration_base_code->front() != 'W';
        std::optional<std::string> code;
        bool pointer_object = is_pointer_object(type_id, types);
        bool top_level_const{};
        if (emitted_declarator && (declaration_has_intrinsic_type || canonical_aggregate_tag ||
                                   unknown_bytes_width(emitted_declarator->base_name))) {
            code = emitted_global_declarator_type_code(*emitted_declarator, std::addressof(context));
            pointer_object = emitted_declarator->array_extents.empty() &&
                             emitted_declarator->pointer_depth != 0U;
            top_level_const = emitted_declarator->top_level_const ||
                              (!emitted_declarator->array_extents.empty() && emitted_declarator->base_const);
        }
        if (!code)
            code = global_type_code(type_id, types, context);
        if (!code && emitted_declarator) {
            code = emitted_global_declarator_type_code(*emitted_declarator, std::addressof(context));
            pointer_object = emitted_declarator->array_extents.empty() &&
                             emitted_declarator->pointer_depth != 0U;
            top_level_const = emitted_declarator->top_level_const ||
                              (!emitted_declarator->array_extents.empty() && emitted_declarator->base_const);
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

    /// Retains one complete parameter type so later parameters can reuse its ABI spelling.
    struct TypeBackReference final {
        /// Full encoded type spelling used as a fallback match when aliases share an ABI type.
        std::string encoding;
        /// Exact input identity, which preserves substitutions when nested name compression changes the spelling.
        std::string identity;
    };

    /// Owns the independent type and identifier substitutions for one decorated function/global name.
    struct TypeEncodingContext final {
        /// Ordered complete function parameter types eligible for numeric MSVC substitutions.
        std::vector<TypeBackReference> back_references;
        /// Ordered identifier fragments used by aggregate and scope-name compression.
        std::vector<std::string> name_back_references;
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

    /// Resolves an exact source spelling to one unambiguous canonical descriptor in the bounded type closure.
    [[nodiscard]] static const core::DataTypeDescriptor* find_source_type(
        std::string_view spelling, std::span<const core::DataTypeDescriptor> types) {
        spelling = trim(spelling);
        if (spelling.starts_with("::"))
            spelling.remove_prefix(2U);
        if (spelling.empty())
            return nullptr;
        const bool qualified = spelling.find("::") != std::string_view::npos;
        const auto select_unique = [&types](const auto& matches)
            -> std::pair<const core::DataTypeDescriptor*, bool> {
            const core::DataTypeDescriptor* match{};
            for (const auto& type : types) {
                if (!matches(type))
                    continue;
                if (match != nullptr && match->id != type.id)
                    return {nullptr, true};
                match = std::addressof(type);
            }
            return {match, false};
        };

        // Prefer the project's exact namespace/name identity over source-name metadata. A pointer and its typedef
        // can both retain the same recovered source spelling; treating those as equally authoritative makes the
        // alias ambiguous and falls back to encoding `DWORD` as a user-defined aggregate.
        if (qualified) {
            const auto [match, ambiguous] = select_unique(
                [spelling](const auto& type) { return qualified_type_name(type) == spelling; });
            if (match != nullptr || ambiguous)
                return match;
        } else {
            const auto [match, ambiguous] = select_unique(
                [spelling](const auto& type) { return type.name == spelling; });
            if (match != nullptr || ambiguous)
                return match;
        }

        const auto [match, ambiguous] = select_unique([spelling](const auto& type) {
            const auto source_name = trim(type.source_name);
            return source_name == spelling ||
                   (source_name.starts_with("::") && source_name.substr(2U) == spelling);
        });
        return ambiguous ? nullptr : match;
    }

    [[nodiscard]] static bool is_referenceable(std::string_view code) noexcept {
        // MSVC only emits back-references for compound encodings and extended built-in encodings. One-letter
        // fundamental types stay literal even when repeated (for example, two `int` parameters are `HH`).
        return code.size() > 1U;
    }

    /// Returns the compact token for one supported parameter-table index.
    /// @param index Zero-based position in the function-parameter substitution table.
    /// @return The MSVC digit/letter token for indices below 36, otherwise no token.
    [[nodiscard]] static std::optional<std::string> back_reference_token(std::size_t index) {
        if (index < 10U)
            return std::string(1U, static_cast<char>('0' + index));
        if (index < 36U)
            return std::string(1U, static_cast<char>('A' + index - 10U));
        return std::nullopt;
    }

    /// Applies MSVC's ordered parameter substitutions to a complete compound parameter type.
    /// @param code Exact type encoding produced for the current parameter.
    /// @param identity Canonical/transient type identity used to recognize nested repeats despite name compression.
    /// @param context Shared function parameter substitutions.
    /// @return A prior substitution token when available, or the full encoding for a new/unreferenceable type.
    [[nodiscard]] static std::string use_or_record_back_reference(std::string code, std::string_view identity,
                                                                  TypeEncodingContext& context) {
        if (!is_referenceable(code))
            return code;
        const auto found = std::ranges::find(context.back_references, code, &TypeBackReference::encoding);
        if (found != context.back_references.end()) {
            const auto index = static_cast<std::size_t>(std::distance(context.back_references.begin(), found));
            if (const auto token = back_reference_token(index))
                return *token;
            return code;
        }
        if (context.back_references.size() < 36U)
            context.back_references.push_back({code, std::string{identity}});
        return code;
    }

    /// Encodes an aggregate name while maintaining the distinct name-fragment substitutions used by MSVC.
    /// @param name Aggregate type name in canonical qualified C++ spelling.
    /// @param tag MSVC aggregate tag (`U`, `T`, or `W`) emitted before the type name.
    /// @param context Optional mutable function/global context; null disables name substitution.
    /// @return The aggregate encoding, or no value when the name is not a supported qualified identifier.
    [[nodiscard]] static std::optional<std::string> aggregate_code(
        std::string_view name, char tag, TypeEncodingContext* context = nullptr) {
        const auto parts = split_qualified_name(name);
        if (parts.empty())
            return std::nullopt;
        return aggregate_parts_code(parts, tag, context);
    }

    /// Template specializations are complete name fragments in the enclosing MSVC substitution table.
    /// The template arguments themselves have a separate substitution scope.
    [[nodiscard]] static std::string aggregate_parts_code(
        std::span<const std::string_view> parts, char tag, TypeEncodingContext* context) {
        std::string code(1U, tag);
        const auto terminal = parts.back();
        const auto terminal_reference = context == nullptr
                                            ? std::vector<std::string>::const_iterator{}
                                            : std::ranges::find(context->name_back_references.cbegin(),
                                                                context->name_back_references.cend(), terminal);
        const bool terminal_is_back_reference = context != nullptr &&
                                                terminal_reference != context->name_back_references.cend() &&
                                                std::distance(context->name_back_references.cbegin(),
                                                              terminal_reference) < 10;
        if (terminal_is_back_reference) {
            const auto reference_index = static_cast<std::size_t>(
                std::distance(context->name_back_references.cbegin(), terminal_reference));
            code.push_back(static_cast<char>('0' + reference_index));
        } else {
            code.append(terminal);
            if (context != nullptr && terminal_reference == context->name_back_references.cend())
                context->name_back_references.emplace_back(terminal);
        }
        bool previous_component_was_back_reference = terminal_is_back_reference;
        for (std::size_t index = parts.size() - 1U; index-- > 0U;) {
            const auto component = parts[index];
            const auto found = context == nullptr
                                   ? std::vector<std::string>::const_iterator{}
                                   : std::ranges::find(context->name_back_references.cbegin(),
                                                       context->name_back_references.cend(), component);
            const auto reference_index = context != nullptr && found != context->name_back_references.cend()
                                             ? static_cast<std::size_t>(
                                                   std::distance(context->name_back_references.cbegin(), found))
                                             : 10U;
            if (terminal_is_back_reference && index + 1U == parts.size() - 1U) {
                if (reference_index < 10U) {
                    code.push_back(static_cast<char>('0' + reference_index));
                    previous_component_was_back_reference = true;
                } else {
                    code.append(component);
                    if (context != nullptr && found == context->name_back_references.cend())
                        context->name_back_references.emplace_back(component);
                    previous_component_was_back_reference = false;
                }
                continue;
            }
            if (reference_index < 10U) {
                if (!previous_component_was_back_reference)
                    code.push_back('@');
                code.push_back(static_cast<char>('0' + reference_index));
                previous_component_was_back_reference = true;
                continue;
            }
            code.push_back('@');
            code.append(component);
            if (context != nullptr && found == context->name_back_references.cend())
                context->name_back_references.emplace_back(component);
            previous_component_was_back_reference = false;
        }
        code += previous_component_was_back_reference ? "@" : "@@";
        return code;
    }

    /// C++ materialization emits undefined-width aliases as class objects, not integral typedefs.
    [[nodiscard]] static std::optional<std::uint64_t> unknown_bytes_width(std::string_view spelling) {
        spelling = trim(spelling);
        if (spelling.starts_with("::"))
            spelling.remove_prefix(2U);
        if (spelling.starts_with("type."))
            spelling.remove_prefix(5U);
        if (spelling == "undefined")
            return 1U;
        constexpr std::string_view prefix{"re::unknown_bytes<"};
        if (spelling.starts_with(prefix) && spelling.ends_with('>')) {
            spelling.remove_prefix(prefix.size());
            spelling.remove_suffix(1U);
            if (spelling.ends_with('U') || spelling.ends_with('u'))
                spelling.remove_suffix(1U);
        } else if (spelling.starts_with("undefined")) {
            spelling.remove_prefix(9U);
        } else {
            return std::nullopt;
        }
        std::uint64_t width{};
        const auto [end, error] = std::from_chars(spelling.data(), spelling.data() + spelling.size(), width);
        if (error != std::errc{} || end != spelling.data() + spelling.size() || width == 0U ||
            width > 1'048'576U)
            return std::nullopt;
        return width;
    }

    [[nodiscard]] static std::optional<std::string> unknown_bytes_code(
        std::uint64_t width, TypeEncodingContext* context) {
        const auto extent = array_dimension_code(width);
        if (!extent)
            return std::nullopt;
        const std::string specialization = "?$unknown_bytes@$0" + *extent;
        const std::array<std::string_view, 2> parts{"re", specialization};
        return aggregate_parts_code(parts, 'U', context);
    }

    /// A fixed native byte-array pointer at a C++ function ABI boundary is rendered as re::array.
    /// Do not apply this policy to a global pointer-to-array or an arbitrary nested pointer.
    [[nodiscard]] static std::optional<std::string> wrapped_byte_array_pointer_code(
        std::string_view id, std::span<const core::DataTypeDescriptor> types, TypeEncodingContext& context) {
        const auto extent = recode::services::source_materialization::TypeRendering::fixed_byte_array_pointer_extent(
            id, [&](std::string_view key) { return find_type(key, types); });
        if (!extent)
            return std::nullopt;
        const auto count = array_dimension_code(*extent);
        const auto element = unknown_bytes_code(1U, nullptr);
        if (!count || !element)
            return std::nullopt;
        const std::string specialization = "?$array@" + *element + "$0" + *count;
        const std::array<std::string_view, 2> parts{"re", specialization};
        return "PEA" + aggregate_parts_code(parts, 'U', std::addressof(context));
    }

    [[nodiscard]] static std::optional<std::string> function_parameter_type_code(
        std::string_view id, std::span<const core::DataTypeDescriptor> types, TypeEncodingContext& context) {
        // A repeated complete parameter must be substituted before encoding its nested name fragments.
        const auto previous = std::ranges::find(context.back_references, id, &TypeBackReference::identity);
        if (previous != context.back_references.end())
            if (const auto token = back_reference_token(
                    static_cast<std::size_t>(std::distance(context.back_references.begin(), previous))))
                return token;
        if (auto wrapped = wrapped_byte_array_pointer_code(id, types, context))
            return record_type_back_reference(std::move(*wrapped), context, true, id);
        return type_code(id, types, true, context, nullptr, true);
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

    /// Adds MSVC's aggregate-return qualifier without sharing the return with parameter substitutions.
    /// @param type_id Canonical or supported transient return type identity.
    /// @param types Available type descriptors used to resolve the identity.
    /// @param context Shared name-fragment substitutions; return types do not enter the parameter table.
    /// @return The function return encoding, or no value when the type is unsupported.
    [[nodiscard]] static std::optional<std::string> function_return_type_code(
        std::string_view type_id, std::span<const core::DataTypeDescriptor> types, TypeEncodingContext& context,
        bool wrap_native_byte_array = false) {
        auto code = wrap_native_byte_array ? wrapped_byte_array_pointer_code(type_id, types, context)
                                          : std::optional<std::string>{};
        if (!code)
            code = type_code(type_id, types, false, context);
        if (!code)
            return std::nullopt;
        if (code->starts_with('U') || code->starts_with('V') || code->starts_with('T') ||
            code->starts_with('W'))
            code->insert(0U, "?A");
        return code;
    }

    /// Keeps nested type components out of the parameter substitution table.
    /// @param code Complete or nested type encoding to return.
    /// @param context Shared function type substitutions used only for complete parameter types.
    /// @param save Whether this encoding is itself a complete function parameter type.
    /// @param identity Input type identity retained for later repeats whose compressed spelling changes.
    /// @return The original encoding for nested components, otherwise its MSVC substitution or first spelling.
    [[nodiscard]] static std::string record_type_back_reference(std::string code, TypeEncodingContext& context,
                                                                bool save, std::string_view identity) {
        return save ? use_or_record_back_reference(std::move(code), identity, context) : std::move(code);
    }

    /// Encodes a nested free-function pointer signature in the enclosing parameter substitution context.
    /// @param signature Function return type, parameters, calling convention, and variadic state.
    /// @param types Available descriptors used to resolve each nested type identity.
    /// @param context Shared substitutions, matching MSVC's nested function-type ordering.
    /// @return A function-pointer encoding, or no value for variadic/unsupported signatures.
    [[nodiscard]] static std::optional<std::string> function_type_code(
        const core::DataTypeFunctionSignature& signature, std::span<const core::DataTypeDescriptor> types,
        TypeEncodingContext& context) {
        if (signature.variadic)
            return std::nullopt;
        const auto convention = function_pointer_calling_convention(signature.calling_convention);
        if (!convention)
            return std::nullopt;
        const auto return_code = function_return_type_code(signature.return_type, types, context);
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
            const auto parameter_code = type_code(parameter.type_id, types, true, context, nullptr, true);
            if (!parameter_code)
                return std::nullopt;
            code += *parameter_code;
        }
        code += "@Z";
        return code;
    }

    /// Encodes one type and saves substitutions only for complete function parameter types.
    /// @param type_id Canonical or supported transient type identity to encode.
    /// @param types Available canonical descriptors used to resolve the identity.
    /// @param parameter_position Whether void and array types receive parameter-specific handling.
    /// @param context Shared name and parameter substitutions for the enclosing function type.
    /// @param path Active recursion path used to reject cyclic aliases and compound types.
    /// @param save_type_back_reference True only for a complete parameter of a regular or nested function type.
    /// @return The encoded type, or no value when cyclic or outside the supported subset.
    [[nodiscard]] static std::optional<std::string> type_code(
        std::string_view type_id, std::span<const core::DataTypeDescriptor> types, bool parameter_position,
        TypeEncodingContext& context, std::unordered_set<std::string_view>* path = nullptr,
        bool save_type_back_reference = false) {
        std::unordered_set<std::string_view> owned_path;
        if (path == nullptr)
            path = std::addressof(owned_path);
        if (!path->emplace(type_id).second)
            return std::nullopt;
        if (save_type_back_reference) {
            const auto found = std::ranges::find(context.back_references, type_id, &TypeBackReference::identity);
            if (found != context.back_references.end()) {
                const auto index = static_cast<std::size_t>(std::distance(context.back_references.begin(), found));
                if (const auto token = back_reference_token(index))
                    return *token;
            }
        }

        // Ghidra uses this stable identity for its undefined/void base type but does not persist a descriptor for it.
        // Pointer chains such as `ghidra.type.0**` therefore need the same canonical void encoding as an explicit
        // void descriptor, without requiring the runtime provider to invent a database row.
        if (type_id == "ghidra.type.0")
            return parameter_position ? std::nullopt : std::optional<std::string>{"X"};

        // CodeView's T_64PVOID simple type has a stable void-pointer identity. Some imported type closures retain
        // an implementation pointee descriptor (for example, an eight-byte scalar) even though C++ source renders
        // this identity as `void_t*`. Preserve the source ABI identity instead of recursively encoding that storage
        // placeholder as `__int64*`.
        if (type_id == "type.pdb.primitive.void_pointer")
            return record_type_back_reference("PEAX", context, save_type_back_reference, type_id);

        const auto* type = find_type(type_id, types);
        if (type == nullptr) {
            if (const auto source = source_type_code(type_id, types, parameter_position, context, path))
                return record_type_back_reference(std::move(*source), context, save_type_back_reference, type_id);
            auto transient = transient_type_code(type_id, parameter_position, std::addressof(context));
            return transient ? std::optional<std::string>{record_type_back_reference(
                                   std::move(*transient), context, save_type_back_reference, type_id)}
                             : std::nullopt;
        }

        switch (type->kind) {
            case core::DataTypeKind::void_type:
                return parameter_position ? std::nullopt : std::optional<std::string>{"X"};
            case core::DataTypeKind::boolean:
                return record_type_back_reference("_N", context, save_type_back_reference, type_id);
            case core::DataTypeKind::signed_integer:
                if (type->name == "char") return "D";
                if (type->size == 1U) return "C";
                if (type->size == 2U) return "F";
                if (type->size == 4U) return type->name == "long" ? "J" : "H";
                if (type->size == 8U)
                    return record_type_back_reference("_J", context, save_type_back_reference, type_id);
                return std::nullopt;
            case core::DataTypeKind::unsigned_integer:
                if (type->name == "wchar_t" || type->name == "wchar" || type->name == "wchar_t_" ||
                    type->source_name == "wchar_t" || type->source_name == "wchar_t_" ||
                    type->source_name == "wchar")
                    return record_type_back_reference("_W", context, save_type_back_reference, type_id);
                if (type->size == 1U) return "E";
                if (type->size == 2U) return "G";
                if (type->size == 4U)
                    // Ghidra archives preserve Windows' distinct unsigned-long type under the spelling `ulong`.
                    // The C++ source renderer intentionally emits that type as `unsigned long` on Windows, whose
                    // MSVC code is K; encoding it as uint4/I makes MASM references miss the compiled C++ symbol.
                    return type->name == "unsigned long" || type->name == "ulong" ||
                                   type->source_name == "ulong"
                               ? "K"
                               : "I";
                if (type->size == 8U)
                    return record_type_back_reference("_K", context, save_type_back_reference, type_id);
                return std::nullopt;
            case core::DataTypeKind::floating_point:
                if (type->size == 4U) return "M";
                if (type->size == 8U) return "N";
                return std::nullopt;
            case core::DataTypeKind::pointer: {
                if (type->element_type.empty()) return std::nullopt;
                const auto* element_type = find_type(type->element_type, types);
                if (recode::services::source_materialization::TypeRendering::
                        emits_opaque_ghidra_pointer_as_void(*type, element_type, 8U))
                    return record_type_back_reference("PEAX", context, save_type_back_reference, type_id);
                std::unordered_set<std::string_view> visited_aliases;
                while (element_type != nullptr && element_type->kind == core::DataTypeKind::typedef_type &&
                       !element_type->element_type.empty() && visited_aliases.emplace(element_type->id).second)
                    element_type = find_type(element_type->element_type, types);
                if (element_type != nullptr && element_type->function_signature) {
                    const auto code = function_type_code(*element_type->function_signature, types, context);
                    return code ? std::optional<std::string>{record_type_back_reference(
                                      *code, context, save_type_back_reference, type_id)}
                                : std::nullopt;
                }
                if (element_type != nullptr && element_type->kind == core::DataTypeKind::array) {
                    const auto array = array_type_code(element_type->id, types, context);
                    return array ? std::optional<std::string>{record_type_back_reference(
                                       "PEA" + *array, context, save_type_back_reference, type_id)}
                                 : std::nullopt;
                }
                const auto element = type_code(type->element_type, types, false, context, path, false);
                return element ? std::optional<std::string>{record_type_back_reference(
                                     "PEA" + *element, context, save_type_back_reference, type_id)}
                               : std::nullopt;
            }
            case core::DataTypeKind::array: {
                if (!parameter_position || type->element_type.empty()) return std::nullopt;
                const auto* element_type = find_type(type->element_type, types);
                std::unordered_set<std::string_view> visited_aliases;
                while (element_type != nullptr && element_type->kind == core::DataTypeKind::typedef_type &&
                       !element_type->element_type.empty() && visited_aliases.emplace(element_type->id).second)
                    element_type = find_type(element_type->element_type, types);
                if (element_type != nullptr && element_type->kind == core::DataTypeKind::array) {
                    const auto array = array_type_code(element_type->id, types, context);
                    return array ? std::optional<std::string>{record_type_back_reference(
                                       "PEA" + *array, context, save_type_back_reference, type_id)}
                                 : std::nullopt;
                }
                const auto element = type_code(type->element_type, types, false, context, path, false);
                return element ? std::optional<std::string>{record_type_back_reference(
                                     "PEA" + *element, context, save_type_back_reference, type_id)}
                               : std::nullopt;
            }
            case core::DataTypeKind::typedef_type:
                return type->element_type.empty()
                           ? std::nullopt
                           : type_code(type->element_type, types, parameter_position, context, path,
                                       save_type_back_reference);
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
                return record_type_back_reference(std::move(*code), context, save_type_back_reference, type_id);
            }
            case core::DataTypeKind::unknown:
                if (type->id == "ghidra.type.0")
                    return parameter_position
                               ? std::nullopt
                               : std::optional<std::string>{"X"};
                if (type->name == "wchar_t" || type->name == "wchar" || type->name == "wchar_t_" ||
                    type->source_name == "wchar_t" || type->source_name == "wchar_t_" ||
                    type->source_name == "wchar")
                    return record_type_back_reference("_W", context, save_type_back_reference, type_id);
                if (type->size == 0U) {
                    const auto spelling = !type->source_name.empty() ? std::string_view{type->source_name}
                                                                       : std::string_view{type->name};
                    if (const auto alias = transient_type_code(spelling, parameter_position,
                                                               std::addressof(context)))
                        return record_type_back_reference(*alias, context, save_type_back_reference, type_id);
                }
                // The type renderer declares every opaque width as re::unknown_bytes<N>. Its COFF type
                // is a template specialization even at integral-sized widths (1, 2, 4 and 8).
                if (const auto code = unknown_bytes_code(type->size, std::addressof(context)))
                    return record_type_back_reference(*code, context, save_type_back_reference, type_id);
                return std::nullopt;
            case core::DataTypeKind::function_definition:
                if (!parameter_position || !type->function_signature)
                    return std::nullopt;
                if (const auto code = function_type_code(*type->function_signature, types, context))
                    return record_type_back_reference(*code, context, save_type_back_reference, type_id);
                return std::nullopt;
        }
        return std::nullopt;
    }

    /// Encodes a transient source spelling through an exact project typedef or primitive descriptor when present.
    [[nodiscard]] static std::optional<std::string> source_type_code(
        std::string_view spelling, std::span<const core::DataTypeDescriptor> types, bool parameter_position,
        TypeEncodingContext& context, std::unordered_set<std::string_view>* path) {
        spelling = trim(spelling);
        if (spelling.empty() || spelling.find('(') != std::string_view::npos ||
            spelling.find('[') != std::string_view::npos)
            return std::nullopt;
        if (spelling.starts_with("const "))
            spelling = trim(spelling.substr(6U));

        std::size_t pointer_depth{};
        while (!spelling.empty() && spelling.back() == '*') {
            if (++pointer_depth > 16U)
                return std::nullopt;
            spelling = trim(spelling.substr(0U, spelling.size() - 1U));
        }
        auto base = spelling;
        if (base.starts_with("struct "))
            base = trim(base.substr(7U));
        else if (base.starts_with("class "))
            base = trim(base.substr(6U));
        const auto* type = find_source_type(base, types);
        if (type == nullptr)
            return std::nullopt;

        auto code = type_code(type->id, types, pointer_depth == 0U && parameter_position, context, path, false);
        if (!code || pointer_depth == 0U)
            return code;
        std::string result;
        result.reserve(pointer_depth * 3U + code->size());
        for (std::size_t index{}; index < pointer_depth; ++index)
            result += "PEA";
        result += *code;
        return result;
    }

    /// Encodes an actual array type retained beneath a pointer or a multidimensional parameter.
    /// @param type_id Array descriptor at the outermost dimension.
    /// @param types Bounded type closure used to walk nested arrays and aliases.
    /// @param context Shared aggregate/name substitutions for the enclosing function signature.
    /// @return MSVC's rank, dimensions, and element encoding; unresolved, incomplete, cyclic, or oversized arrays fail.
    [[nodiscard]] static std::optional<std::string> array_type_code(
        std::string_view type_id, std::span<const core::DataTypeDescriptor> types, TypeEncodingContext& context) {
        std::vector<std::uint64_t> extents;
        std::unordered_set<std::string_view> visited;
        const auto* type = find_type(type_id, types);
        while (type != nullptr) {
            while (type != nullptr && type->kind == core::DataTypeKind::typedef_type) {
                if (type->element_type.empty() || !visited.emplace(type->id).second)
                    return std::nullopt;
                type = find_type(type->element_type, types);
            }
            if (type == nullptr || type->kind != core::DataTypeKind::array)
                break;
            if (type->element_count == 0U || type->element_count > 1'048'576U || extents.size() == 8U ||
                !visited.emplace(type->id).second || type->element_type.empty())
                return std::nullopt;
            extents.push_back(type->element_count);
            type = find_type(type->element_type, types);
        }
        if (type == nullptr || extents.empty())
            return std::nullopt;

        const auto rank = array_dimension_code(extents.size());
        if (!rank)
            return std::nullopt;
        std::string result{"Y"};
        result += *rank;
        for (const auto extent : extents) {
            const auto dimension = array_dimension_code(extent);
            if (!dimension)
                return std::nullopt;
            result += *dimension;
        }
        const auto element = type_code(type->id, types, false, context);
        if (!element)
            return std::nullopt;
        result += *element;
        return result;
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

    /// Resolves a global's canonical aggregate tag through pointer, array, and typedef layers.
    /// @param type_id Canonical global type identity to inspect.
    /// @param types Available descriptors used to follow type-constructor chains.
    /// @return The authoritative struct/union/enum tag, or no value for non-aggregate and unresolved types.
    [[nodiscard]] static std::optional<char> aggregate_type_tag(
        std::string_view type_id, std::span<const core::DataTypeDescriptor> types) {
        const auto* type = find_type(type_id, types);
        std::unordered_set<std::string_view> visited;
        while (type != nullptr && (type->kind == core::DataTypeKind::typedef_type ||
                                   type->kind == core::DataTypeKind::pointer ||
                                   type->kind == core::DataTypeKind::array)) {
            if (type->element_type.empty() || !visited.emplace(type->id).second)
                return std::nullopt;
            type = find_type(type->element_type, types);
        }
        if (type == nullptr)
            return std::nullopt;
        if (type->kind == core::DataTypeKind::structure)
            return 'U';
        if (type->kind == core::DataTypeKind::union_type)
            return 'T';
        if (type->kind == core::DataTypeKind::enumeration)
            return 'W';
        return std::nullopt;
    }

    /// Encodes typed emitted global declarator facts while retaining canonical aggregate-kind metadata.
    /// @param type Emitted base spelling, qualifiers, pointer depth, and array extents.
    /// @param context Global-name substitutions shared with the selected C++ object identity.
    /// @return The global's base and declarator type encoding, or no value for unsupported syntax.
    [[nodiscard]] static std::optional<std::string> emitted_global_declarator_type_code(
        const EmittedGlobalType& type, TypeEncodingContext* context = nullptr) {
        const auto opaque_width = unknown_bytes_width(type.base_name);
        auto base_code = opaque_width ? unknown_bytes_code(*opaque_width, context)
                                      : transient_type_code(type.base_name, false);
        const bool transient_is_aggregate = !opaque_width && base_code &&
                                            (base_code->starts_with('U') || base_code->starts_with('T') ||
                                             base_code->starts_with('W'));
        if (transient_is_aggregate) {
            base_code = aggregate_code(type.base_name, type.aggregate_tag, context);
            if (base_code && type.aggregate_tag == 'W')
                *base_code = "W4" + base_code->substr(1U);
        } else if (!base_code) {
            base_code = aggregate_code(type.base_name, type.aggregate_tag, context);
        }
        if (!base_code)
            return std::nullopt;

        if (!type.array_extents.empty()) {
            std::string code{type.base_const ? "QB" : "PA"};
            if (type.array_extents.size() > 1U) {
                // C++ arrays decay one dimension at a time in the MSVC global-data type encoding.
                const auto inner_rank = type.array_extents.size() - 2U;
                if (inner_rank > 6U)
                    return std::nullopt;
                code.push_back('Y');
                code.push_back(static_cast<char>('0' + inner_rank));
                for (std::size_t dimension = 1U; dimension < type.array_extents.size(); ++dimension) {
                    const auto encoded_extent = array_dimension_code(type.array_extents[dimension]);
                    if (!encoded_extent)
                        return std::nullopt;
                    code += *encoded_extent;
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

    /// Encodes transient source identities retained when signature recovery has no catalog descriptor.
    /// @param identity Exact emitted type spelling, including pointer stars and optional aggregate keywords.
    /// @param parameter_position Whether the type is in a function parameter position.
    /// @param context Optional mutable name-substitution state for nested aggregate names.
    /// @return The supported primitive/aggregate encoding, or no value for unsupported spellings.
    [[nodiscard]] static std::optional<std::string> transient_type_code(std::string_view identity,
                                                                        bool parameter_position,
                                                                        TypeEncodingContext* context = nullptr) {
        identity = trim(identity);
        if (const auto open = identity.find('('); open != std::string_view::npos) {
            const auto close = identity.find(')', open + 1U);
            if (close != std::string_view::npos) {
                auto pointer_operators = trim(identity.substr(open + 1U, close - open - 1U));
                if (!pointer_operators.empty() &&
                    std::ranges::all_of(pointer_operators, [](unsigned char character) { return character == '*'; })) {
                    auto base = trim(identity.substr(0U, open));
                    auto suffix = trim(identity.substr(close + 1U));
                    bool base_const{};
                    if (base.starts_with("const")) {
                        base_const = true;
                        base = trim(base.substr(5U));
                    }
                    std::vector<std::uint64_t> extents;
                    while (!suffix.empty() && suffix.front() == '[') {
                        const auto bracket_close = suffix.find(']');
                        if (bracket_close == std::string_view::npos || extents.size() == 8U)
                            return std::nullopt;
                        const auto digits = suffix.substr(1U, bracket_close - 1U);
                        std::uint64_t extent{};
                        for (const auto digit : digits) {
                            if (digit < '0' || digit > '9' || extent > (1'048'576U - 9U) / 10U)
                                return std::nullopt;
                            extent = extent * 10U + static_cast<std::uint64_t>(digit - '0');
                        }
                        if (extent == 0U || extent > 1'048'576U)
                            return std::nullopt;
                        extents.push_back(extent);
                        suffix = trim(suffix.substr(bracket_close + 1U));
                    }
                    if (suffix.empty() && !extents.empty()) {
                        const auto element = transient_type_code(base, false, context);
                        const auto rank = array_dimension_code(extents.size());
                        if (!element || !rank)
                            return std::nullopt;
                        std::string code{"Y"};
                        code += *rank;
                        for (const auto extent : extents) {
                            const auto dimension = array_dimension_code(extent);
                            if (!dimension)
                                return std::nullopt;
                            code += *dimension;
                        }
                        code += *element;
                        std::string result;
                        for (std::size_t pointer{}; pointer < pointer_operators.size(); ++pointer)
                            result += pointer == 0U && base_const ? "PEB" : "PEA";
                        result += code;
                        return result;
                    }
                }
            }
        }
        std::size_t pointer_depth{};
        while (!identity.empty() && identity.back() == '*') {
            ++pointer_depth;
            identity.remove_suffix(1U);
            identity = trim(identity);
        }

        std::string base_code;
        if (identity.starts_with("const "))
            identity = trim(identity.substr(6U));
        if (const auto width = unknown_bytes_width(identity)) {
            const auto code = unknown_bytes_code(*width, context);
            if (!code)
                return std::nullopt;
            base_code = *code;
        } else if (identity == "void" || identity == "void_t") {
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
                   identity == "int1_" || identity == "std::int8_t") {
            base_code = "C";
        } else if (identity == "unsigned char" || identity == "uint1" || identity == "undefined1" ||
                   identity == "uint1_" || identity == "byte" || identity == "uint8_t" ||
                   identity == "std::uint8_t") {
            base_code = "E";
        } else if (identity == "short" || identity == "int2" || identity == "int2_" || identity == "int16_t" ||
                   identity == "std::int16_t") {
            base_code = "F";
        } else if (identity == "unsigned short" || identity == "uint2" || identity == "uint2_" ||
                   identity == "undefined2" ||
                   identity == "uint16_t" || identity == "std::uint16_t") {
            base_code = "G";
        } else if (identity == "int" || identity == "int4" || identity == "int4_" || identity == "int32_t" ||
                   identity == "std::int32_t") {
            base_code = "H";
        } else if (identity == "unsigned int" || identity == "uint4" || identity == "uint4_" ||
                   identity == "uint32_t" ||
                   identity == "std::uint32_t" || identity == "undefined4") {
            base_code = "I";
        } else if (identity == "long") {
            base_code = "J";
        } else if (identity == "unsigned long" || identity == "ulong") {
            base_code = "K";
        } else if (identity == "long long" || identity == "int8" || identity == "int64_t" ||
                   identity == "std::int64_t" ||
                   identity == "int8_" || identity == "long64" || identity == "undefined8s") {
            base_code = "_J";
        } else if (identity == "unsigned long long" || identity == "uint8" || identity == "uint64_t" ||
                   identity == "std::uint64_t" ||
                   identity == "uint8_" || identity == "ulong64" || identity == "undefined8") {
            base_code = "_K";
        } else if (identity == "type.pdb.primitive.void_pointer") {
            base_code = "X";
            ++pointer_depth;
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

    /// Encodes one positive MSVC array rank or extent using its short decimal or hexadecimal form.
    [[nodiscard]] static std::optional<std::string> array_dimension_code(std::uint64_t value) {
        if (value == 0U || value > 1'048'576U)
            return std::nullopt;
        if (value <= 10U)
            return std::string(1U, static_cast<char>('0' + value - 1U));
        std::array<char, 16U> digits{};
        const auto [end, error] = std::to_chars(digits.data(), digits.data() + digits.size(), value, 16);
        if (error != std::errc{})
            return std::nullopt;
        std::string result;
        result.reserve(static_cast<std::size_t>(end - digits.data()) + 1U);
        for (auto digit = digits.data(); digit != end; ++digit) {
            const auto nibble = (*digit >= '0' && *digit <= '9')
                                    ? static_cast<unsigned char>(*digit - '0')
                                    : static_cast<unsigned char>(*digit - 'a' + 10);
            result.push_back(static_cast<char>('A' + nibble));
        }
        result.push_back('@');
        return result;
    }
};

} // namespace recode::source_materialization::masm
