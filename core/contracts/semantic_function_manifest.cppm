// Module purpose: This module defines durable identity and source-revision metadata for one function in a semantic
// model. The compact table stores this owning value through fixed rows and a flat string bundle.
export module recode.core.contracts.semantic_function_manifest;

import std;
import recode.core.abi_calling_convention;
import recode.core.function;
import recode.core.contracts.global_dfg;
import recode.core.contracts.semantic_shared_profile;

export namespace recode::core::contracts {

/// Records a function's stable identity and the exact body revision used to derive semantic observations.
struct SemanticFunctionManifest final {
    /// Function key retained for callers that still have the matching program snapshot.
    recode::core::FunctionKey function;
    /// Stable digest of module-relative identity or address-space-qualified absolute identity.
    std::string function_anchor;
    /// Exact framed preimage of function_anchor, retained for collision verification.
    std::string function_anchor_material;
    /// Digest of canonical operations, ranges, and graph schema used to validate node references.
    std::string function_content_id;
    /// Stable loaded-module identity when the source manifest maps this function entry.
    std::optional<std::string> module_identity;
    /// Entry RVA within module_identity; absent for unmapped or external function addresses.
    std::optional<std::uint64_t> module_relative_entry;
    /// Digest of in-scope decoded instruction facts, including explicit missing-byte-coverage markers.
    std::string source_body_manifest_id;
    /// Exact source-code digest, present only when every decoded instruction had complete byte encoding.
    std::optional<std::string> source_body_content_id;
    /// Number of decoded instructions retained by the Global DFG graph builder.
    std::uint64_t source_instruction_count{};
    /// Number of instructions whose source bytes exactly matched their decoded length.
    std::uint64_t source_exact_instruction_count{};
    /// Number of observed instruction bytes, including partial byte vectors.
    std::uint64_t source_observed_byte_count{};
    /// True only when all in-scope instructions have exact byte coverage.
    bool source_body_bytes_complete{};
    /// Number of source operations scanned while creating the model.
    std::uint64_t operation_count{};
    /// Number of source values scanned while creating the model.
    std::uint64_t value_count{};
    /// Exact resolved register and stack convention facts, when established by the source graph.
    SemanticSharedProfile<recode::core::AbiCallingConventionProfile> calling_convention_profile;
    /// Exact call-preservation, stack, and register-alias rules captured for the function graph.
    SemanticSharedProfile<GlobalDfgMachineEffectProfile> machine_effect_profile;
    /// Data byte order used for memory-to-value bit ranges; absent means the provider did not establish it.
    std::optional<bool> memory_big_endian;

    /// Compares all durable manifest semantics by value.
    friend bool operator==(const SemanticFunctionManifest&, const SemanticFunctionManifest&) = default;
};

} // namespace recode::core::contracts
