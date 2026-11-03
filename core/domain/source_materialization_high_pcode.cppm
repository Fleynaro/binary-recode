// Module purpose: This module defines the bounded, transport-independent High-Pcode projection shared by source
// materialization and runtime RPC adapters.
export module recode.core.source_materialization_high_pcode;

import recode.core.decompilation;
import std;

export namespace recode::core {

/// Returns the stable editor/RPC identity for one captured SSA value.
[[nodiscard]] inline std::string source_materialization_high_pcode_value_id(std::uint32_t create_index) {
    return "vn." + std::to_string(create_index);
}

/// Returns the stable editor/RPC identity for one captured P-code operation.
[[nodiscard]] inline std::string source_materialization_high_pcode_operation_id(std::uint64_t sequence) {
    return "op." + std::to_string(sequence);
}

/// Contains the service-owned presentation fields for one SSA value in a native decompilation.
struct SourceMaterializationHighPcodeValueProjection final {
    /// Readable constant, variable, or storage-oriented SSA label.
    std::string label;
    /// Frontend category for constants, parameters, storage values, and temporaries.
    std::string kind;
    /// Offset of this value's contiguous use list in the projection-level `uses` array.
    std::size_t uses_offset{};
    /// Number of use operations attached to this value.
    std::size_t uses_count{};
};

/// Contains the service-owned presentation fields for one native P-code operation.
struct SourceMaterializationHighPcodeOperationProjection final {
    /// Frontend display category for this operation.
    std::string category;
    /// Readable operation expression containing the projected input/output labels.
    std::string display;
};

/// Requests bounded display projection for one already-decoded native decompilation.
struct SourceMaterializationHighPcodeProjectionRequest final {
    /// Exact native facts whose vector ordering and identities the output preserves.
    const Decompilation& decompilation;
    /// Maximum varnodes admitted to one projection.
    std::size_t maximum_varnodes{250000U};
    /// Maximum operations admitted to one projection.
    std::size_t maximum_operations{500000U};
    /// Maximum total operation inputs admitted when constructing reverse use lists.
    std::size_t maximum_operand_references{1000000U};
    /// Maximum copied IDs, labels, use lists, categories, and display bytes returned.
    std::size_t maximum_output_bytes{64U * 1024U * 1024U};
};

/// Returns stable High-Pcode identities and display fields in native snapshot order.
struct SourceMaterializationHighPcodeProjection final {
    /// One projected value for each input varnode, in its original order.
    std::vector<SourceMaterializationHighPcodeValueProjection> values;
    /// One projected operation for each input P-code operation, in its original order.
    std::vector<SourceMaterializationHighPcodeOperationProjection> operations;
    /// Contiguous use-operation sequences; each value identifies its subrange with offset/count.
    std::vector<std::uint64_t> uses;
};

} // namespace recode::core
