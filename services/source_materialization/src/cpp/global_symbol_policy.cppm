// Module purpose: Applies stable session name and type override rules to canonical global declarations.
// Runtime supplies state lookups and alias traversal; this module owns the shared source policy.
export module recode.services.source_materialization.global_symbol_policy;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Applies canonical and alias overlays with one stable precedence rule.
class GlobalSymbolPolicy final {
public:
    /// Returns true when a stored rename still applies to the current generated spelling.
    [[nodiscard]] static bool name_override_matches(
        std::string_view current_name, const std::pair<std::string, std::string>& override) noexcept {
        return !current_name.empty() && (current_name == override.first || current_name == override.second);
    }

    /// Chooses the renderer's primitive fallback for an untyped global of a known byte extent.
    [[nodiscard]] static std::string primitive_type_id(std::uint32_t size) {
        switch (size) {
        case 1U:
            return "type.uint1";
        case 2U:
            return "type.uint2";
        case 4U:
            return "type.uint4";
        case 8U:
            return "type.uint8";
        default:
            return {};
        }
    }

    /// Updates one declaration in place from runtime-owned canonical/alias overlay lookups.
    [[nodiscard]] static core::Result<void>
    apply_overlay(const core::SourceMaterializationGlobalSymbolOverlayRequest& request) {
        if (!request.name_override_for_identity || !request.type_override_for_identity || !request.visit_aliases)
            return std::unexpected(core::Error::make(
                core::DiagnosticCode::invalid_argument,
                "Global symbol overlay requires name, type, and alias callbacks."));

        auto rename = request.name_override_for_identity(request.symbol.id);
        if (!rename || !name_override_matches(request.symbol.name, *rename))
            rename.reset();
        auto type = request.type_override_for_identity(request.symbol.id);

        if (!rename || !type) {
            request.visit_aliases(request.symbol.id, [&](std::string_view alias) {
                if (!rename) {
                    auto candidate = request.name_override_for_identity(alias);
                    if (candidate && name_override_matches(request.symbol.name, *candidate))
                        rename = std::move(candidate);
                }
                if (!type)
                    type = request.type_override_for_identity(alias);
                return !rename || !type;
            });
        }

        if (rename)
            request.symbol.name = std::move(rename->second);
        if (type)
            request.symbol.type_id = std::move(*type);
        else if (request.symbol.type_id.empty())
            request.symbol.type_id = primitive_type_id(request.symbol.size);
        return {};
    }
};

} // namespace recode::services::source_materialization
