// Module purpose: Maps generated global declarations and their type tokens without RPC or project-storage dependencies.
// Callers own global alias/overlay policy and provide bounded descriptor lookups for one rendered file.
export module recode.services.source_materialization.global_source_map_builder;

import recode.core;
import recode.services.source_materialization.type_rendering;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// One typed range produced while mapping a generated global declaration.
struct GlobalSourceMapEntry final {
    /// Canonical source-map value with file generation and UTF-8 byte coordinates.
    core::SourceMapEntry mapping;
    /// Original effective type identity used by the global edit operation.
    std::string declared_type_id;
    /// Outer declared type kind, retained for the RPC adapter's legacy `typeKind` field.
    core::DataTypeKind declared_type_kind{core::DataTypeKind::unknown};
};

/// Bounded marker scan results and type-lookup work for one generated global file.
struct GlobalSourceMapResult final {
    /// Name, editable type, and referenced type mappings in emitted marker order.
    std::vector<GlobalSourceMapEntry> entries;
    /// Number of syntactically valid global markers encountered in the scanned source.
    std::size_t marker_count{};
    /// Number of type descriptor lookup calls made for globals with a located declaration name.
    std::size_t type_lookup_count{};
};

/// Maps one generated global header using caller-owned symbol, alias, overlay, and type lookup policies.
class GlobalSourceMapBuilder final {
public:
    using GlobalLookup = std::function<const core::GeneratedGlobalSymbol*(std::string_view)>;
    using TypeLookup = std::function<const core::DataTypeDescriptor*(std::string_view)>;
    using CanonicalGlobalId = std::function<std::string(std::string_view)>;
    using EffectiveTypeId = std::function<std::string(const core::GeneratedGlobalSymbol&)>;

