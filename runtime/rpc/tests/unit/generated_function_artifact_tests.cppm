// Module purpose: Verifies canonical generated-function declarations, field mappings, native-name fallback, and caller reports.
// Its focused builder helper and project fixture support declaration/report contracts without server transport setup.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.generated_function_artifact;

import recode.runtime.rpc.tests;
import recode.runtime.rpc.tests.scoped_rpc_project;
import std;

namespace recode::runtime::rpc::tests {
namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace source = recode::runtime::rpc::service::source;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;

namespace {
/// Builds one generated-function artifact with production declaration rendering and isolated empty project state.
/// @param function Canonical function snapshot whose name and optional signature should appear in the artifact.
/// @param decompilation Native C source that may still contain an address-derived fallback name.
/// @param data_types Optional project types needed to resolve member accesses while building source-map entries.
/// @return Generated source after the production text builder reconciles its declaration.
[[nodiscard]] source::GeneratedFunctionArtifact build_named_function_artifact(
    const core::FunctionSnapshot& function, const core::Decompilation& decompilation,
    std::span<const core::DataTypeDescriptor> data_types = {}) {
    const std::vector<core::DataObject> data_objects;
    const std::vector<core::Symbol> symbols;
    const std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    const std::map<std::string, std::pair<std::string, std::string>> global_renames;
    const std::map<std::string, std::pair<std::string, std::string>> function_renames;
    const std::map<std::string, std::string> global_type_overrides;
    // Empty local overlays keep this helper focused on function declaration rendering while satisfying borrowed refs.
    const std::map<std::string, std::string> local_type_overrides;
    const std::map<std::string, core::VariableDescription> local_variable_type_bindings;
    std::map<std::string, std::string> global_symbol_names;
    std::map<std::string, std::string> parameter_symbol_names;
    std::map<std::string, std::string> local_symbol_names;

    // Stable test descriptors preserve the production builder's borrowed lookup lifetime without a project database.
    auto synthetic_types = std::make_shared<std::unordered_map<std::string, core::DataTypeDescriptor>>();
    const auto find_type = [synthetic_types](std::string_view type_id) -> const core::DataTypeDescriptor* {
        const auto key = std::string{type_id};
        auto [entry, inserted] = synthetic_types->try_emplace(key);
        if (inserted) {
            entry->second.id = key;
            entry->second.name = key;
        }
        return std::addressof(entry->second);
    };
    // The generated declaration only needs a predictable type token for these scalar test descriptors.
    const auto source_type_declaration = [](std::string_view type_id, std::string declarator) {
        std::string result{type_id};
        if (!declarator.empty())
            result += " " + declarator;
        return result;
    };
    const source::GeneratedSourceTextContext text_context{
        .find_type = find_type,
        .source_type_declaration = source_type_declaration,
    };
    // Empty project overlays and relationships isolate the declaration while satisfying the production builder.
    const source::GeneratedFunctionArtifactBuildContext build_context{
        .data_types = data_types,
        .data_objects = data_objects,
        .symbols = symbols,
        .variable_renames = variable_renames,
        .global_renames = global_renames,
        .function_renames = function_renames,
        .global_type_overrides = global_type_overrides,
        .local_type_overrides = local_type_overrides,
        .local_variable_type_bindings = local_variable_type_bindings,
        .global_symbol_names = global_symbol_names,
        .parameter_symbol_names = parameter_symbol_names,
        .local_symbol_names = local_symbol_names,
        // Preserve the canonical snapshot signature so both native and signature-backed paths use production logic.
        .signature_for_source = [&function](const core::FunctionSnapshot&, std::string_view) {
            return function.signature;
        },
        // Route every artifact through the real declaration renderer under test.
        .render_function_declaration = [&text_context](
                                           const core::FunctionSnapshot& target, std::string_view generated_source,
                                           const std::optional<core::FunctionSignature>& signature) {
            return source::GeneratedSourceTextBuilder::render_function_declaration(
                target, generated_source, signature, text_context);
        },
        .type_name = [](std::string_view type_id) { return std::string{type_id}; },
        // The test source has no calls, branch provenance, or declaration mappings beyond the function text itself.
        .called_functions = [](const core::FunctionSnapshot&) {
            return std::vector<const core::FunctionSnapshot*>{};
        },
        // Stable placeholder paths meet the artifact contract without introducing unrelated generated-file state.
        .function_source_relative_path = [](const core::FunctionSnapshot& target, std::string_view extension) {
            return std::filesystem::path{"functions"} / target.key.entity.value() /
                   (target.key.entity.value() + std::string{extension});
        },
        .function_source_name = [](const core::FunctionSnapshot& target) { return target.name; },
        .preceding_branch_condition_address = [](const core::FunctionSnapshot&, std::uint64_t) {
            return std::optional<std::string>{};
        },
        .append_declaration_entries = [](JsonValue::Array&, const core::FunctionSnapshot&,
                                         const std::optional<core::FunctionSignature>&, std::string_view,
                                         std::size_t) {},
    };
    return source::GeneratedFunctionArtifactBuilder::build(function, decompilation, build_context);
}
/// Ensures a recovered project name replaces the native address label in generated function source.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesCanonicalNameInPlaceOfNativeAddressLabel) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"errno-map-os-error"}, core::Address{ram, 0x140002AB4U}};
    function.name = "__acrt_errno_map_os_error_ptd";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"void_t"};
    signature.calling_convention.name = "__cdecl";
    signature.parameters.push_back(core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"uint8"}});
    function.signature = signature;

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void_t __cdecl FUN_140002AB4(uint8 param_1)\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("void_t __cdecl __acrt_errno_map_os_error_ptd(uint8 param_1)"),
              std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140002AB4"), std::string::npos) << artifact.source;
}

