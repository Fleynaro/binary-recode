// Module purpose: Exercises the production Low-Pcode-to-High-Pcode-to-snapshot-schema pipeline with complex memory,
// array, global, object, return, and callee fixtures. Complete canonical schema JSON is compared with reviewed files
// so changes to any generated route, access role, ABI binding, call boundary, or array bound remain visible.
module;

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

export module recode.service.test_snapshots.tests.high_pcode_schema;

import decompiler;
import decompiler_test_support;
import recode.core;
import recode.core.low_pcode;
import recode.service.test_snapshots.high_pcode_schema;
import std;

namespace recode::services::test_snapshots::tests {
namespace core = recode::core;
namespace low_pcode = recode::core::low_pcode;
namespace test_support = recode::decompiler::test_support;
using Json = nlohmann::json;

/// Describes one Low-Pcode fixture used to exercise the complete decompilation-to-schema flow.
struct SchemaPipelineScenario {
    /// Stable reviewed-golden name.
    std::string name;
    /// Entry address at which the real native decompiler fixture is evaluated.
    std::uint64_t entry{};
    /// Ordered decoder instructions containing the hand-authored Low-Pcode semantics.
    std::vector<core::DecodedInstruction> instructions;
    /// ABI/module metadata required by schema generation but not represented by the SSA graph.
    HighPcodeSnapshotContext context;
};

/// Creates one decoded instruction from explicit Low-Pcode operations.
/// @param address Machine instruction address used by the decompiler provenance graph.
/// @param operations Low-Pcode operations whose outputs are converted to native High-Pcode SSA.
/// @return Complete decoder input for one scripted instruction.
[[nodiscard]] core::DecodedInstruction instruction(std::uint64_t address, std::vector<core::PcodeOp> operations) {
    core::DecodedInstruction result;
    result.address = address;
    result.length = 1U;
    result.mnemonic = "fixture";
    result.assembly = "fixture";
    result.pcode = std::move(operations);
    return result;
}

/// Builds a stable Windows x64 context around one selected fixture function.
/// @param entry Function entry address and decompiler flow start.
/// @param parameters Ordered argument facts used for ABI bindings and incoming pointer roots.
/// @param result Optional return fact captured at the function's final RET.
/// @return Context with deterministic image-relative identities and bounded array capture.
[[nodiscard]] HighPcodeSnapshotContext context_for(std::uint64_t entry,
                                                   std::vector<SnapshotSchemaValueFacts> parameters,
                                                   std::optional<SnapshotSchemaValueFacts> result) {
    HighPcodeSnapshotContext context;
    context.recording.operation_id = core::OperationId{"schema-pipeline-test"};
    context.recording.target_key = "fixture." + std::to_string(entry);
    context.recording.target = core::SnapshotAddressSelector{"fixture.exe", {}, entry - 0x1000U};
    context.recording.abi = core::SnapshotAbiSchema{"x86:LE:64:default", 8U, core::debugger::ByteOrder::little,
                                                    "windows-x64", "rsp"};
    context.recording.limits.default_array_elements = 3U;
    context.module = "fixture.exe";
    context.image_base = 0x1000U;
    context.image_size = 0x1000U;
    context.parameters = std::move(parameters);
    context.result = std::move(result);
    return context;
}

/// Decompiles the scripted Low-Pcode instructions and adapts the produced SSA provenance to the runtime core model.
/// @param entry Function entry address shared by the decoder and project graph.
/// @param instructions Low-Pcode-backed decoder instructions supplied to the production decompiler.
/// @param name Stable fixture name used for the decompiler's function identity.
/// @return Portable core decompilation containing the real generated High-Pcode, values, operations, and instruction
/// provenance.
/// @throws std::runtime_error When the decompiler cannot produce a complete High-Pcode SSA graph.
[[nodiscard]] core::Decompilation decompile_low_pcode(std::uint64_t entry,
                                                      std::vector<core::DecodedInstruction> instructions,
                                                      std::string name) {
    std::uint64_t body_size{};
    std::vector<std::pair<std::uint64_t, std::uint32_t>> instruction_lengths;
    instruction_lengths.reserve(instructions.size());
    for (const auto& decoded : instructions) {
        if (decoded.address < entry || decoded.length == 0U ||
            decoded.length > std::numeric_limits<std::uint32_t>::max() ||
            decoded.address - entry > std::numeric_limits<std::uint64_t>::max() - decoded.length)
            throw std::invalid_argument("Scripted Low-Pcode instruction is outside the fixture function body.");
        body_size = std::max(body_size, decoded.address - entry + decoded.length);
        instruction_lengths.emplace_back(decoded.address, static_cast<std::uint32_t>(decoded.length));
    }
    if (body_size == 0U)
        throw std::invalid_argument("Scripted Low-Pcode fixture must contain at least one decoded instruction.");
    auto native = test_support::decompile_scripted(entry, body_size, std::move(instructions), std::move(name));
    if (native.pcode_provenance.empty() || native.varnode_provenance.empty() || native.high_pcode.empty())
        throw std::runtime_error("The production decompiler did not emit a complete High-Pcode SSA graph.");
    core::Decompilation graph;
    graph.function = core::FunctionKey{core::EntityId{"fixture.function"},
                                       core::Address{core::AddressSpaceId{"ram"}, entry}};
    graph.status = core::DecompilationStatus::complete;
    graph.high_pcode = std::move(native.high_pcode);
    graph.varnode_provenance.reserve(native.varnode_provenance.size());
    for (const auto& value : native.varnode_provenance)
        graph.varnode_provenance.push_back(core::DecompilationVarnodeProvenance{
            .create_index = value.create_index,
            .space = value.space,
            .offset = value.offset,
            .size = value.size,
            .defining_op = value.defining_op,
            .high_variable_name = value.high_variable_name,
            .clang_node_ids = value.clang_node_ids,
            .referenced_operation = value.referenced_operation,
            .stable_symbol_identity = value.stable_symbol_identity,
            .symbol_first_use_address = value.symbol_first_use_address,
        });
    graph.pcode_provenance.reserve(native.pcode_provenance.size());
    for (const auto& operation : native.pcode_provenance) {
        std::vector<core::DecompilationPhiInputProvenance> phi_inputs;
        phi_inputs.reserve(operation.phi_inputs.size());
        for (const auto& input : operation.phi_inputs)
            phi_inputs.push_back(core::DecompilationPhiInputProvenance{input.operand_ordinal,
                                                                       input.predecessor_block,
                                                                       input.predecessor_outgoing_ordinal,
                                                                       input.incoming_ordinal});
        graph.pcode_provenance.push_back(core::DecompilationPcodeOperationProvenance{
            .sequence = operation.sequence,
            .opcode = operation.opcode,
            .opcode_value = operation.opcode_value,
            .address_space = operation.address_space,
            .address = operation.address,
            .output_varnode = operation.output_varnode,
            .input_varnodes = operation.input_varnodes,
            .clang_node_ids = operation.clang_node_ids,
            .parent_block = operation.parent_block,
            .phi_inputs = std::move(phi_inputs),
            .memory_space = operation.memory_space,
            .call_target_space = operation.call_target_space,
            .call_target_address = operation.call_target_address,
        });
    }
    graph.instruction_provenance.reserve(native.instruction_provenance.size());
    for (const auto& source : native.instruction_provenance)
        graph.instruction_provenance.push_back(core::DecompilationInstructionProvenance{
            .address_space = source.address_space,
            .address = source.address,
            .length = source.length,
            .pcode_operations = source.pcode_operations,
            .clang_node_ids = source.clang_node_ids,
        });
    for (const auto& [address, length] : instruction_lengths) {
        auto provenance = std::ranges::find(graph.instruction_provenance, address,
                                             &core::DecompilationInstructionProvenance::address);
        if (provenance == graph.instruction_provenance.end()) {
            core::DecompilationInstructionProvenance scripted_provenance;
            scripted_provenance.address_space = "ram";
            scripted_provenance.address = address;
            scripted_provenance.length = length;
            for (const auto& operation : graph.pcode_provenance)
                if (operation.address == address)
                    scripted_provenance.pcode_operations.push_back(operation.sequence);
            graph.instruction_provenance.push_back(std::move(scripted_provenance));
        } else if (provenance->length == 0U) {
            provenance->length = length;
        }
    }
    return graph;
}

/// Converts an address selector to the stable JSON shape used by schema goldens.
/// @param selector Module-qualified symbol or relative address selected by the schema.
/// @return JSON object containing module, symbol, and optional RVA.
[[nodiscard]] Json selector_json(const core::SnapshotAddressSelector& selector) {
    return Json{{"module", selector.module}, {"symbol", selector.symbol},
                {"relativeAddress", selector.relative_address ? Json(*selector.relative_address) : Json{}}};
}

/// Converts one address expression to an explicit root-and-steps JSON object.
/// @param expression Root and pointer transforms used to pin one memory object.
/// @return Full route JSON without process-specific absolute addresses.
[[nodiscard]] Json expression_json(const core::SnapshotAddressExpression& expression) {
    const auto& root = expression.root;
    Json root_json{{"kind", std::to_underlying(root.kind)},
                   {"register", root.register_name},
                   {"module", root.module},
                   {"symbol", root.symbol},
                   {"relativeAddress", root.relative_address ? Json(*root.relative_address) : Json{}},
                   {"schemaId", root.schema_id},
                   {"objectId", root.object_id}};
    Json steps = Json::array();
    for (const auto& step : expression.steps)
        steps.push_back(Json{{"kind", std::to_underlying(step.kind)}, {"offset", step.offset}});
    return Json{{"root", std::move(root_json)}, {"steps", std::move(steps)}};
}

/// Converts a prepared capture schema to stable JSON for reviewable full-text comparison.
/// @param schema Target or callee boundary schema derived from High-Pcode.
/// @return JSON object containing every schema field and every object, binding, and cell.
[[nodiscard]] Json schema_json(const core::SnapshotCaptureSchema& schema) {
    Json objects = Json::array();
    for (const auto& object : schema.objects)
        objects.push_back(Json{{"objectId", object.object_id},
                               {"base", expression_json(object.base)},
                               {"extentKind", std::to_underlying(object.extent_kind)},
                               {"fixedBytes", object.fixed_bytes},
                               {"countBindingId", object.count_binding_id},
                               {"elementStride", object.element_stride},
                               {"maximumElements", object.maximum_elements},
                               {"alignment", object.alignment},
                               {"nullPolicy", std::to_underlying(object.on_null)}});
    Json bindings = Json::array();
    for (const auto& binding : schema.bindings)
        bindings.push_back(Json{{"bindingId", binding.binding_id},
                                {"role", binding.role},
                                {"argumentIndex", binding.argument_index ? Json(*binding.argument_index) : Json{}},
                                {"typeId", binding.type_id},
                                {"register", binding.register_name},
                                {"registerByteOffset", binding.register_byte_offset},
                                {"stackPointerOffset", binding.stack_pointer_offset ? Json(*binding.stack_pointer_offset)
                                                                                       : Json{}},
                                {"width", binding.width},
                                {"encoding", std::to_underlying(binding.encoding)}});
    Json cells = Json::array();
    for (const auto& cell : schema.cells)
        cells.push_back(Json{{"cellId", cell.cell_id},
                             {"objectId", cell.object_id},
                             {"offset", cell.offset},
                             {"elementWidth", cell.element_width},
                             {"countKind", std::to_underlying(cell.count_kind)},
                             {"fixedCount", cell.fixed_count},
                             {"countBindingId", cell.count_binding_id},
                             {"maximumCount", cell.maximum_count},
                             {"stride", cell.stride},
                             {"read", cell.read},
                             {"write", cell.write},
                             {"encoding", std::to_underlying(cell.encoding)}});
    return Json{{"schemaId", schema.schema_id},
                {"fingerprint", schema.fingerprint},
                {"phase", std::to_underlying(schema.phase)},
                {"objects", std::move(objects)},
                {"bindings", std::move(bindings)},
                {"cells", std::move(cells)}};
}

/// Serializes every prepared request field in canonical JSON for full-text schema review.
/// @param request Recording request generated from a decompiler SSA graph.
/// @return Stable UTF-8 JSON ending with exactly one newline.
[[nodiscard]] std::string request_json(const core::SnapshotRecordingRequest& request) {
    Json schemas = Json::array();
    for (const auto& schema : request.schemas)
        schemas.push_back(schema_json(schema));
    Json calls = Json::array();
    for (const auto& site : request.call_sites)
        calls.push_back(Json{{"siteKey", site.site_key},
                             {"instruction", selector_json(site.instruction)},
                             {"continuation", selector_json(site.continuation)},
                             {"calleeKey", site.callee_key},
                             {"mode", std::to_underlying(site.mode)}});
    Json callees = Json::array();
    for (const auto& callee : request.callees)
        callees.push_back(Json{{"calleeKey", callee.callee_key},
                               {"identity", selector_json(callee.identity)},
                               {"enterSchemaId", callee.enter_schema_id},
                               {"leaveSchemaId", callee.leave_schema_id}});
    Json returns = Json::array();
    for (const auto& site : request.return_sites)
        returns.push_back(selector_json(site));
    Json result{{"schemaVersion", 1},
                {"targetKey", request.target_key},
                {"target", selector_json(request.target)},
                {"enterSchemaId", request.enter_schema_id},
                {"leaveSchemaId", request.leave_schema_id},
                {"returnSites", std::move(returns)},
                {"callSites", std::move(calls)},
                {"callees", std::move(callees)},
                {"schemas", std::move(schemas)},
                {"abi", {{"architecture", request.abi.architecture},
                          {"pointerBytes", request.abi.pointer_bytes},
                          {"byteOrder", std::to_underlying(request.abi.byte_order)},
                          {"callingConvention", request.abi.calling_convention},
                          {"stackPointerRegister", request.abi.stack_pointer_register}}},
                {"limits", {{"defaultArrayElements", request.limits.default_array_elements},
                             {"maximumMemoryBytes", request.limits.maximum_memory_bytes},
                             {"maximumObjects", request.limits.maximum_objects},
                             {"maximumCalls", request.limits.maximum_calls},
                             {"maximumPathSteps", request.limits.maximum_path_steps}}}};
    return result.dump(2) + "\n";
}

/// Generates one requested fixture using actual native High-Pcode output from the test decompiler.
/// @param name Stable scenario name selecting one function's Low-Pcode source and ABI facts.
/// @return Decompilation graph plus matching schema-analysis context.
[[nodiscard]] std::pair<core::Decompilation, HighPcodeSnapshotContext> make_scenario(std::string_view name) {
    constexpr std::uint64_t entry = 0x1000U;
    const auto reg = [](std::uint64_t offset, std::uint32_t size = 8U) { return low_pcode::reg(offset, size); };
    const auto constant = [](std::uint64_t value, std::uint32_t size = 8U) { return low_pcode::constant(value, size); };
    const auto unique = [](std::uint64_t offset, std::uint32_t size = 8U) { return low_pcode::unique(offset, size); };
    // The scripted decoder advances by the previous instruction's declared length, so each fixture's return must
    // occupy the byte immediately following the entry instruction rather than leaving an undecodable address gap.
    const auto ret = [&] { return instruction(entry + 1U, {low_pcode::RETURN(constant(0U))}); };
    std::vector<core::DecodedInstruction> instructions;
    HighPcodeSnapshotContext context;
    if (name == "field_read") {
        instructions.push_back(instruction(entry, {low_pcode::INT_ADD(unique(0x100U), reg(8U), constant(8U)),
                                                    low_pcode::LOAD(unique(0x108U, 4U), unique(0x100U), "ram"),
                                                    low_pcode::COPY(reg(0U, 4U), unique(0x108U, 4U))}));
        instructions.push_back(ret());
        context = context_for(entry, {{"int32", 8U, true, false}}, SnapshotSchemaValueFacts{"int32", 4U});
    } else if (name == "array_write") {
        instructions.push_back(instruction(entry,
            {low_pcode::INT_MULT(unique(0x100U, 8U), reg(0x10U, 4U), constant(4U)),
             low_pcode::INT_ADD(unique(0x108U, 8U), reg(8U), unique(0x100U, 8U)),
             low_pcode::STORE(unique(0x108U, 8U), reg(0x80U, 4U), "ram")}));
        instructions.push_back(ret());
        context = context_for(entry, {{"int32_array", 8U, true, false, true, 4U},
                                      {"int32", 4U, false, false}, {"int32", 4U, false, false}}, std::nullopt);
    } else if (name == "nested_object") {
        instructions.push_back(instruction(entry, {low_pcode::INT_ADD(unique(0x100U), reg(8U), constant(8U)),
                                                    low_pcode::LOAD(unique(0x108U), unique(0x100U), "ram"),
                                                    low_pcode::PTRSUB(unique(0x110U), unique(0x108U), constant(0x10U)),
                                                    low_pcode::LOAD(unique(0x118U, 4U), unique(0x110U), "ram"),
                                                    low_pcode::COPY(reg(0U, 4U), unique(0x118U, 4U))}));
        instructions.push_back(ret());
        context = context_for(entry, {{"node_pointer", 8U, true, false}}, SnapshotSchemaValueFacts{"int32", 4U});
    } else if (name == "class_field_write") {
        instructions.push_back(instruction(entry, {low_pcode::PTRSUB(unique(0x100U), reg(8U), constant(0x18U)),
                                                    low_pcode::STORE(unique(0x100U), reg(0x10U, 4U), "ram")}));
        instructions.push_back(ret());
        context = context_for(entry, {{"class_pointer", 8U, true, false}, {"int32", 4U, false, false}},
                              std::nullopt);
    } else if (name == "global_increment") {
        instructions.push_back(instruction(entry, {low_pcode::LOAD(unique(0x100U, 4U), constant(0x1900U), "ram"),
                                                    low_pcode::INT_ADD(unique(0x108U, 4U), unique(0x100U, 4U),
                                                                       constant(1U, 4U)),
                                                    low_pcode::STORE(constant(0x1900U), unique(0x108U, 4U), "ram"),
                                                    low_pcode::COPY(reg(0U, 4U), unique(0x108U, 4U))}));
        instructions.push_back(ret());
        context = context_for(entry, {}, SnapshotSchemaValueFacts{"uint32", 4U});
    } else if (name == "global_direct_varnode") {
        const auto global = low_pcode::varnode("ram", 0x1900U, 4U);
        instructions.push_back(instruction(entry, {low_pcode::COPY(unique(0x100U, 4U), global),
                                                    low_pcode::INT_ADD(unique(0x108U, 4U), unique(0x100U, 4U),
                                                                       constant(1U, 4U)),
                                                    low_pcode::COPY(global, unique(0x108U, 4U)),
                                                    low_pcode::COPY(reg(0U, 4U), unique(0x108U, 4U)),
                                                    // Keep a real branch boundary so its code target cannot be
                                                    // misclassified as a direct data reference by schema analysis.
                                                    low_pcode::BRANCH(constant(entry + 1U))}));
        instructions.push_back(ret());
        context = context_for(entry, {}, SnapshotSchemaValueFacts{"uint32", 4U});
    } else if (name == "local_callee") {
        instructions.push_back(instruction(entry, {core::PcodeOp{core::PcodeOpcode::call, std::nullopt,
                                                                  {constant(0x1800U), reg(8U, 4U)}}}));
        instructions.push_back(ret());
        context = context_for(entry, {{"int32", 4U, false, false}}, SnapshotSchemaValueFacts{"int32", 4U});
        context.callees.push_back(HighPcodeSnapshotCallee{0x1800U, "fixture.increment",
                                                          {"fixture.exe", {}, 0x800U},
                                                          {{"int32", 4U, false, false}},
                                                          SnapshotSchemaValueFacts{"int32", 4U}});
    } else if (name == "external_import") {
        instructions.push_back(instruction(entry, {core::PcodeOp{core::PcodeOpcode::call, std::nullopt,
                                                                  {constant(0x1f00U), reg(8U)}}}));
        instructions.push_back(ret());
        context = context_for(entry, {{"void_pointer", 8U, true, false}}, std::nullopt);
        context.callees.push_back(HighPcodeSnapshotCallee{
            0x1f00U, "kernel32.GetTickCount", {"kernel32.dll", "GetTickCount", std::nullopt},
            {{"void_pointer", 8U, true, false, true, 1U}}, SnapshotSchemaValueFacts{"float64", 8U, false, true}});
    } else if (name == "indirect_passthrough") {
        instructions.push_back(instruction(entry, {core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt,
                                                                  {reg(8U)}}}));
        instructions.push_back(ret());
        context = context_for(entry, {{"callback_pointer", 8U, true, false}}, std::nullopt);
    } else if (name == "stack_arguments") {
        instructions.push_back(instruction(entry, {low_pcode::RETURN(constant(0U))}));
        context = context_for(entry, {{"i32", 4U, false, false}, {"i32", 4U, false, false},
                                      {"i32", 4U, false, false}, {"i32", 4U, false, false},
                                      {"i32", 4U, false, false}, {"i64", 8U, false, false}},
                              SnapshotSchemaValueFacts{"void", 0U});
    } else if (name == "callee_array_effect") {
        instructions.push_back(instruction(entry, {core::PcodeOp{core::PcodeOpcode::call, std::nullopt,
                                                                  {constant(0x1800U), reg(8U)}}}));
        instructions.push_back(ret());
        context = context_for(entry, {{"i32_array", 8U, true, false, true, 4U}}, std::nullopt);
        context.callees.push_back(HighPcodeSnapshotCallee{0x1800U, "fixture.sort",
                                                          {"fixture.exe", {}, 0x800U},
                                                          {{"i32_array", 8U, true, false, true, 4U,
                                                            true, true}}, std::nullopt});
    } else if (name == "unresolved_memory") {
        instructions.push_back(instruction(entry, {low_pcode::LOAD(unique(0x100U, 4U), reg(0x80U), "ram"),
                                                    low_pcode::COPY(reg(0U, 4U), unique(0x100U, 4U))}));
        instructions.push_back(ret());
        context = context_for(entry, {}, SnapshotSchemaValueFacts{"int32", 4U});
    } else {
        throw std::invalid_argument("Unknown High-Pcode schema scenario: " + std::string{name});
    }
    return {decompile_low_pcode(entry, std::move(instructions), std::string{name}), std::move(context)};
}

