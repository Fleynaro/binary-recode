// Module purpose: Builds stable product-scoped identities for project-derived Global DFG generations.
export module recode.runtime.program_analysis.source_identity;

import std;
import recode.core;
import recode.core.contracts.global_dfg;

export namespace recode::runtime::program_analysis {

namespace core = recode::core;
namespace contracts = recode::core::contracts;

/// Inputs that affect how a project's Low P-code is decoded and how local DFGs interpret machine operations.
struct GlobalDfgSourceProfileInput final {
    /// Selected executable container format, such as PE or an imported archive format.
    std::string artifact_format;
    /// Project-provided architecture hint used before the decoder is available.
    std::string architecture_hint;
    /// Resolved Sleigh language identity.
    std::string language_id;
    /// Resolved compiler specification identity used to select ABI and call-effect defaults.
    std::string compiler_spec_id;
    /// Immutable identity of the primary executable bytes.
    std::string artifact_sha256;
    /// Digest of the exact resolved ABI and call-effect profile used by Global DFG.
    std::string effect_profile_fingerprint;
    /// Explicit algorithm epoch; increment when DFG, ABI or effect interpretation changes.
    std::string algorithm_identity{"global-dfg-local-v2"};
    /// Durable canonical Low P-code graph-body format version.
    std::uint32_t body_codec_schema{contracts::global_dfg_local_graph_schema_version};
    /// Runtime Low P-code source-adapter contract version.
    std::uint32_t source_provider_schema{1U};
};

/// Returns a stable digest of language, ABI, artifact and codec inputs that define local graph interpretation.
[[nodiscard]] core::Result<std::string> make_global_dfg_profile_fingerprint(const GlobalDfgSourceProfileInput& input);

/// Returns a stable digest of the exact register, stack, return-value, and preservation facts used by call resolution.
/// An absent profile is represented explicitly so adding/removing a supported ABI changes graph reuse identity.
[[nodiscard]] core::Result<std::string>
make_global_dfg_effect_profile_fingerprint(const std::optional<core::AbiCallingConventionProfile>& profile);

/// Returns a stable digest of the exact mapped machine-data manifest consumed by Global DFG queries.
[[nodiscard]] core::Result<std::string> make_global_dfg_machine_data_fingerprint(std::string_view content_id);

/// Appends one length-framed component so field boundaries cannot collide in the canonical identity preimage.
inline void append_identity_component(std::string& destination, std::string_view component) {
    destination.append(std::to_string(component.size()));
    destination.push_back(':');
    destination.append(component);
}

[[nodiscard]] core::Result<std::string> make_global_dfg_profile_fingerprint(const GlobalDfgSourceProfileInput& input) {
    if (input.algorithm_identity.empty() || input.effect_profile_fingerprint.empty() || input.body_codec_schema == 0U ||
        input.source_provider_schema == 0U)
        return std::unexpected(core::Error::make(
            core::DiagnosticCode::invalid_argument,
            "Global DFG source profile requires algorithm/effect identities and nonzero schema versions"));

    std::string material{"recode.runtime.global_dfg.source_profile.v1"};
    append_identity_component(material, input.artifact_format);
    append_identity_component(material, input.architecture_hint);
    append_identity_component(material, input.language_id);
    append_identity_component(material, input.compiler_spec_id);
    append_identity_component(material, input.artifact_sha256);
    append_identity_component(material, input.effect_profile_fingerprint);
    append_identity_component(material, input.algorithm_identity);
    append_identity_component(material, std::to_string(input.body_codec_schema));
    append_identity_component(material, std::to_string(input.source_provider_schema));
    return core::sha256_digest_hex(material);
}

[[nodiscard]] core::Result<std::string>
make_global_dfg_effect_profile_fingerprint(const std::optional<core::AbiCallingConventionProfile>& profile) {
    std::string material{"recode.runtime.global_dfg.effect_profile.v1"};
    if (!profile) {
        append_identity_component(material, "no-resolved-profile");
        return core::sha256_digest_hex(material);
    }
    if (const auto valid = core::validate_abi_calling_convention_profile(*profile); !valid)
        return std::unexpected(valid.error());

    append_identity_component(material, profile->id);
    append_identity_component(material, profile->compiler_spec_id);
    append_identity_component(material, std::to_string(profile->shadow_space_bytes));
    append_identity_component(material, std::to_string(profile->first_stack_argument_offset_from_entry_sp));
    append_identity_component(material, std::to_string(profile->stack_argument_alignment));
    append_identity_component(material, profile->variadic_float_register_mirror ? "1" : "0");

    /// Sort a copy so a caller's container order cannot make the same ABI map acquire a different source identity.
    const auto append_slots = [&](std::vector<core::AbiRegisterSlot> slots) {
        std::ranges::sort(slots, [](const auto& left, const auto& right) {
            return std::tuple{left.ordinal, std::to_underlying(left.value_class), left.storage.space.name(),
                              left.storage.offset, left.storage.size} <
                   std::tuple{right.ordinal, std::to_underlying(right.value_class), right.storage.space.name(),
                              right.storage.offset, right.storage.size};
        });
        append_identity_component(material, std::to_string(slots.size()));
        for (const auto& slot : slots) {
            append_identity_component(material, std::to_string(slot.ordinal));
            append_identity_component(material, std::to_string(std::to_underlying(slot.value_class)));
            append_identity_component(material, slot.storage.space.name());
            append_identity_component(material, std::to_string(slot.storage.offset));
            append_identity_component(material, std::to_string(slot.storage.size));
        }
    };
    append_slots(profile->argument_register_slots);
    append_slots(profile->return_register_slots);
    append_identity_component(material, std::to_string(profile->callee_preserved_registers.size()));
    for (const auto& storage : profile->callee_preserved_registers) {
        append_identity_component(material, storage.space.name());
        append_identity_component(material, std::to_string(storage.offset));
        append_identity_component(material, std::to_string(storage.size));
    }
    return core::sha256_digest_hex(material);
}

[[nodiscard]] core::Result<std::string> make_global_dfg_machine_data_fingerprint(std::string_view content_id) {
    if (content_id.empty())
        return std::unexpected(
            core::Error::make(core::DiagnosticCode::resource_unavailable,
                              "Global DFG generation identity requires a complete machine-data manifest content ID"));
    std::string material{"recode.runtime.global_dfg.machine_data_identity.v1"};
    append_identity_component(material, content_id);
    return core::sha256_digest_hex(material);
}

} // namespace recode::runtime::program_analysis