/// Ensures a direct member use receives a stable field mapping even when native decompiler markup omits field nodes.
TEST(RuntimeRpcGeneratedFunctionArtifact, MapsTypedMemberUsesWithoutNativeFieldMarkup) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"field-access-without-markup"}, core::Address{ram, 0x140001320U}};
    function.name = "snapshot_damage";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.int4"};
    signature.parameters.push_back(
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.pointer.ped"}});
    function.signature = signature;

    core::DataTypeDescriptor ped;
    ped.id = "type.ped";
    ped.name = "Ped";
    ped.kind = core::DataTypeKind::structure;
    ped.fields.push_back(core::DataTypeField{.id = "field.ped.health",
                                             .name = "health",
                                             .type_id = "type.int4",
                                             .offset = 24U,
                                             .length = 4U});
    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pointer.ped";
    ped_pointer.name = "PedPointer";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.size = 8U;
    ped_pointer.element_type = ped.id;
    const std::array data_types{ped, ped_pointer};

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "int4 FUN_140001320(Ped* param_1)\n{\n  // The same spelling in comments is not an editable field use.\n"
        "  const char* note = \"param_1->health\";\n  return param_1->health;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation, data_types);
    const auto field_entry = std::ranges::find_if(artifact.entries, [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.ped.health";
    });

    ASSERT_NE(field_entry, artifact.entries.end()) << artifact.source;
    EXPECT_EQ(field_entry->at("name").string(), "health");
    EXPECT_EQ(field_entry->at("typeId").string(), "type.int4");
    EXPECT_EQ(field_entry->at("parentTypeId").string(), "type.ped");
    EXPECT_EQ(std::ranges::count_if(artifact.entries, [](const auto& entry) {
                  return entry.at("entityType").string() == "field" &&
                         entry.at("entityId").string() == "field.ped.health";
              }),
              1U);
}

/// Ensures a known project name is retained in generated C even when no analyzed signature is available.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesCanonicalNameWithoutProjectSignature) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"named-unknown-signature"}, core::Address{ram, 0x140002AB4U}};
    function.name = "known_function_name";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void FUN_140002AB4()\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("void known_function_name()"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140002AB4"), std::string::npos) << artifact.source;
}

/// Ensures a semantic project name replaces the generated entry label when native parameters wrap across lines.
TEST(RuntimeRpcGeneratedFunctionArtifact, UsesCanonicalNameInMultilineDeclaration) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"eight-argument-caller"}, core::Address{ram, 0x140001BF0U}};
    function.name = "snapshot_eight_argument_caller";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source =
        "uint4 __cdecl\nFUN_140001BF0(uint4 param_1, uint4 param_2,\n             uint4 param_3)\n{\n  return param_1;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("snapshot_eight_argument_caller("), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140001BF0("), std::string::npos) << artifact.source;
}

/// Ensures parentheses inside a callable operator name are not mistaken for the start of its parameter list.
TEST(RuntimeRpcGeneratedFunctionArtifact, PreservesCanonicalCallOperatorName) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"lambda-call-operator"}, core::Address{ram, 0x140003044U}};
    function.name = "<lambda_fixture>::operator()";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void <lambda_fixture>::operator()(undefined8 *param_1)\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("void <lambda_fixture>::operator()(undefined8 *param_1)"), std::string::npos)
        << artifact.source;
    EXPECT_EQ(artifact.source.find("<lambda_fixture><lambda_fixture>"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("operator()()"), std::string::npos) << artifact.source;
}

