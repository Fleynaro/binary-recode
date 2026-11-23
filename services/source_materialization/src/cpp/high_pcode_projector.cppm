// Module purpose: Projects portable native P-code provenance into bounded display labels and relationships without
// binding source materialization to the RPC JSON wire model.
export module recode.services.source_materialization.high_pcode_projector;

import recode.core;
import std;

export namespace recode::services::source_materialization {

namespace core = recode::core;

/// Builds stable High-Pcode value labels, use edges, operation categories, and readable operation expressions.
class HighPcodeProjector final {
public:
    /// Projects one decompilation in native order with explicit caps on graph size and output bytes.
    [[nodiscard]] static core::Result<core::SourceMaterializationHighPcodeProjection>
    project(const core::SourceMaterializationHighPcodeProjectionRequest& request, std::stop_token stop = {}) {
        constexpr std::size_t maximum_varnodes = 250000U;
        constexpr std::size_t maximum_operations = 500000U;
        constexpr std::size_t maximum_operand_references = 1000000U;
        constexpr std::size_t maximum_output_bytes = 64U * 1024U * 1024U;
        if (request.maximum_varnodes == 0U || request.maximum_operations == 0U ||
            request.maximum_output_bytes == 0U || request.maximum_varnodes > maximum_varnodes ||
            request.maximum_operations > maximum_operations ||
            request.maximum_operand_references == 0U ||
            request.maximum_operand_references > maximum_operand_references ||
            request.maximum_output_bytes > maximum_output_bytes)
            return invalid("High-Pcode projection budgets exceed the service hard limits");
        if (stop.stop_requested())
            return cancelled();

        const auto& decompilation = request.decompilation;
        if (decompilation.varnode_provenance.size() > request.maximum_varnodes ||
            decompilation.pcode_provenance.size() > request.maximum_operations)
            return invalid("High-Pcode input exceeds its configured varnode or operation budget");

        core::SourceMaterializationHighPcodeProjection output;
        output.values.reserve(decompilation.varnode_provenance.size());
        output.operations.reserve(decompilation.pcode_provenance.size());

        std::size_t output_bytes{};
        const auto account = [&](std::size_t bytes) {
            if (bytes > request.maximum_output_bytes - output_bytes)
                return false;
            output_bytes += bytes;
            return true;
        };
        const auto append_bounded = [&](std::string& destination, std::string_view text) {
            if (!account(text.size()))
                return false;
            destination.append(text);
            return true;
        };

        std::unordered_map<std::uint32_t, std::size_t> value_indices;
        value_indices.reserve(decompilation.varnode_provenance.size());
        std::vector<std::size_t> use_counts(decompilation.varnode_provenance.size());
        std::vector<std::size_t> next_use(decompilation.varnode_provenance.size());
        for (std::size_t index = 0; index < decompilation.varnode_provenance.size(); ++index) {
            if ((index & 0xffU) == 0U && stop.stop_requested())
                return cancelled();
            const auto& varnode = decompilation.varnode_provenance[index];
            auto label = value_label(varnode);
            auto kind = value_kind(varnode);
            if (!account(label.size()) || !account(kind.size()))
                return output_limit();
            if (!value_indices.try_emplace(varnode.create_index, index).second)
                return invalid("High-Pcode input contains duplicate native varnode identities");
            output.values.push_back(core::SourceMaterializationHighPcodeValueProjection{
                .label = std::move(label),
                .kind = std::move(kind),
            });
        }

        std::size_t operand_references{};
        for (std::size_t index = 0; index < decompilation.pcode_provenance.size(); ++index) {
            if ((index & 0xffU) == 0U && stop.stop_requested())
                return cancelled();
            const auto& operation = decompilation.pcode_provenance[index];
            if (operation.input_varnodes.size() > request.maximum_operand_references - operand_references)
                return invalid("High-Pcode input exceeds its configured operand-reference budget");
            operand_references += operation.input_varnodes.size();
            for (std::size_t input_index = 0; input_index < operation.input_varnodes.size(); ++input_index) {
                if ((input_index & 0xfffU) == 0U && stop.stop_requested())
                    return cancelled();
                const auto value = value_indices.find(operation.input_varnodes[input_index]);
                if (value != value_indices.end())
                    ++use_counts[value->second];
            }
        }

        std::size_t mapped_use_count{};
        for (std::size_t index = 0; index < use_counts.size(); ++index) {
            if (use_counts[index] > request.maximum_operand_references - mapped_use_count)
                return invalid("High-Pcode mapped use lists exceed the configured operand-reference budget");
            auto& projected_value = output.values[index];
            projected_value.uses_offset = mapped_use_count;
            projected_value.uses_count = use_counts[index];
            next_use[index] = mapped_use_count;
            mapped_use_count += use_counts[index];
        }
        if (mapped_use_count > (request.maximum_output_bytes - output_bytes) / sizeof(std::uint64_t))
            return output_limit();
        output_bytes += mapped_use_count * sizeof(std::uint64_t);
        output.uses.resize(mapped_use_count);

        for (std::size_t index = 0; index < decompilation.pcode_provenance.size(); ++index) {
            if ((index & 0xffU) == 0U && stop.stop_requested())
                return cancelled();
            const auto& operation = decompilation.pcode_provenance[index];
            const auto category = operation_category(operation.opcode);
            if (!account(category.size()))
                return output_limit();
            std::string display;
            if (!append_bounded(display, operation.opcode))
                return output_limit();
            if (!operation.input_varnodes.empty() && !append_bounded(display, " "))
                return output_limit();
            for (std::size_t input_index = 0; input_index < operation.input_varnodes.size(); ++input_index) {
                if ((input_index & 0xffU) == 0U && stop.stop_requested())
                    return cancelled();
                if (input_index != 0U && !append_bounded(display, ", "))
                    return output_limit();
                const auto input = operation.input_varnodes[input_index];
                const auto value = value_indices.find(input);
                if (value == value_indices.end()) {
                    const auto fallback = core::source_materialization_high_pcode_value_id(input);
                    if (!append_bounded(display, fallback))
                        return output_limit();
                } else {
                    const auto value_index = value->second;
                    if (!append_bounded(display, output.values[value_index].label))
                        return output_limit();
                    output.uses[next_use[value_index]++] = operation.sequence;
                }
            }
            if (operation.output_varnode) {
                if (!append_bounded(display, " -> "))
                    return output_limit();
                const auto value = value_indices.find(*operation.output_varnode);
                if (value == value_indices.end()) {
                    const auto fallback = core::source_materialization_high_pcode_value_id(*operation.output_varnode);
                    if (!append_bounded(display, fallback))
                        return output_limit();
                } else if (!append_bounded(display, output.values[value->second].label)) {
                    return output_limit();
                }
            }
            output.operations.push_back(core::SourceMaterializationHighPcodeOperationProjection{
                .category = category,
                .display = std::move(display),
            });
        }
        return output;
    }

private:
    [[nodiscard]] static core::Result<core::SourceMaterializationHighPcodeProjection> invalid(std::string message) {
        return std::unexpected(core::Error{core::DiagnosticCode::invalid_argument, std::move(message), {}});
    }