    /// Locates declaration names and base type tokens in a bounded, already-rendered global header.
    /// @param source Exact UTF-8 source bytes for the selected generated file.
    /// @param context File identity, generation, and source-map budgets.
    /// @param canonical_global_id Resolves a marker identity through caller-owned alias state.
    /// @param global_by_id Finds one selected global without copying or indexing the project symbol set.
    /// @param type_by_id Finds one descriptor in a request-scoped cache or indexed provider.
    /// @param effective_type_id Applies caller-owned session overrides to the selected canonical global.
    /// @return Typed source mappings, or a bounded-input/result error.
    [[nodiscard]] static core::Result<GlobalSourceMapResult>
    map(std::string_view source, const core::SourceMaterializationSourceMapContext& context,
        const CanonicalGlobalId& canonical_global_id, const GlobalLookup& global_by_id,
        const TypeLookup& type_by_id, const EffectiveTypeId& effective_type_id) {
        constexpr std::string_view marker_prefix{"// <recode-global id=\""};
        constexpr std::string_view marker_suffix{"\">"};
        if (context.file_id.empty() || context.relative_path.empty() || !canonical_global_id || !global_by_id ||
            !type_by_id || !effective_type_id || context.maximum_source_bytes == 0U ||
            context.maximum_entries > 250'000U)
            return invalid("Generated global source-map context or lookup callbacks are invalid");
        if (source.size() > context.maximum_source_bytes)
            return invalid("Generated global source-map input exceeds its configured byte budget");

        GlobalSourceMapResult result;
        const auto append_entry = [&](core::SourceMapEntry mapping, std::string declared_type_id = {},
                                      core::DataTypeKind declared_type_kind = core::DataTypeKind::unknown) {
            if (result.entries.size() >= context.maximum_entries)
                return false;
            result.entries.push_back(
                GlobalSourceMapEntry{std::move(mapping), std::move(declared_type_id), declared_type_kind});
            return true;
        };
        const auto make_entry = [&](std::string entity_id, core::SourceMaterializationEntityKind entity_kind,
                                    std::string name, std::string edit_target, std::uint32_t line,
                                    std::uint32_t start_column, std::uint32_t end_column,
                                    std::string referenced_type_id = {}) {
            return core::SourceMapEntry{
                .file_id = context.file_id,
                .relative_path = context.relative_path,
                .entity_id = std::move(entity_id),
                .entity_kind = entity_kind,
                .role = core::SourceMaterializationRangeRole::declaration,
                .referenced_type_id = std::move(referenced_type_id),
                .edit_target = std::move(edit_target),
                .name = std::move(name),
                .start_line = line,
                .start_column = start_column,
                .end_line = line,
                .end_column = end_column,
                .column_encoding = core::SourceMaterializationColumnEncoding::utf8_byte,
                .file_generation = context.file_generation,
            };
        };

        std::size_t line_index{};
        std::size_t line_start{};
        while (line_start <= source.size()) {
            const auto line_end = source.find('\n', line_start);
            const auto line = source.substr(line_start, line_end == std::string_view::npos
                                                            ? std::string_view::npos
                                                            : line_end - line_start);
            const auto marker_start = line.find(marker_prefix);
            if (marker_start != std::string_view::npos) {
                const auto id_start = marker_start + marker_prefix.size();
                const auto id_end = line.find(marker_suffix, id_start);
                if (id_end != std::string_view::npos && id_end > id_start) {
                    const auto marker_id = line.substr(id_start, id_end - id_start);
                    ++result.marker_count;
                    auto canonical_id = canonical_global_id(marker_id);
                    if (const auto* symbol = global_by_id(canonical_id);
                        symbol != nullptr && line_index < std::numeric_limits<std::uint32_t>::max() &&
                        line_end != std::string_view::npos) {
                        auto declaration_start = line_end + 1U;
                        auto declaration_end = source.find('\n', declaration_start);
                        auto declaration_line = line_index + 1U;
                        auto declaration = source.substr(
                            declaration_start, declaration_end == std::string_view::npos
                                                   ? std::string_view::npos
                                                   : declaration_end - declaration_start);
                        while (declaration.starts_with("namespace ") ||
                               declaration.starts_with("} // namespace ")) {
                            if (declaration_end == std::string_view::npos)
                                break;
                            declaration_start = declaration_end + 1U;
                            declaration_end = source.find('\n', declaration_start);
                            ++declaration_line;
                            declaration = source.substr(
                                declaration_start, declaration_end == std::string_view::npos
                                                       ? std::string_view::npos
                                                       : declaration_end - declaration_start);
                        }

                        const auto qualified_name = TypeRendering::source_global_qualified_name(
                            symbol->name, symbol->namespace_name, symbol->id);
                        const auto qualified_separator = qualified_name.rfind("::");
                        auto emitted_name = qualified_separator == std::string::npos
                                                ? qualified_name
                                                : qualified_name.substr(qualified_separator + 2U);
                        auto name_position = TypeRendering::find_identifier(declaration, emitted_name);
                        if (!name_position) {
                            const auto disambiguated_name = TypeRendering::source_global_disambiguated_identifier(
                                emitted_name, symbol->id);
                            name_position = TypeRendering::find_identifier(declaration, disambiguated_name);
                            if (name_position)
                                emitted_name = disambiguated_name;
                        }
                        if (name_position) {
                            const auto line = static_cast<std::uint32_t>(declaration_line);
                            if (!append_entry(make_entry(symbol->id, core::SourceMaterializationEntityKind::global,
                                                         symbol->name, "name", line,
                                                         static_cast<std::uint32_t>(*name_position),
                                                         static_cast<std::uint32_t>(*name_position + emitted_name.size()))))
                                return invalid("Generated global source-map entry budget exceeded");

                            auto declared_type_id = effective_type_id(*symbol);
                            if (declared_type_id.empty())
                                declared_type_id = primitive_global_type_id(symbol->size);
                            if (declared_type_id.empty())
                                declared_type_id = "type.uint1";
                            ++result.type_lookup_count;
                            const auto* type = type_by_id(declared_type_id);
                            if (type != nullptr) {
                                const auto outer_type_kind = type->kind;
                                std::unordered_set<std::string> visited_type_ids;
                                while ((type->kind == core::DataTypeKind::pointer ||
                                        type->kind == core::DataTypeKind::array) &&
                                       visited_type_ids.emplace(type->id).second) {
                                    const auto element_type_id = type->element_type;
                                    ++result.type_lookup_count;
                                    type = type_by_id(element_type_id);
                                    if (type == nullptr &&
                                        TypeRendering::is_ghidra_null_type_identity(element_type_id)) {
                                        ++result.type_lookup_count;
                                        type = type_by_id("type.void");
                                    }
                                    if (type == nullptr)
                                        break;
                                }
                                if (type != nullptr) {
                                    const auto emitted_type_name = TypeRendering::source_name(*type);
                                    const auto type_position = TypeRendering::find_identifier(
                                        declaration.substr(0U, *name_position), emitted_type_name);
                                    if (type_position) {
                                        const auto qualified_type_start =
                                            TypeRendering::qualified_source_name_start(declaration, *type_position);
                                        const auto qualified_type_end = *type_position + emitted_type_name.size();
                                        if (!append_entry(
                                                make_entry(symbol->id, core::SourceMaterializationEntityKind::global,
                                                           symbol->name, "type", line,
                                                           static_cast<std::uint32_t>(qualified_type_start),
                                                           static_cast<std::uint32_t>(qualified_type_end),
                                                           declared_type_id),
                                                declared_type_id, outer_type_kind) ||
                                            !append_entry(
                                                make_entry(type->id, core::SourceMaterializationEntityKind::data_type,
                                                           type->name, {}, line,
                                                           static_cast<std::uint32_t>(qualified_type_start),
                                                           static_cast<std::uint32_t>(qualified_type_end),
                                                           declared_type_id),
                                                declared_type_id, outer_type_kind))
                                            return invalid("Generated global source-map entry budget exceeded");
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (line_end == std::string_view::npos)
                break;
            line_start = line_end + 1U;
            ++line_index;
        }
        return result;
    }

private:
    /// Maps an untyped global storage width to the source service's primitive fallback identity.
    [[nodiscard]] static std::string primitive_global_type_id(std::uint32_t size) {
        switch (size) {
            case 1:
                return "type.uint1";
            case 2:
                return "type.uint2";
            case 4:
                return "type.uint4";
            case 8:
                return "type.uint8";
            default:
                return {};
        }
    }

    /// Returns the stable diagnostic used when one mapping exceeds its bounded input or output contract.
    [[nodiscard]] static core::Result<GlobalSourceMapResult> invalid(std::string message) {
        return std::unexpected(core::Error::make(core::DiagnosticCode::invalid_argument, std::move(message)));
    }
};

} // namespace recode::services::source_materialization