/// Verifies an inter-function tail branch is reported as a callee while a branch inside the current body is not.
TEST(RuntimeRpcFunctionReport, ReportsCrossFunctionTailBranchesAsCallees) {
    ScopedRpcProject project;
    ASSERT_TRUE(project.facade());

    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot caller;
    caller.key = core::FunctionKey{core::EntityId{"report-tail-branch-caller"}, core::Address{ram, 0x1000U}};
    caller.name = "__acrt_AppPolicyGetProcessTerminationMethodInternal";
    caller.body.add(core::AddressRange{caller.key.entry, caller.key.entry});
    caller.instruction_starts.push_back(caller.key.entry.offset);

    core::FunctionSnapshot callee;
    callee.key = core::FunctionKey{core::EntityId{"report-tail-branch-callee"}, core::Address{ram, 0x2000U}};
    callee.name = "_guard_dispatch_icall";
    std::vector<core::FunctionSnapshot> functions{caller, callee};

    core::Instruction branch;
    branch.key = core::InstructionKey{core::EntityId{"report-tail-branch-instruction"}, caller.key.entry};
    branch.length = 5U;
    branch.mnemonic = "JMP";
    branch.assembly = "0x2000";
    branch.flow.kind = core::FlowKind::branch;
    branch.flow.target = callee.key.entry;
    std::vector<core::Instruction> instructions{branch};
    const std::map<core::Address, std::size_t> instruction_positions{{branch.key.address, 0U}};
    const std::string image_id{"report-tail-branch-image"};
    const std::uint64_t listing_version{};
    const std::string project_id{"report-tail-branch-project"};
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision{};

    // Resolve only the two stable fixture identities requested or reached by this report.
    const auto find_function = [&functions](std::string_view requested_id) -> const core::FunctionSnapshot& {
        const auto found = std::ranges::find_if(functions, [requested_id](const auto& function) {
            return function.key.entity.value() == requested_id;
        });
        if (found == functions.end())
            throw std::out_of_range("Unknown report fixture function");
        return *found;
    };
    // Keep relationship links deterministic by using the same uppercase hexadecimal form as production reports.
    const auto address_string = [](const core::Address& address) {
        return std::format("0x{:X}", address.offset);
    };
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .instruction_index_by_address = instruction_positions,
        .image_id = image_id,
        .listing_version = listing_version,
        .facade = project.facade(),
        .find_function = find_function,
        // A stable minimal signature lets this test focus on caller/callee relationship rendering.
        .function_metadata = [](const core::FunctionSnapshot& function) {
            return object({{"signature", "void " + function.name + "(void)"}});
        },
        .address_string = address_string,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        // A minimal source body keeps decompilation output from obscuring the relationship assertions.
        .generated_source = [](const core::FunctionSnapshot& function, bool& cache_hit) {
            cache_hit = false;
            return "void " + function.name + "(void)\n{\n  return;\n}\n";
        },
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};
    // Restrict the export to the caller so the target must be linked as a relationship instead of another report.
    const auto generate_caller_report = [&endpoint, &functions] {
        return endpoint.function_reports_generate(
            object({{"functionIds", JsonValue::Array{JsonValue{functions.front().key.entity.value()}}}}));
    };
    const std::string callee_link{"- [FUN_2000.md](FUN_2000.md)"};

    const auto tail_branch = generate_caller_report();
    ASSERT_EQ(tail_branch.at("generatedFunctionCount").integer(), 1);
    const auto& tail_branch_markdown = tail_branch.at("reports").array().front().at("markdown").string();
    EXPECT_NE(tail_branch_markdown.find(callee_link), std::string::npos) << tail_branch_markdown;
    EXPECT_NE(tail_branch_markdown.find("_guard_dispatch_icall"), std::string::npos) << tail_branch_markdown;

    // Overlapping function bodies identify this same destination as local flow, so it must not become a call edge.
    functions.front().body.add(core::AddressRange{caller.key.entry, callee.key.entry});
    const auto in_body_branch = generate_caller_report();
    EXPECT_EQ(in_body_branch.at("reports").array().front().at("markdown").string().find(callee_link),
              std::string::npos);

    // Ordinary decoded CALL flow remains a callee relationship independent of body overlap.
    instructions.front().flow.kind = core::FlowKind::call;
    const auto direct_call = generate_caller_report();
    EXPECT_NE(direct_call.at("reports").array().front().at("markdown").string().find(callee_link), std::string::npos);
}

/// Ensures a synthetic snapshot label does not erase a semantic name already present in native output.
TEST(RuntimeRpcGeneratedFunctionArtifact, RetainsNativeNameWhenSnapshotHasOnlyAddressFallback) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"native-named-function"}, core::Address{ram, 0x140002AB4U}};
    function.name = "FUN_140002AB4";

    core::Decompilation decompilation;
    decompilation.function = function.key;
    decompilation.c_source = "void native_symbol_name()\n{\n  return;\n}\n";

    const auto artifact = build_named_function_artifact(function, decompilation);

    EXPECT_NE(artifact.source.find("void native_symbol_name()"), std::string::npos) << artifact.source;
    EXPECT_EQ(artifact.source.find("FUN_140002AB4()"), std::string::npos) << artifact.source;
}
} // namespace
} // namespace recode::runtime::rpc::tests