    [[nodiscard]] static core::Result<core::SourceMaterializationHighPcodeProjection> output_limit() {
        return invalid("High-Pcode projected output exceeds its configured byte budget");
    }

    [[nodiscard]] static core::Result<core::SourceMaterializationHighPcodeProjection> cancelled() {
        return std::unexpected(core::Error{core::DiagnosticCode::cancelled, "High-Pcode projection was cancelled", {}});
    }

    [[nodiscard]] static std::string address_string(std::uint64_t offset) {
        return std::format("0x{:X}", offset);
    }

    [[nodiscard]] static std::string value_kind(const core::DecompilationVarnodeProvenance& varnode) {
        if (varnode.space == "const")
            return "constant";
        if (varnode.space == "stack")
            return "stack";
        if (varnode.space == "register")
            return varnode.defining_op ? "register" : (varnode.high_variable_name.empty() ? "register" : "parameter");
        if (varnode.space == "ram")
            return varnode.defining_op ? "memory" : (varnode.high_variable_name.empty() ? "memory" : "parameter");
        if (varnode.space == "unique")
            return "temporary";
        return "unknown";
    }

    [[nodiscard]] static std::string value_label(const core::DecompilationVarnodeProvenance& varnode) {
        if (varnode.space == "const")
            return address_string(varnode.offset);
        if (!varnode.high_variable_name.empty()) {
            if (varnode.defining_op)
                return varnode.high_variable_name + "_" + std::to_string(varnode.create_index);
            return varnode.high_variable_name;
        }
        if (varnode.space == "register") {
            static constexpr std::array<std::pair<std::uint64_t, std::string_view>, 8> names{{
                {0x00U, "RAX"}, {0x08U, "RCX"}, {0x10U, "RDX"}, {0x18U, "RBX"},
                {0x20U, "RSP"}, {0x28U, "RBP"}, {0x30U, "RSI"}, {0x38U, "RDI"},
            }};
            if (const auto name = std::ranges::find_if(names, [&](const auto& entry) {
                    return entry.first == varnode.offset;
                });
                name != names.end())
                return std::string{name->second};
            const auto address = address_string(varnode.offset);
            return "reg_0x" + address.substr(2U);
        }
        if (varnode.space == "stack")
            return "stack_" + address_string(varnode.offset);
        if (varnode.space == "ram")
            return "mem[" + address_string(varnode.offset) + "]";
        if (varnode.space == "unique")
            return "tmp_" + std::to_string(varnode.create_index);
        return varnode.space + ":" + address_string(varnode.offset);
    }

    [[nodiscard]] static std::string operation_category(std::string_view opcode) {
        if (opcode == "MULTIEQUAL")
            return "merge";
        if (opcode == "CALL" || opcode == "CALLIND" || opcode == "CALLOTHER")
            return "call";
        if (opcode == "BRANCH" || opcode == "CBRANCH" || opcode == "BRANCHIND" || opcode == "RETURN")
            return "branch";
        if (opcode == "LOAD" || opcode == "STORE")
            return "memory";
        if (opcode.starts_with("INT_") || opcode.starts_with("FLOAT_"))
            return "arithmetic";
        if (opcode.starts_with("BOOL_") || opcode == "INT_EQUAL" || opcode == "INT_NOTEQUAL")
            return "comparison";
        if (opcode == "COPY" || opcode == "CAST" || opcode == "SUBPIECE" || opcode == "PIECE" ||
            opcode == "ZEXT" || opcode == "SEXT")
            return "cast";
        return "other";
    }
};

} // namespace recode::services::source_materialization