/// Writes generated request JSON and compares every byte with the reviewed schema baseline.
/// @param name Stable fixture identifier shared by the generated and source golden paths.
/// @param text Complete canonical JSON request text, including its final newline.
void compare_schema_golden(std::string_view name, std::string_view text) {
    const auto source = std::filesystem::path{RECODE_TEST_SNAPSHOT_SOURCE_DIR} /
                        ("high_pcode_" + std::string{name} + ".json");
    const auto generated = std::filesystem::path{RECODE_TEST_SNAPSHOT_OUTPUT_DIR} /
                           ("high_pcode_" + std::string{name} + ".json");
    std::filesystem::create_directories(generated.parent_path());
    {
        std::ofstream output(generated, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output.is_open()) << "Unable to create generated schema: " << generated.string();
        output.write(text.data(), static_cast<std::streamsize>(text.size()));
        ASSERT_TRUE(output.good()) << "Unable to write generated schema: " << generated.string();
    }
#if RECODE_TEST_SNAPSHOT_MODE_REWRITE
    std::ofstream output(source, std::ios::binary | std::ios::trunc);
    ASSERT_TRUE(output.is_open()) << "Unable to rewrite schema golden: " << source.string();
    output.write(text.data(), static_cast<std::streamsize>(text.size()));
    ASSERT_TRUE(output.good()) << "Unable to write schema golden: " << source.string();
#else
    ASSERT_TRUE(std::filesystem::exists(source)) << "Missing schema golden: " << source.string();
    std::ifstream input(source, std::ios::binary);
    ASSERT_TRUE(input.is_open()) << "Unable to read schema golden: " << source.string();
    std::string expected{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    // Checked-in JSON can carry Windows line endings, while generated snapshots use canonical LF bytes.
    for (std::size_t offset = 0; (offset = expected.find("\r\n", offset)) != std::string::npos;)
        expected.erase(offset, 1U);
    EXPECT_EQ(expected, text) << "Full High-Pcode-derived schema differs; generated file: " << generated.string();
#endif
}

/// Provides one Low-Pcode fixture key to each complete-pipeline golden test.
class HighPcodeSchemaPipelineTest : public testing::TestWithParam<std::string> {};

/// Decompiles a complex Low-Pcode function, derives all schemas, and locks the complete request JSON to a golden.
TEST_P(HighPcodeSchemaPipelineTest, BuildsCompleteSchemaFromNativeHighPcodeSsa) {
    const auto [graph, context] = make_scenario(GetParam());
    ASSERT_FALSE(graph.high_pcode.empty());
    ASSERT_FALSE(graph.pcode_provenance.empty());
    ASSERT_FALSE(graph.varnode_provenance.empty());
    const HighPcodeSnapshotService service;
    const auto request = service.prepare(graph, context);
    if (GetParam() == "unresolved_memory") {
        ASSERT_FALSE(request);
        EXPECT_EQ(request.error().code, core::DiagnosticCode::unsupported);
        EXPECT_NE(request.error().message.find("cannot be rooted"), std::string::npos);
        return;
    }
    std::string operation_summary;
    for (const auto& operation : graph.pcode_provenance)
        operation_summary += operation.opcode + "[" + std::to_string(operation.opcode_value) + "]@" +
                             std::to_string(operation.address) + " ";
    for (const auto& operation : graph.pcode_provenance) {
        operation_summary += "inputs=";
        for (const auto input : operation.input_varnodes)
            operation_summary += std::to_string(input) + ",";
        operation_summary += " ";
    }
    for (const auto& value : graph.varnode_provenance)
        operation_summary += "v" + std::to_string(value.create_index) + "=" + value.space + ":" +
                             std::to_string(value.offset) + ":" + std::to_string(value.size) + ":def=" +
                             (value.defining_op ? std::to_string(*value.defining_op) : "input") + " ";
    for (const auto& instruction : graph.instruction_provenance)
        operation_summary += "instruction@" + std::to_string(instruction.address) + ":" +
                             std::to_string(instruction.length) + " ";
    ASSERT_TRUE(request) << (request ? "" : request.error().message + "\n" + graph.high_pcode + "\n" +
                                                operation_summary);
    compare_schema_golden(GetParam(), request_json(*request));
}

/// Keeps the schema builder's output deterministic across unordered SSA allocation and memory access visitation.
TEST(HighPcodeSchemaPipeline, RepeatedPreparationProducesIdenticalCompleteJson) {
    auto [graph, context] = make_scenario("nested_object");
    const HighPcodeSnapshotService service;
    const auto first = service.prepare(graph, context);
    ASSERT_TRUE(first) << (first ? "" : first.error().message);
    const auto second = service.prepare(graph, context);
    ASSERT_TRUE(second) << (second ? "" : second.error().message);
    EXPECT_EQ(request_json(*first), request_json(*second));
}

/// Ensures a CALLIND rooted in a declared function-pointer parameter becomes a recorded callee boundary when its
/// runtime callback identity is available from the invocation arguments.
TEST(HighPcodeSchemaPipeline, MocksIndirectCallThroughFunctionPointerParameter) {
    constexpr std::uint64_t entry = 0x1000U;
    auto graph = decompile_low_pcode(
        entry,
        {instruction(entry, {core::PcodeOp{core::PcodeOpcode::call_ind, std::nullopt,
                                            {low_pcode::reg(8U, 8U)}}}),
         instruction(entry + 1U, {low_pcode::RETURN(low_pcode::constant(0U, 8U))})},
        "indirect_callback");
    auto context = context_for(
        entry, {SnapshotSchemaValueFacts{.type_id = "fixture.callback", .width = 8U, .code_pointer = true}},
        std::nullopt);
    context.callees.push_back(HighPcodeSnapshotCallee{
        .pcode_target_address = 0U,
        .callee_key = "fixture.callback",
        .identity = {"fixture.exe", {}, 0x9000U},
        .parameters = {SnapshotSchemaValueFacts{"void_pointer", 8U, true, false, false, 4U}},
        .result = SnapshotSchemaValueFacts{"int32", 4U},
        .call_target_parameter_index = 0U,
    });

    const HighPcodeSnapshotService service;
    const auto request = service.prepare(graph, std::move(context));
    ASSERT_TRUE(request) << (request ? "" : request.error().message);
    ASSERT_EQ(request->call_sites.size(), 1U);
    EXPECT_EQ(request->call_sites.front().mode, core::SnapshotCallMode::mock);
    EXPECT_EQ(request->call_sites.front().callee_key, "fixture.callback");
    ASSERT_EQ(request->callees.size(), 1U);
    EXPECT_EQ(request->callees.front().identity.relative_address, 0x9000U);
}

INSTANTIATE_TEST_SUITE_P(LowToHighToSchema,
                         HighPcodeSchemaPipelineTest,
                         testing::Values("field_read", "array_write", "nested_object", "class_field_write",
                                         "global_increment", "global_direct_varnode", "local_callee", "external_import",
                                         "indirect_passthrough", "stack_arguments", "callee_array_effect",
                                         "unresolved_memory"));

} // namespace recode::services::test_snapshots::tests
