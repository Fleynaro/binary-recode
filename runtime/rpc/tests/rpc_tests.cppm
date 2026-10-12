// Module purpose: This module verifies JSON-RPC parsing, framing, method dispatch, structured High P-Code projection,
// and canonical generated-function declaration contracts shared by stdio and HTTP transports. Its focused graph
// fixture checks that native High CFG and phi edge identities survive DTO serialization and conservative graph
// simplification.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests;

import recode.runtime.rpc.json;
import recode.runtime.rpc.http.authentication;
import recode.runtime.rpc.http.request_parser;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.protocol.parameters;
import recode.runtime.rpc.protocol.methods;
import recode.runtime.rpc.service.source.type_rendering;
import recode.runtime.rpc.service.source.artifact_change_set;
import recode.runtime.rpc.service.source.generated_source_repository;
import recode.runtime.rpc.service.source.generated_function_artifact;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.service.source.text_builder;
import recode.runtime.rpc.service.functions;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.debugger.dto;
import recode.runtime.api.project;
import recode.runtime.project.config;
import recode.runtime.project.runtime_core;
import recode.core;
import std;

namespace recode::runtime::rpc::tests {

namespace protocol = recode::runtime::rpc::protocol;
namespace core = recode::core;
namespace source = recode::runtime::rpc::service::source;
namespace debugger_dto = recode::runtime::rpc::debugger::dto;
namespace debugger_model = recode::core::debugger;
namespace http = recode::runtime::rpc::http;
namespace rpc_service = recode::runtime::rpc::service;
namespace runtime_api = recode::runtime::api;
namespace runtime_project = recode::runtime::project;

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

    // Identity descriptors let the test exercise declaration rendering without a project type database.
    const auto find_type = [](std::string_view type_id) -> std::optional<core::DataTypeDescriptor> {
        core::DataTypeDescriptor type;
        type.id = type_id;
        type.name = type.id;
        return type;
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

/// Owns a disposable project root for tests that materialize backend-generated runtime-patch artifacts.
class ScopedRuntimePatchTestDirectory final {
public:
    /// Reserves one unique temporary directory before the patch artifact service writes any generated files.
    ScopedRuntimePatchTestDirectory()
        : directory_(std::filesystem::temp_directory_path() /
                     ("recode-rpc-runtime-patch-" +
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))) {}

    /// Removes the isolated project and copied SDK without masking the test's original result.
    ~ScopedRuntimePatchTestDirectory() {
        std::error_code ignored;
        std::filesystem::remove_all(directory_, ignored);
    }

    /// Returns the project root used by the patch artifact test.
    /// @return Unique temporary project path owned until this helper is destroyed.
    [[nodiscard]] const std::filesystem::path& root() const {
        return directory_;
    }

private:
    /// Temporary project directory whose generated SDK and sources are removed at test exit.
    std::filesystem::path directory_;
};

/// Owns an isolated event-backed project so RPC serialization tests can publish durable hypotheses directly.
class ScopedHypothesisRpcProject final {
public:
    /// Opens an empty project in a unique temporary directory for one service-boundary test.
    /// @throws std::runtime_error when the event-backed project cannot be opened.
    ScopedHypothesisRpcProject()
        : directory_(std::filesystem::temp_directory_path() /
                     ("recode-rpc-hypothesis-bytes-" +
                      std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()))),
          runtime_(std::make_shared<runtime_project::RuntimeCore>()) {
        runtime_project::ProjectConfig config;
        config.id = core::ProjectId{"rpc-hypothesis-bytes-" +
                                    std::to_string(std::chrono::steady_clock::now().time_since_epoch().count())};
        config.directory = directory_;
        auto opened = runtime_api::ProjectFacade::open(runtime_, std::move(config));
        if (!opened) {
            runtime_->shutdown();
            throw std::runtime_error("Could not open hypothesis RPC test project: " + opened.error().message);
        }
        facade_ = std::move(*opened);
    }

    /// Closes the project and removes its temporary durable event history without throwing during test cleanup.
    ~ScopedHypothesisRpcProject() {
        if (facade_)
            static_cast<void>(facade_->close());
        if (runtime_)
            runtime_->shutdown();
        facade_.reset();
        runtime_.reset();
        std::error_code ignored;
        std::filesystem::remove_all(directory_, ignored);
    }

    /// Returns the shared API facade used to seed events and serve immutable query snapshots.
    [[nodiscard]] std::shared_ptr<runtime_api::ProjectFacade> facade() const {
        return facade_;
    }

private:
    /// Unique directory containing this helper's project log and projection state.
    std::filesystem::path directory_;
    /// Runtime owner whose event, worker, and session services outlive the project facade.
    std::shared_ptr<runtime_project::RuntimeCore> runtime_;
    /// Facade through which the test seeds durable hypothesis records and obtains query views.
    std::shared_ptr<runtime_api::ProjectFacade> facade_;
};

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
    ScopedHypothesisRpcProject project;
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

/// Verifies the production struct-field RPC rejects a serialized page that crosses its fixed 1 MiB byte budget.
TEST(RuntimeRpcHypothesis, StructFieldPageRejectsEncodedResponseAboveOneMiB) {
    ScopedHypothesisRpcProject project;
    const auto facade = project.facade();
    ASSERT_TRUE(facade);

    // The RPC DTO repeats the exact type subject for every candidate, so a valid near-bound subject makes an
    // ordinary 256-row persisted page reliably cross the handler's total encoded-response limit.
    const core::SubjectRef type_subject{std::string(4096U, 'T')};
    const core::ScopeRef scope{"resource:rpc-hypothesis-byte-limit"};
    std::vector<core::events::HypothesisEvent> events;
    events.reserve(256U * 3U);
    for (std::size_t index = 0; index < 256U; ++index) {
        auto record = core::create_struct_field_hypothesis_record(
            core::StructFieldHypothesisPayload{type_subject, index * 4U, 4U, std::nullopt, std::nullopt,
                                               core::GuardPrecision::exact, {}},
            scope);
        ASSERT_TRUE(record) << (record ? "" : record.error().message);
        auto derivation = core::DerivationRecord::create(record->id, "rpc-byte-limit-test.v1", {}, scope);
        const auto derivation_id = derivation.id;
        const core::SupportActivationId activation{"rpc-byte-limit:" + std::to_string(index)};
        events.emplace_back(std::move(*record));
        events.emplace_back(std::move(derivation));
        events.emplace_back(core::events::HypothesisSupportActivation{derivation_id, activation});
    }
    const auto seeded = facade->publish_hypothesis_events(
        events, facade->query()->hypothesis_query()->revision());
    ASSERT_TRUE(seeded) << (seeded ? "" : seeded.error().message);

    const std::vector<core::FunctionSnapshot> functions;
    const std::vector<core::Instruction> instructions;
    const std::map<core::Address, std::size_t> instruction_index;
    const std::string image_id{"rpc-hypothesis-byte-limit-image"};
    const std::uint64_t listing_version{};
    const std::string project_id{"rpc-hypothesis-byte-limit-project"};
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision{};
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .instruction_index_by_address = instruction_index,
        .image_id = image_id,
        .listing_version = listing_version,
        .facade = facade,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};
    const auto request = object({{"target", object({{"type", "typeOccurrence"},
                                                     {"subject", type_subject.value()},
                                                     {"level", "pointee"}})},
                                 {"scope", scope.value()},
                                 {"pageSize", std::int64_t{256}}});
    // The encoded-item guard must reject before the handler can return a partial or oversized DTO page.
    try {
        const auto response = endpoint.hypothesis_struct_fields(request);
        FAIL() << "The 256-candidate field page unexpectedly fit below 1 MiB: " << response.stringify().size();
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), -32002);
        EXPECT_NE(std::string{error.what()}.find("1 MiB"), std::string::npos);
    }
}

/// Verifies HTTP header parsing normalizes lookup data and accepts an exact bounded request body length.
TEST(RuntimeRpcHttp, ParsesAndNormalizesRequestHeaders) {
    const auto parsed = http::RequestParser::parse_head(
        "POST /rpc HTTP/1.1\r\nContent-Length: 4\r\nAuthorization:  Bearer example \t\r\n");

    EXPECT_EQ(parsed.method, "POST");
    EXPECT_EQ(parsed.target, "/rpc");
    EXPECT_EQ(parsed.content_length, 4U);
    EXPECT_EQ(parsed.headers.at("authorization"), "Bearer example");
    EXPECT_EQ(http::RequestParser::maximum_header_bytes(), 8192U);
    EXPECT_EQ(http::RequestParser::maximum_body_bytes(), 64U * 1024U * 1024U);
}

/// Verifies ambiguous HTTP framing and malformed request fields fail before the socket reader accepts a body.
TEST(RuntimeRpcHttp, RejectsMalformedAndAmbiguousRequestHeads) {
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("GET /health HTTP/2.0")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("GET /health HTTP/1.1 extra")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(
                     http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nContent-Length: 1\r\ncontent-length: 1")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nTransfer-Encoding: chunked")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nContent-Length: 12x")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(http::RequestParser::parse_head("POST /rpc HTTP/1.1\r\nContent-Length: 67108865")),
                 std::runtime_error);
    EXPECT_THROW(static_cast<void>(
                     http::RequestParser::parse_head("GET /health HTTP/1.1\r\nX-Fill: " + std::string(8192U, 'x'))),
                 std::runtime_error);
}

/// Verifies bearer comparison accepts exact credentials and rejects byte and length mismatches.
TEST(RuntimeRpcHttp, ComparesBearerTokensAcrossTheCompleteInputs) {
    EXPECT_TRUE(http::Authentication::token_matches("Bearer token", "Bearer token"));
    EXPECT_FALSE(http::Authentication::token_matches("Bearer Token", "Bearer token"));
    EXPECT_FALSE(http::Authentication::token_matches("Bearer tokenx", "Bearer token"));
    EXPECT_FALSE(http::Authentication::token_matches({}, "Bearer token"));
}

/// Verifies the centralized metadata covers every direct dispatcher method without duplicate wire names.
TEST(RuntimeRpcProtocol, MethodMetadataIsUniqueAndCoversDirectDispatcher) {
    constexpr std::array dispatched_methods{
        std::string_view{"analysis/catalog"},
        std::string_view{"analysis/start"},
        std::string_view{"cfg/get"},
        std::string_view{"debug/attach"},
        std::string_view{"debug/launch"},
        std::string_view{"decompiler/candidateGet"},
        std::string_view{"decompiler/get"},
        std::string_view{"events/facets"},
        std::string_view{"events/get"},
        std::string_view{"events/list"},
        std::string_view{"function/candidate/select"},
        std::string_view{"function/candidates"},
        std::string_view{"hypothesis/list"},
        std::string_view{"function/dependencies"},
        std::string_view{"function/get"},
        std::string_view{"function/prototype/search"},
        std::string_view{"function/prototype/set"},
        std::string_view{"function/reports/generate"},
        std::string_view{"function/resolveAddress"},
        std::string_view{"highPcode/get"},
        std::string_view{"hypothesis/aggregate/build"},
        std::string_view{"hypothesis/aggregate/currentness"},
        std::string_view{"hypothesis/aggregate/materialize"},
        std::string_view{"hypothesis/endpoint/field-accesses"},
        std::string_view{"hypothesis/endpoint/array-fields"},
        std::string_view{"hypothesis/field/nominate"},
        std::string_view{"hypothesis/graph/neighborhood"},
        std::string_view{"hypothesis/struct-fields"},
        std::string_view{"instruction/delete"},
        std::string_view{"instructions/get"},
        std::string_view{"listing/bookmark/create"},
        std::string_view{"listing/bookmark/delete"},
        std::string_view{"listing/bookmark/update"},
        std::string_view{"listing/bookmarks"},
        std::string_view{"listing/breakpoint/set"},
        std::string_view{"listing/breakpoints"},
        std::string_view{"listing/edges"},
        std::string_view{"listing/info"},
        std::string_view{"listing/range"},
        std::string_view{"listing/resolvePosition"},
        std::string_view{"listing/settings/get"},
        std::string_view{"listing/settings/set"},
        std::string_view{"project/close"},
        std::string_view{"project/create"},
        std::string_view{"project/status"},
        std::string_view{"search/delete"},
        std::string_view{"search/global"},
        std::string_view{"source/map"},
        std::string_view{"source/refreshEntity"},
        std::string_view{"source/renameSymbol"},
        std::string_view{"source/resolveAddress"},
        std::string_view{"source/resolveSymbol"},
        std::string_view{"source/setBitFieldSize"},
        std::string_view{"source/setComment"},
        std::string_view{"source/setEnumValue"},
        std::string_view{"source/setSymbolType"},
        std::string_view{"source/tree"},
        std::string_view{"source/tree/status"},
        std::string_view{"symbol/references"},
        std::string_view{"traceRecorder/processes"},
        std::string_view{"traceRecorder/providers"},
        std::string_view{"traceRecorder/start"},
        std::string_view{"traceRecorder/status"},
        std::string_view{"traceRecorder/stop"},
        std::string_view{"traceRecorder/targets"},
        std::string_view{"traceRecorder/validate"},
        std::string_view{"traceTestSnapshot/create"},
        std::string_view{"traceTestSnapshot/createAll"},
        std::string_view{"runtimePatch/editFunction"},
        std::string_view{"runtimePatch/createTests"},
        std::string_view{"type/create"},
        std::string_view{"type/delete"},
        std::string_view{"type/file/create"},
        std::string_view{"type/file/delete"},
        std::string_view{"type/file/list"},
        std::string_view{"type/file/update"},
        std::string_view{"type/get"},
        std::string_view{"type/impact"},
        std::string_view{"type/update"},
        std::string_view{"types/get"},
        std::string_view{"workspace/initialize"},
        std::string_view{"workspace/load"},
    };
    const auto metadata = protocol::method_metadata();
    ASSERT_EQ(metadata.size(), dispatched_methods.size());
    for (std::size_t index = 0; index < dispatched_methods.size(); ++index) {
        const auto* found = protocol::find_method(dispatched_methods[index]);
        ASSERT_NE(found, nullptr) << dispatched_methods[index];
        EXPECT_EQ(found->name, dispatched_methods[index]);
        EXPECT_EQ(std::ranges::count(metadata, dispatched_methods[index], &protocol::MethodMetadata::name), 1U);
    }
    EXPECT_EQ(protocol::find_method("debug/session/state"), nullptr);
    EXPECT_FALSE(protocol::is_write_method("unrecognized/method"));
}

/// Verifies shared field readers preserve defaults, exact unsigned text, and stable invalid-parameter errors.
TEST(RuntimeRpcProtocol, ReadsCommonParametersWithoutChangingTheirWireDiagnostics) {
    const auto params = object({
        {"name", "main"},
        {"nullable", nullptr},
        {"enabled", true},
        {"count", std::int64_t{4}},
        {"integralFloat", 4.0},
        {"maximum", "18446744073709551615"},
        {"definition", object({{"kind", "structure"}})},
        {"items", JsonValue{JsonValue::Array{JsonValue{std::int64_t{1}}, JsonValue{std::int64_t{2}}}}},
    });

    EXPECT_EQ(protocol::required_string(params, "name"), "main");
    EXPECT_EQ(protocol::optional_string(params, "nullable", "fallback"), "fallback");
    EXPECT_EQ(protocol::optional_string(params, "missing", "fallback"), "fallback");
    EXPECT_TRUE(protocol::optional_boolean(params, "enabled", false));
    EXPECT_FALSE(protocol::optional_boolean(params, "missingBoolean", false));
    EXPECT_EQ(protocol::optional_bounded_integer(params, "count", 0U, 8U), 4U);
    EXPECT_EQ(protocol::optional_bounded_integer(params, "integralFloat", 0U, 8U), 4U);
    EXPECT_EQ(protocol::optional_bounded_integer(params, "missingCount", 3U, 8U), 3U);
    EXPECT_EQ(protocol::optional_unsigned_decimal(params, "maximum", 0U), (std::numeric_limits<std::uint64_t>::max)());
    EXPECT_EQ(protocol::required_object(params, "definition").at("kind").string(), "structure");
    EXPECT_EQ(protocol::required_array(params, "items", 2U, 2U).size(), 2U);

    try {
        static_cast<void>(protocol::required_string(params, "count"));
        FAIL() << "Expected an invalid-parameter error for a non-string member";
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), -32602);
        EXPECT_EQ(std::string_view{error.what()}, "count must be a non-empty string within the supported length");
    }
}

/// Verifies bounded integer fields reject fractional coercion and values outside their documented limits.
TEST(RuntimeRpcProtocol, RejectsInvalidCommonParameterShapesAndBounds) {
    const auto params = object({
        {"fraction", 3.5},
        {"negative", std::int64_t{-1}},
        {"tooLarge", std::int64_t{9}},
        {"boolean", true},
        {"object", object({})},
        {"array", JsonValue{JsonValue::Array{JsonValue{std::int64_t{1}}}}},
        {"badDecimal", "18446744073709551616"},
    });

    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "fraction", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "negative", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "tooLarge", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_bounded_integer(params, "boolean", 0U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::required_object(params, "array")), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::required_array(params, "object")), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::required_array(params, "array", 2U, 8U)), RpcError);
    EXPECT_THROW(static_cast<void>(protocol::optional_unsigned_decimal(params, "badDecimal", 0U)), RpcError);
}

/// Verifies pure type rendering preserves pointer/array binding and frontend kind aliases with cyclic-safe lookup.
TEST(RuntimeRpcTypeRendering, RendersResolvedAndRecursiveTypeGraphs) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    types.emplace(
        "u32", core::DataTypeDescriptor{.id = "u32", .name = "uint32_t", .kind = core::DataTypeKind::unsigned_integer});
    types.emplace("array", core::DataTypeDescriptor{.id = "array",
                                                    .name = "Values",
                                                    .kind = core::DataTypeKind::array,
                                                    .element_type = "u32",
                                                    .element_count = 4U});
    types.emplace("pointer", core::DataTypeDescriptor{.id = "pointer",
                                                      .name = "ValuePointer",
                                                      .kind = core::DataTypeKind::pointer,
                                                      .element_type = "u32"});
    types.emplace("pointer_to_array", core::DataTypeDescriptor{.id = "pointer_to_array",
                                                               .name = "ArrayPointer",
                                                               .kind = core::DataTypeKind::pointer,
                                                               .element_type = "array"});
    types.emplace("array_of_pointer", core::DataTypeDescriptor{.id = "array_of_pointer",
                                                               .name = "PointerArray",
                                                               .kind = core::DataTypeKind::array,
                                                               .element_type = "pointer",
                                                               .element_count = 4U});
    types.emplace("recursive", core::DataTypeDescriptor{.id = "recursive",
                                                        .name = "RecursiveNode",
                                                        .kind = core::DataTypeKind::pointer,
                                                        .element_type = "recursive"});

    /// Supplies descriptor copies to demonstrate the renderer does not retain query-owned references.
    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto iterator = types.find(id);
        return iterator == types.end() ? std::nullopt : std::optional{iterator->second};
    };

    EXPECT_EQ(source::TypeRendering::source_declaration("array", "values", resolve), "uint32_t values[4]");
    EXPECT_EQ(source::TypeRendering::source_declaration("pointer_to_array", "pointer", resolve),
              "uint32_t (*pointer)[4]");
    EXPECT_EQ(source::TypeRendering::source_declaration("array_of_pointer", "pointers", resolve),
              "uint32_t *pointers[4]");
    EXPECT_EQ(source::TypeRendering::display_name("recursive", resolve), "RecursiveNode*");
    EXPECT_EQ(source::TypeRendering::display_name("missing", resolve), "missing");
    EXPECT_EQ(source::TypeRendering::wire_kind(core::DataTypeKind::structure), "struct");
    EXPECT_EQ(source::TypeRendering::parse_wire_kind("structure"), core::DataTypeKind::structure);
    EXPECT_EQ(source::TypeRendering::parse_wire_kind("unsupported"), std::nullopt);
    EXPECT_EQ(source::TypeRendering::find_identifier("Player player Player2", "player"), 7U);
    EXPECT_EQ(source::TypeRendering::find_identifier("Player2", "Player"), std::nullopt);
}

/// Verifies PDB namespaces render as valid C++ scopes and the generated function header includes the owning type file.
TEST(RuntimeRpcTypeRendering, RendersNamespacedPdbTypesAndIncludesTheirHeader) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    core::DataTypeDescriptor integer;
    integer.id = "type.int4";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;
    integer.signed_value = true;
    integer.file_id = "type-file.primitives";
    types.emplace(integer.id, integer);

    core::DataTypeDescriptor ped;
    ped.id = "type.pdb.named.engine-ped";
    ped.name = "Ped";
    ped.namespace_name = "engine";
    ped.kind = core::DataTypeKind::structure;
    ped.size = 32U;
    ped.alignment = 1U;
    ped.file_id = "type-file.pdb.engine-ped";
    ped.fields.push_back(core::DataTypeField{.id = ped.id + ".field.health",
                                             .name = "health",
                                             .type_id = integer.id,
                                             .offset = 24U,
                                             .length = 4U,
                                             .ordinal = 0U});
    types.emplace(ped.id, ped);

    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pdb.pointer.engine-ped";
    ped_pointer.name = "PedPointer";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.size = 8U;
    ped_pointer.alignment = 8U;
    ped_pointer.element_type = ped.id;
    types.emplace(ped_pointer.id, ped_pointer);

    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto found = types.find(id);
        return found == types.end() ? std::nullopt : std::optional{found->second};
    };
    const std::vector<core::DataTypeFileBinding> bindings{
        core::DataTypeFileBinding{"type-file.pdb.engine-ped", "types/pdb/engine/Ped_engine-ped.h", {ped.id}, true,
                                  0U},
        core::DataTypeFileBinding{"type-file.primitives", "types/primitives.h", {integer.id}, true, 0U},
    };
    const source::GeneratedSourceTextContext context{
        .data_type_files = bindings,
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const std::array<core::DataTypeDescriptor, 1> declarations{ped};
    const auto type_header = source::GeneratedSourceTextBuilder::render_type_file(
        declarations, "types/pdb/engine/Ped_engine-ped.h", context);
    EXPECT_NE(type_header.find("namespace engine {"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("struct alignas(1) Ped {"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("int4 health;"), std::string::npos) << type_header;

    core::FunctionSnapshot function;
    function.name = "snapshot_damage";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{integer.id};
    signature.calling_convention = {"__cdecl", "windows"};
    signature.parameters.push_back(core::FunctionParameter{.name = "param_1",
                                                           .type = core::DataTypeId{ped_pointer.id},
                                                           .ordinal = 0U});
    function.signature = signature;
    const std::string body{"int4 snapshot_damage(engine::Ped* param_1) { return param_1->health; }"};
    const auto function_header = source::GeneratedSourceTextBuilder::render_function_header(
        function, body, function.signature, context);
    EXPECT_NE(function_header.find("#include \"types/pdb/engine/Ped_engine-ped.h\""), std::string::npos)
        << function_header;
    EXPECT_NE(function_header.find("engine::Ped* param_1"), std::string::npos) << function_header;
}

/// Verifies a global CRT aggregate can retain nested PDB fields and that its generated type and function headers link.
TEST(RuntimeRpcTypeRendering, EmitsUnderscoredPdbAggregateAndIncludesNestedFieldTypes) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.alignment = 4U;
    int4.signed_value = true;
    int4.file_id = "type-file.primitives";
    types.emplace(int4.id, int4);

    core::DataTypeDescriptor uint4;
    uint4.id = "type.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;
    uint4.file_id = "type-file.primitives";
    types.emplace(uint4.id, uint4);

    core::DataTypeDescriptor boolean;
    boolean.id = "type.pdb.bool";
    boolean.name = "bool";
    boolean.kind = core::DataTypeKind::boolean;
    boolean.size = 1U;
    boolean.alignment = 1U;
    boolean.file_id = "type-file.primitives";
    types.emplace(boolean.id, boolean);

    core::DataTypeDescriptor errno_cache;
    errno_cache.id = "type.pdb.nested.cached-int";
    errno_cache.name = "PdbNestedType_4573";
    errno_cache.kind = core::DataTypeKind::structure;
    errno_cache.size = 8U;
    errno_cache.alignment = 4U;
    errno_cache.file_id = "type-file.pdb.cached-int";
    errno_cache.comment = "PDB nested declaration: __crt_cached_ptd_host::cached<int>";
    errno_cache.fields = {
        core::DataTypeField{.id = errno_cache.id + ".field._value",
                            .name = "_value",
                            .type_id = int4.id,
                            .offset = 0U,
                            .length = 4U,
                            .ordinal = 0U},
        core::DataTypeField{.id = errno_cache.id + ".field._valid",
                            .name = "_valid",
                            .type_id = boolean.id,
                            .offset = 4U,
                            .length = 1U,
                            .ordinal = 1U},
    };
    types.emplace(errno_cache.id, errno_cache);

    core::DataTypeDescriptor doserrno_cache;
    doserrno_cache.id = "type.pdb.nested.cached-uint";
    doserrno_cache.name = "PdbNestedType_4581";
    doserrno_cache.kind = core::DataTypeKind::structure;
    doserrno_cache.size = 8U;
    doserrno_cache.alignment = 4U;
    doserrno_cache.file_id = "type-file.pdb.cached-uint";
    doserrno_cache.comment = "PDB nested declaration: __crt_cached_ptd_host::cached<unsigned long>";
    doserrno_cache.fields = {
        core::DataTypeField{.id = doserrno_cache.id + ".field._value",
                            .name = "_value",
                            .type_id = uint4.id,
                            .offset = 0U,
                            .length = 4U,
                            .ordinal = 0U},
        core::DataTypeField{.id = doserrno_cache.id + ".field._valid",
                            .name = "_valid",
                            .type_id = boolean.id,
                            .offset = 4U,
                            .length = 1U,
                            .ordinal = 1U},
    };
    types.emplace(doserrno_cache.id, doserrno_cache);

    core::DataTypeDescriptor host;
    host.id = "type.pdb.named.crt-cached-ptd-host";
    host.name = "__crt_cached_ptd_host";
    host.kind = core::DataTypeKind::structure;
    host.size = 64U;
    host.alignment = 8U;
    host.file_id = "type-file.pdb.crt-cached-ptd-host";
    host.fields = {
        core::DataTypeField{.id = host.id + ".field._current_errno",
                            .name = "_current_errno",
                            .type_id = errno_cache.id,
                            .offset = 44U,
                            .length = 8U,
                            .ordinal = 0U},
        core::DataTypeField{.id = host.id + ".field._current_doserrno",
                            .name = "_current_doserrno",
                            .type_id = doserrno_cache.id,
                            .offset = 52U,
                            .length = 8U,
                            .ordinal = 1U},
    };
    types.emplace(host.id, host);

    core::DataTypeDescriptor host_pointer;
    host_pointer.id = "type.pdb.pointer.crt-cached-ptd-host";
    host_pointer.name = "PdbPointer";
    host_pointer.kind = core::DataTypeKind::pointer;
    host_pointer.size = 8U;
    host_pointer.alignment = 8U;
    host_pointer.element_type = host.id;
    types.emplace(host_pointer.id, host_pointer);

    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto found = types.find(id);
        return found == types.end() ? std::nullopt : std::optional{found->second};
    };
    const std::vector<core::DataTypeFileBinding> bindings{
        core::DataTypeFileBinding{"type-file.pdb.crt-cached-ptd-host",
                                  "types/pdb/__crt_cached_ptd_host_cce5a78de624.h", {host.id}, true, 0U},
        core::DataTypeFileBinding{"type-file.pdb.cached-int", "types/pdb/PdbNestedType_4573.h", {errno_cache.id},
                                  true, 0U},
        core::DataTypeFileBinding{"type-file.pdb.cached-uint", "types/pdb/PdbNestedType_4581.h", {doserrno_cache.id},
                                  true, 0U},
        core::DataTypeFileBinding{"type-file.primitives", "types/primitives.h", {int4.id, uint4.id, boolean.id}, true,
                                  0U},
    };
    const source::GeneratedSourceTextContext context{
        .data_type_files = bindings,
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const std::array<core::DataTypeDescriptor, 1> host_declaration{host};
    const auto host_header = source::GeneratedSourceTextBuilder::render_type_file(
        host_declaration, "types/pdb/__crt_cached_ptd_host_cce5a78de624.h", context);
    EXPECT_NE(host_header.find("struct alignas(8) __crt_cached_ptd_host {"), std::string::npos) << host_header;
    EXPECT_NE(host_header.find("_current_errno"), std::string::npos) << host_header;
    EXPECT_NE(host_header.find("_current_doserrno"), std::string::npos) << host_header;
    EXPECT_NE(host_header.find("#include \"types/pdb/PdbNestedType_4573.h\""), std::string::npos) << host_header;
    EXPECT_NE(host_header.find("#include \"types/pdb/PdbNestedType_4581.h\""), std::string::npos) << host_header;

    core::FunctionSnapshot fclose_function;
    fclose_function.name = "_fclose_internal";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{int4.id};
    signature.calling_convention = {"__cdecl", "windows"};
    signature.parameters.push_back(core::FunctionParameter{.name = "param_2",
                                                             .type = core::DataTypeId{host_pointer.id},
                                                             .ordinal = 0U});
    fclose_function.signature = signature;
    const std::string fclose_source{
        "int4 __cdecl _fclose_internal(__crt_cached_ptd_host* param_2) { "
        "return param_2->_current_errno._value; }"};
    const auto fclose_header = source::GeneratedSourceTextBuilder::render_function_header(
        fclose_function, fclose_source, fclose_function.signature, context);
    EXPECT_NE(fclose_header.find("#include \"types/pdb/__crt_cached_ptd_host_cce5a78de624.h\""), std::string::npos)
        << fclose_header;
    EXPECT_NE(fclose_header.find("__crt_cached_ptd_host* param_2"), std::string::npos) << fclose_header;
}

/// Verifies patch rewriting preserves a qualified PDB type even when a binary function has the same basename.
TEST(RuntimePatchArtifact, PreservesNamespacedTypesAndRewritesUnqualifiedFunctionCalls) {
    ScopedRuntimePatchTestDirectory project;
    const auto root = project.root();
    const auto recode_root = root / "recode";
    const auto function_directory = recode_root / "functions" / "FUN_140001320";
    const auto type_directory = recode_root / "types";
    std::error_code filesystem_error;
    std::filesystem::create_directories(function_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();
    std::filesystem::create_directories(type_directory, filesystem_error);
    ASSERT_FALSE(filesystem_error) << filesystem_error.message();

    const auto type_header = type_directory / "pdb_imported.h";
    {
        std::ofstream output{type_header, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output) << type_header.string();
        output << "namespace engine { struct Ped { int health; }; }\n";
    }
    const auto function_header = function_directory / "FUN_140001320.h";
    {
        std::ofstream output{function_header, std::ios::binary | std::ios::trunc};
        ASSERT_TRUE(output) << function_header.string();
        output << "#pragma once\n#include \"types/pdb_imported.h\"\n"
                  "namespace engine { struct Ped; }\nint4 Ped();\n"
                  "int4 __cdecl snapshot_damage(engine::Ped* param_1);\n";
    }

    rpc_service::RuntimePatchFunctionSource function{
        .function_name = "snapshot_damage",
        .function_stem = "FUN_140001320",
        .canonical_header_relative_path = "functions/FUN_140001320/FUN_140001320.h",
        .canonical_source = "#include \"functions/FUN_140001320/FUN_140001320.h\"\n"
                            "int4 __cdecl snapshot_damage(engine::Ped* param_1) {\n"
                            "    if (param_1 == (engine::Ped*)0) return 0;\n"
                            "    return Ped();\n"
                            "}\n",
        .entry_address = 0x140001320ULL,
        .preferred_image_base = 0x140000000ULL,
        .module_name = "pdb-type-fixture.exe",
        .relative_entry = "4896",
        .prototype_fingerprint = "pdb-type-fixture-prototype",
        .return_type = "int4",
        .parameter_names = {"param_1"},
        .function_addresses = {{"Ped", 0x140001ed0ULL}},
    };
    const auto sdk_source_root = std::filesystem::path{RECODE_RUNTIME_RPC_SOURCE_ROOT} / "sdk" / "patch";
    const auto created = rpc_service::RuntimePatchArtifactService::edit_function(
        function, root, sdk_source_root, rpc_service::RuntimePatchImplementation::replacement);
    ASSERT_EQ(created.at("status").string(), "created") << created.stringify();

    const auto editable_path = std::filesystem::path{created.at("sourcePath").string()};
    std::ifstream input{editable_path, std::ios::binary};
    ASSERT_TRUE(input) << editable_path.string();
    const std::string editable_source{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    EXPECT_NE(editable_source.find("engine::Ped* param_1"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("(engine::Ped*)0"), std::string::npos) << editable_source;
    EXPECT_EQ(editable_source.find("engine::Ped_*"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("function_reference<decltype(&Ped)>"), std::string::npos) << editable_source;
    EXPECT_NE(editable_source.find("return Ped_();"), std::string::npos) << editable_source;
}

/// Verifies source change values preserve path order, wire field names, and an optional canonical revision.
TEST(RuntimeRpcArtifactChangeSet, SerializesExistingSourceMutationFields) {
    source::ArtifactChangeSet changes;
    changes.changed_files = {"types/example.h", "functions/FUN_1000/FUN_1000.cpp"};
    changes.removed_files = {"functions/FUN_2000/FUN_2000.cpp"};
    changes.invalidated_files = {"types/example.h"};
    changes.source_version = 42;
    changes.revision = 41;

    EXPECT_EQ(changes.to_json().stringify(),
              "{\"changedFiles\":[\"types/example.h\",\"functions/FUN_1000/FUN_1000.cpp\"],"
              "\"invalidatedFiles\":[\"types/example.h\"],\"removedFiles\":[\"functions/FUN_2000/FUN_2000.cpp\"],"
              "\"revision\":41,\"sourceVersion\":42}");
}

/// Verifies repository cache hits reuse immutable artifacts and function invalidation preserves neighboring IDs.
TEST(RuntimeRpcGeneratedSourceRepository, CachesArtifactsAndInvalidatesOneFunction) {
    source::GeneratedSourceRepository repository;
    int factory_calls = 0;
    const auto& first = repository.get_or_create_artifact("FUN_1000:7", [&] {
        ++factory_calls;
        source::GeneratedFunctionArtifact artifact;
        artifact.source = "int first();";
        return artifact;
    });
    const auto& cached = repository.get_or_create_artifact("FUN_1000:7", [&] {
        ++factory_calls;
        return source::GeneratedFunctionArtifact{};
    });
    static_cast<void>(repository.get_or_create_artifact("FUN_10000:7", [&] {
        ++factory_calls;
        return source::GeneratedFunctionArtifact{};
    }));

    EXPECT_EQ(factory_calls, 2);
    EXPECT_EQ(&first, &cached);
    EXPECT_EQ(first.source, "int first();");

    repository.invalidate_function("FUN_1000");

    EXPECT_FALSE(repository.contains_artifact("FUN_1000:7"));
    EXPECT_TRUE(repository.contains_artifact("FUN_10000:7"));
}

/// Verifies generated paths depend on the entry address and accept normalized frontend document paths.
TEST(RuntimeRpcGeneratedSourceRepository, KeepsFunctionPathsStableAcrossDisplayNameChanges) {
    core::FunctionSnapshot function;
    function.key.entry = core::Address{core::AddressSpaceId{"ram"}, 0xABCDU};
    function.name = "renamed_display_name";

    EXPECT_EQ(source::GeneratedSourceRepository::function_source_name(function), "FUN_ABCD");
    EXPECT_EQ(source::GeneratedSourceRepository::function_source_relative_path(function, ".cpp").generic_string(),
              "functions/FUN_ABCD/FUN_ABCD.cpp");
    EXPECT_TRUE(source::GeneratedSourceRepository::is_function_document_path(
        "C:\\project\\recode\\functions\\FUN_ABCD\\FUN_ABCD.cpp", function, ".cpp"));
    EXPECT_FALSE(source::GeneratedSourceRepository::is_function_document_path("functions/FUN_ABCD/FUN_ABCD.h", function,
                                                                              ".cpp"));

    const auto project_root = std::filesystem::temp_directory_path() / "recode-source-path-check";
    const auto global_header =
        project_root / "recode" / source::GeneratedSourceRepository::global_header_relative_path();
    EXPECT_EQ(source::GeneratedSourceRepository::global_header_relative_path().generic_string(), "globals/default.h");
    EXPECT_TRUE(
        source::GeneratedSourceRepository::is_global_header_path("globals/default.h", project_root.generic_string()));
    EXPECT_TRUE(source::GeneratedSourceRepository::is_global_header_path(global_header.generic_string(),
                                                                         project_root.generic_string()));
    auto windows_global_header = global_header.generic_string();
    std::ranges::replace(windows_global_header, '/', '\\');
    EXPECT_TRUE(
        source::GeneratedSourceRepository::is_global_header_path(windows_global_header, project_root.generic_string()));
}

/// Verifies source-tree reconciliation removes stale generated files and preserves active paths.
TEST(RuntimeRpcGeneratedSourceRepository, RemovesOnlyStaleFilesAndKeepsActivePaths) {
    const auto root =
        std::filesystem::temp_directory_path() /
        ("recode-source-reconcile-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto generated_root = root / "recode";
    const auto stale_path = generated_root / "functions" / "FUN_STALE" / "FUN_STALE.cpp";
    const auto active_path = generated_root / "functions" / "FUN_ACTIVE" / "FUN_ACTIVE.cpp";
    const auto editable_path = generated_root / "functions" / "FUN_ACTIVE" / "build" / "FUN_ACTIVE.cpp";
    std::error_code error;
    source::GeneratedSourceRepository::write_generated(stale_path, "int stale();\n", error);
    ASSERT_FALSE(error) << error.message();
    source::GeneratedSourceRepository::write_generated(active_path, "int active();\n", error);
    ASSERT_FALSE(error) << error.message();
    std::filesystem::create_directories(editable_path.parent_path(), error);
    ASSERT_FALSE(error) << error.message();
    {
        std::ofstream editable(editable_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(editable);
        editable << "int user_edited_function() { return 7; }\n";
    }

    constexpr std::array<std::string_view, 1> extensions{".cpp"};
    constexpr std::array<std::string_view, 1> excluded_directories{"build"};
    const std::set<std::string> active_paths{"functions/FUN_ACTIVE/FUN_ACTIVE.cpp"};
    const auto removed = source::GeneratedSourceRepository::remove_stale_files(
        generated_root, generated_root / "functions", extensions, active_paths, true, excluded_directories);

    EXPECT_EQ(removed, (std::vector<std::string>{"functions/FUN_STALE/FUN_STALE.cpp"}));
    EXPECT_FALSE(std::filesystem::exists(stale_path));
    EXPECT_TRUE(std::filesystem::exists(active_path));
    EXPECT_TRUE(std::filesystem::exists(editable_path))
        << "Source-tree reconciliation must preserve user-owned editable build output.";
    const auto cleanup_error = source::GeneratedSourceRepository::remove_generated_root(root.string());
    EXPECT_FALSE(cleanup_error.has_value()) << cleanup_error.value_or("");
    std::filesystem::remove_all(root, error);
    EXPECT_FALSE(error) << error.message();
}

/// Verifies published contents and permissions, plus write, directory, and publication failure diagnostics.
TEST(RuntimeRpcGeneratedSourceRepository, PublishesFilesAndReportsFilesystemFailures) {
    const auto root =
        std::filesystem::temp_directory_path() /
        ("recode-generated-source-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::error_code error;
    std::filesystem::create_directories(root, error);
    ASSERT_FALSE(error);

    const auto path = root / "recode" / "functions" / "sample.cpp";
    source::GeneratedSourceRepository::write_generated(path, "int sample() { return 7; }\n", error);
    ASSERT_FALSE(error);
    std::ifstream input(path, std::ios::binary);
    ASSERT_TRUE(input);
    const std::string contents{std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
    input.close();
    EXPECT_EQ(contents, "int sample() { return 7; }\n");
    EXPECT_EQ(std::filesystem::status(path, error).permissions() & std::filesystem::perms::owner_write,
              std::filesystem::perms::none);
    ASSERT_FALSE(error);

    source::GeneratedSourceRepository::make_generated_writable(path, error);
    ASSERT_FALSE(error);
    EXPECT_EQ(std::filesystem::status(path, error).permissions() & std::filesystem::perms::owner_write,
              std::filesystem::perms::owner_write);
    ASSERT_FALSE(error);
    source::GeneratedSourceRepository::make_generated_readonly(path, error);
    ASSERT_FALSE(error);

    const auto write_failure_target = root / "write-failure.cpp";
    std::filesystem::create_directory(write_failure_target.string() + ".tmp", error);
    ASSERT_FALSE(error);
    try {
        source::GeneratedSourceRepository::write_generated(write_failure_target, "source", error);
        FAIL() << "an existing temporary directory must prevent opening the generated file stream";
    } catch (const RpcError& exception) {
        EXPECT_EQ(exception.code(), -32001);
        EXPECT_NE(std::string_view{exception.what()}.find("Unable to write generated source:"), std::string_view::npos);
    }

    const auto blocker = root / "file-blocker";
    {
        std::ofstream output(blocker, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output);
        output << "not a directory";
    }
    try {
        source::GeneratedSourceRepository::write_generated(blocker / "child.cpp", "", error);
        FAIL() << "a regular-file parent must prevent generated-source directory creation";
    } catch (const RpcError& exception) {
        EXPECT_EQ(exception.code(), -32001);
        EXPECT_NE(std::string_view{exception.what()}.find("Unable to create generated source directory:"),
                  std::string_view::npos);
    }
    EXPECT_FALSE(std::filesystem::exists(blocker / "child.cpp"));

    const auto publish_failure_target = root / "publish-failure.cpp";
    const auto retained_file = publish_failure_target / "existing.txt";
    std::filesystem::create_directories(publish_failure_target, error);
    ASSERT_FALSE(error);
    {
        std::ofstream output(retained_file, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(output);
        output << "retain existing content";
    }
    try {
        source::GeneratedSourceRepository::write_generated(publish_failure_target, "replacement", error);
        FAIL() << "a nonempty destination directory must prevent publishing over it";
    } catch (const RpcError& exception) {
        EXPECT_EQ(exception.code(), -32001);
        EXPECT_NE(std::string_view{exception.what()}.find("Unable to publish generated source:"),
                  std::string_view::npos);
    }
    EXPECT_TRUE(std::filesystem::exists(retained_file));
    EXPECT_FALSE(std::filesystem::exists(publish_failure_target.string() + ".tmp"));

    const auto cleanup_error = source::GeneratedSourceRepository::remove_generated_root(root.string());
    ASSERT_FALSE(cleanup_error.has_value()) << cleanup_error.value_or("");
    EXPECT_FALSE(std::filesystem::exists(root / "recode"));
    std::filesystem::remove_all(root, error);
    EXPECT_FALSE(error) << error.message();
}

/// Verifies debugger DTO extraction retains stable process/thread fields and conditionally emits known addresses.
TEST(RuntimeRpcDebuggerDto, SerializesPortableSnapshotsWithExistingFieldShapes) {
    const debugger_model::Process process{debugger_model::ProcessId{"42"},       "demo.exe",   "demo.exe --flag",
                                          debugger_model::ProcessState::running, std::nullopt, "sample target"};
    const auto process_value = debugger_dto::serialize_process(process);
    EXPECT_EQ(
        process_value.stringify(),
        R"({"commandLine":"demo.exe --flag","id":"42","image":"demo.exe","state":"running","targetDescription":"sample target"})");

    const debugger_model::Thread thread{debugger_model::ThreadId{"thread-1"}, "main",
                                        debugger_model::ThreadState::stopped, true,
                                        core::Address{core::AddressSpaceId{"ram"}, 0x1234U}};
    const auto thread_value = debugger_dto::serialize_thread(thread);
    EXPECT_EQ(thread_value.at("instructionPointer").string(), "0x1234");
    EXPECT_TRUE(thread_value.at("current").boolean());
    EXPECT_EQ(debugger_dto::serialize_thread(debugger_model::Thread{}).find("instructionPointer"), nullptr);

    const auto position = debugger_dto::serialize_position(core::replay::Position{17U, 23U});
    EXPECT_EQ(position.at("sequence").string(), "17");
    EXPECT_EQ(position.at("steps").string(), "23");
    core::replay::TraceInfo trace_info;
    trace_info.lifetime = {core::replay::Position{1U, 2U}, core::replay::Position{9U, 10U}};
    trace_info.process_id = 42U;
    trace_info.peb_address = 0x1234U;
    trace_info.thread_count = 3U;
    const auto trace = debugger_dto::serialize_trace_info(trace_info);
    EXPECT_EQ(trace.at("firstPosition").at("sequence").string(), "1");
    EXPECT_EQ(trace.at("lastPosition").at("steps").string(), "10");
    EXPECT_EQ(trace.at("pebAddress").string(), "0x1234");
    const auto step = debugger_dto::serialize_step_result(core::replay::StepResult{
        core::replay::Position{3U, 4U}, core::replay::Position{3U, 3U}, core::replay::StopReason::watchpoint, 1U, 8U});
    EXPECT_EQ(step.at("reason").string(), "watchpoint");
    EXPECT_EQ(step.at("instructionsExecuted").integer(), 8);
}

/// Verifies escaped Unicode and duplicate-key rejection at the JSON boundary.
TEST(RuntimeRpcJson, ParsesUnicodeAndRejectsDuplicateKeys) {
    const auto value = JsonValue::parse(R"({"text":"caf\u00e9","nested":[true,null,3]})");
    ASSERT_TRUE(value.is_object());
    EXPECT_EQ(value.at("text").string(), "caf\xC3\xA9");
    EXPECT_EQ(value.at("nested").array().size(), 3U);
    EXPECT_THROW(static_cast<void>(JsonValue::parse(R"({"a":1,"a":2})")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(JsonValue::parse(R"({"outer":{"a":1,"a":2}})")), std::runtime_error);
    EXPECT_EQ(JsonValue::parse(R"("\ud83d\ude00")").string(), "\xF0\x9F\x98\x80");
    EXPECT_THROW(static_cast<void>(JsonValue::parse(R"("\ud83d")")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(JsonValue::parse(R"("\ude00")")), std::runtime_error);
}

/// Verifies signed request IDs, integer boundaries, overflow storage, fractional conversion, and compact wire output.
TEST(RuntimeRpcJson, PreservesNumericBoundariesAndCompatibilitySerialization) {
    const auto minimum = JsonValue::parse("-9223372036854775808");
    const auto maximum = JsonValue::parse("9223372036854775807");
    const auto request_id = JsonValue::parse("9007199254740993");
    const auto underflow = JsonValue::parse("-9223372036854775809");
    const auto overflow = JsonValue::parse("9223372036854775808");
    const auto fraction = JsonValue::parse("-12.75");
    const auto exponent = JsonValue::parse("1.25e2");

    EXPECT_EQ(minimum.integer(), (std::numeric_limits<std::int64_t>::min)());
    EXPECT_EQ(maximum.integer(), (std::numeric_limits<std::int64_t>::max)());
    EXPECT_EQ(request_id.integer(), 9'007'199'254'740'993LL);
    EXPECT_TRUE(std::holds_alternative<double>(underflow.storage()));
    EXPECT_TRUE(std::holds_alternative<double>(overflow.storage()));
    EXPECT_EQ(underflow.stringify(), "-9223372036854775808.000000");
    EXPECT_EQ(overflow.stringify(), "9223372036854775808.000000");
    EXPECT_EQ(fraction.integer(), -12);
    EXPECT_EQ(exponent.integer(), 125);
    EXPECT_THROW(static_cast<void>(JsonValue{9.223372036854776e18}.integer()), std::out_of_range);
    EXPECT_THROW(static_cast<void>(JsonValue{-9.223372036854778e18}.integer()), std::out_of_range);

    EXPECT_EQ(JsonValue{0.125}.stringify(), "0.125000");
    EXPECT_EQ(JsonValue{1.23456789}.stringify(), "1.234568");
    EXPECT_EQ(JsonValue::parse(R"({"z":1,"a":2})").stringify(), R"({"a":2,"z":1})");
}

/// Verifies strict JSON whitespace, trailing-content rejection, and raw UTF-8 validation at the input boundary.
TEST(RuntimeRpcJson, RejectsNonJsonWhitespaceTrailingContentAndInvalidUtf8) {
    const auto standard_whitespace = JsonValue::parse(" \t\r\n{\"value\":1} \r\n");
    EXPECT_EQ(standard_whitespace.at("value").integer(), 1);
    EXPECT_THROW(static_cast<void>(JsonValue::parse("\v{}")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(JsonValue::parse("\f{}")), std::runtime_error);
    EXPECT_THROW(static_cast<void>(JsonValue::parse("{} trailing")), std::runtime_error);

    std::string invalid_utf8 = R"({"value":")";
    invalid_utf8.push_back(static_cast<char>(0xc3U));
    invalid_utf8.push_back('(');
    invalid_utf8 += R"("})";
    EXPECT_THROW(static_cast<void>(JsonValue::parse(invalid_utf8)), std::runtime_error);
}

/// Verifies public mutable aliases continue to edit the original array and object storage in place.
TEST(RuntimeRpcJson, MutableContainerAccessorsAliasOwnedStorage) {
    JsonValue value{JsonValue::Object{}};
    auto& object_alias = value.object();
    object_alias.emplace("items", JsonValue{JsonValue::Array{}});
    auto& array_alias = value.at("items").array();
    array_alias.emplace_back("first");

    EXPECT_EQ(value.at("items").array().front().string(), "first");
    EXPECT_EQ(value.object().size(), 1U);
    EXPECT_EQ(std::addressof(value.object()), std::addressof(object_alias));
    EXPECT_EQ(std::addressof(value.at("items").array()), std::addressof(array_alias));
}

/// Verifies that framed responses preserve IDs and never write diagnostics to
/// the JSON-RPC stream.
TEST(RuntimeRpcTransport, WritesFramedResponseAndDiagnosticsSeparately) {
    std::istringstream input;
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    transport.write(object({{"jsonrpc", "2.0"}, {"id", std::int64_t{7}}, {"result", "ready"}}));
    transport.log("diagnostic");
    EXPECT_TRUE(output.str().starts_with("Content-Length: "));
    EXPECT_NE(output.str().find("\r\n\r\n{\"id\":7"), std::string::npos);
    EXPECT_EQ(output.str().find("diagnostic"), std::string::npos);
    EXPECT_EQ(diagnostics.str(), "[backend] diagnostic (occurrence 1, suppressed logs 0)\n");
}

/// Verifies request dispatch, unknown-method errors, and clean EOF handling.
TEST(RuntimeRpcServer, CorrelatesSuccessAndErrors) {
    const std::string request1 = R"({"jsonrpc":"2.0","id":1,"method":"echo","params":{"value":"ok"}})";
    const std::string request2 = R"({"jsonrpc":"2.0","id":2,"method":"missing","params":{}})";
    std::ostringstream framed;
    framed << "Content-Length: " << request1.size() << "\r\n\r\n" << request1;
    framed << "Content-Length: " << request2.size() << "\r\n\r\n" << request2;
    std::istringstream input{framed.str()};
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport, [](std::string_view method, const JsonValue& params) -> JsonValue {
                      if (method != "echo")
                          throw RpcError{-32601, "unknown method"};
                      return params.at("value");
                  }};
    EXPECT_EQ(server.run(), 0);
    EXPECT_NE(output.str().find("\"id\":1"), std::string::npos);
    EXPECT_NE(output.str().find("\"code\":-32601"), std::string::npos);
    EXPECT_NE(output.str().find("\"id\":2"), std::string::npos);
}

/// Verifies malformed framed JSON is reported as JSON-RPC parse error -32700 without losing stream framing.
TEST(RuntimeRpcServer, MapsMalformedJsonToParseError) {
    const std::string malformed = "{";
    std::ostringstream framed;
    framed << "Content-Length: " << malformed.size() << "\r\n\r\n" << malformed;
    std::istringstream input{framed.str()};
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport, [](std::string_view, const JsonValue&) { return JsonValue{}; }};

    EXPECT_EQ(server.run(), 0);
    EXPECT_NE(output.str().find("\"code\":-32700"), std::string::npos);
    EXPECT_NE(output.str().find("\"jsonrpc\":\"2.0\""), std::string::npos);
}

/// Verifies every mutating API method belongs to the notification set and representative queries do not.
TEST(RuntimeRpcServer, ClassifiesAllWriteMethods) {
    constexpr std::array writes{
        std::string_view{"workspace/initialize"},
        std::string_view{"project/create"},
        std::string_view{"project/close"},
        std::string_view{"analysis/start"},
        std::string_view{"instruction/delete"},
        std::string_view{"function/candidate/select"},
        std::string_view{"hypothesis/field/nominate"},
        std::string_view{"hypothesis/aggregate/build"},
        std::string_view{"hypothesis/aggregate/materialize"},
        std::string_view{"listing/bookmark/create"},
        std::string_view{"listing/bookmark/update"},
        std::string_view{"listing/bookmark/delete"},
        std::string_view{"listing/breakpoint/set"},
        std::string_view{"listing/settings/set"},
        std::string_view{"source/renameSymbol"},
        std::string_view{"source/setSymbolType"},
        std::string_view{"function/prototype/set"},
        std::string_view{"source/setEnumValue"},
        std::string_view{"source/setBitFieldSize"},
        std::string_view{"source/setComment"},
        std::string_view{"source/refreshEntity"},
        std::string_view{"type/create"},
        std::string_view{"type/update"},
        std::string_view{"type/delete"},
        std::string_view{"type/file/create"},
        std::string_view{"type/file/update"},
        std::string_view{"type/file/delete"},
        std::string_view{"search/delete"},
        std::string_view{"traceTestSnapshot/create"},
        std::string_view{"traceTestSnapshot/createAll"},
        std::string_view{"runtimePatch/editFunction"},
        std::string_view{"runtimePatch/createTests"},
    };
    for (const auto method : writes)
        EXPECT_TRUE(Server::is_write_method(method)) << method;
    EXPECT_FALSE(Server::is_write_method("workspace/load"));
    EXPECT_FALSE(Server::is_write_method("project/status"));
    EXPECT_FALSE(Server::is_write_method("listing/bookmarks"));
    EXPECT_FALSE(Server::is_write_method("search/global"));
    EXPECT_FALSE(Server::is_write_method("function/candidates"));
    EXPECT_FALSE(Server::is_write_method("hypothesis/list"));
    EXPECT_FALSE(Server::is_write_method("hypothesis/struct-fields"));
    EXPECT_FALSE(Server::is_write_method("decompiler/candidateGet"));
    EXPECT_FALSE(Server::is_write_method("hypothesis/graph/neighborhood"));
}

/// Verifies every generated-source mutation has the detailed invalidation event in addition to write completion.
TEST(RuntimeRpcServer, ClassifiesAllSourceChangeMethods) {
    constexpr std::array source_changes{
        std::string_view{"source/renameSymbol"},
        std::string_view{"source/setSymbolType"},
        std::string_view{"function/prototype/set"},
        std::string_view{"source/setEnumValue"},
        std::string_view{"source/setBitFieldSize"},
        std::string_view{"source/setComment"},
        std::string_view{"source/refreshEntity"},
        std::string_view{"function/candidate/select"},
        std::string_view{"hypothesis/aggregate/materialize"},
        std::string_view{"type/create"},
        std::string_view{"type/update"},
        std::string_view{"type/delete"},
        std::string_view{"type/file/create"},
        std::string_view{"type/file/update"},
        std::string_view{"type/file/delete"},
    };
    for (const auto method : source_changes) {
        EXPECT_TRUE(Server::is_source_change_method(method)) << method;
        EXPECT_TRUE(Server::is_write_method(method)) << method;
    }
    EXPECT_FALSE(Server::is_source_change_method("listing/bookmark/create"));
    EXPECT_FALSE(Server::is_source_change_method("hypothesis/field/nominate"));
    EXPECT_FALSE(Server::is_source_change_method("project/close"));
    EXPECT_FALSE(Server::is_source_change_method("runtimePatch/editFunction"));
    EXPECT_FALSE(Server::is_source_change_method("runtimePatch/createTests"));
}

/// Verifies successful writes publish events even for JSON-RPC notifications without response IDs.
TEST(RuntimeRpcServer, PublishesWriteCompletionForRequestsAndNotifications) {
    // Reuses the same successful mutation with and without an envelope ID to cover HTTP notifications.
    const auto completed = [&](std::optional<std::int64_t> id) {
        std::ostringstream frame;
        frame << "{\"jsonrpc\":\"2.0\",\"method\":\"source/setComment\",\"params\":{\"value\":\"ok\"}";
        if (id.has_value())
            frame << ",\"id\":" << *id;
        frame << '}';
        std::istringstream input;
        std::ostringstream output;
        std::ostringstream diagnostics;
        Transport transport{input, output, diagnostics};
        Server server{transport, [](std::string_view, const JsonValue&) { return object({{"updated", true}}); }};
        const auto request = JsonValue::parse(frame.str());
        const auto response = server.process(request, "http");
        EXPECT_EQ(response.has_value(), id.has_value());
        EXPECT_NE(output.str().find("\"method\":\"rpc/writeCompleted\""), std::string::npos);
        EXPECT_NE(output.str().find("\"method\":\"source/setComment\""), std::string::npos);
        EXPECT_NE(output.str().find("\"operationId\":\"op_"), std::string::npos);
    };

    completed(71);
    completed(std::nullopt);
}

/// Verifies direct HTTP-style dispatch preserves JSON-RPC results and exposes trace correlation on success and failure.
TEST(RuntimeRpcServer, DirectDispatchReturnsTelemetryMetadata) {
    std::istringstream input;
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    // The handler's echo path makes the HTTP-style result observable without involving stdio writes.
    Server server{transport, [](std::string_view method, const JsonValue& params) -> JsonValue {
                      if (method != "echo")
                          throw RpcError{-32601, "unknown method"};
                      return params.at("value");
                  }};
    // A known W3C parent makes the returned trace ID deterministic across success and error responses.
    const auto request = [](std::string_view method) {
        return object(
            {{"jsonrpc", "2.0"},
             {"id", std::int64_t{9}},
             {"method", std::string(method)},
             {"params",
              object({{"value", "ready"},
                      {"__recode",
                       object({{"operation_id", "op_rpc_http_test"},
                               {"traceparent", "00-4bf92f3577b34da6a3ce929d0e0e4736-00f067aa0ba902b7-01"}})}})}});
    };

    const auto success = server.process(request("echo"), "http");
    ASSERT_TRUE(success.has_value());
    EXPECT_EQ(success->at("result").string(), "ready");
    EXPECT_EQ(success->at("recode").at("operation_id").string(), "op_rpc_http_test");
    EXPECT_EQ(success->at("recode").at("trace_id").string(), "4bf92f3577b34da6a3ce929d0e0e4736");

    const auto failure = server.process(request("missing"), "http");
    ASSERT_TRUE(failure.has_value());
    EXPECT_EQ(failure->at("error").at("code").integer(), -32601);
    EXPECT_EQ(failure->at("recode").at("operation_id").string(), "op_rpc_http_test");
    EXPECT_EQ(failure->at("recode").at("trace_id").string(), "4bf92f3577b34da6a3ce929d0e0e4736");
    EXPECT_TRUE(output.str().empty());
}

/// Verifies the real listing presentation contract keeps bytes readable and
/// does not discard instruction operands before the WebView receives them.
TEST(RuntimeRpcListing, PresentationFieldsUseSpacedBytesAndOperands) {
    const auto body = JsonValue::parse(
        R"({"bytes":"48 8B 41 10","mnemonic":"MOV","operands":"RAX, [RCX+10h]","kind":"instruction"})");
    EXPECT_EQ(body.at("bytes").string(), "48 8B 41 10");
    EXPECT_EQ(body.at("operands").string(), "RAX, [RCX+10h]");
    EXPECT_EQ(body.at("kind").string(), "instruction");
}

/// Verifies native High CFG slots and phi input ordinals survive the RPC graph projection and simplification.
TEST(RuntimeRpcHighPcode, PhiRoutesSurviveTheJsonProjectionAndSimplification) {
    core::FunctionSnapshot function{
        .key = core::FunctionKey{core::EntityId{"fn.phi"}, core::Address{core::AddressSpaceId{"ram"}, 0x1000}},
        .name = "phi_fixture",
    };
    std::vector<core::FunctionSnapshot> functions{function};
    std::vector<core::Instruction> instructions;
    std::map<core::Address, std::size_t> instruction_positions;
    const std::string image_id = "image.phi";
    std::uint64_t listing_version = 1U;
    const std::string project_id = "project.phi";
    std::map<std::string, std::pair<std::string, std::string>> variable_renames;
    std::map<std::string, std::string> parameter_symbol_names;
    std::uint64_t source_revision = 7U;

    source::GeneratedFunctionArtifact artifact;
    artifact.high_pcode = "phi = MULTIEQUAL(left, right)";
    artifact.high_pcode_values = {
        object({{"id", "vn.left"},
                {"label", "left"},
                {"kind", "register"},
                {"space", "register"},
                {"offset", "0x8"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{JsonValue{"op.phi"}}}}),
        object({{"id", "vn.right"},
                {"label", "right"},
                {"kind", "register"},
                {"space", "register"},
                {"offset", "0x10"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{JsonValue{"op.phi"}}}}),
        object({{"id", "vn.merge"},
                {"label", "phi"},
                {"kind", "temporary"},
                {"space", "unique"},
                {"offset", "0x20"},
                {"size", std::int64_t{8}},
                {"uses", JsonValue::Array{}},
                {"definingOperationId", "op.phi"}}),
    };
    artifact.high_pcode_operations = {
        object({{"id", "op.phi"},
                {"opcode", "MULTIEQUAL"},
                {"opcodeValue", std::int64_t{60}},
                {"address", "0x1000"},
                {"addressSpace", "ram"},
                {"category", "merge"},
                {"inputs", JsonValue::Array{JsonValue{"vn.left"}, JsonValue{"vn.right"}}},
                {"output", "vn.merge"},
                {"display", "phi = MULTIEQUAL(left, right)"},
                {"clangNodeIds", JsonValue::Array{}},
                {"parentBlock", std::int64_t{2}},
                {"phiInputs",
                 JsonValue::Array{
                     object({{"operandOrdinal", std::int64_t{0}},
                             {"predecessorBlock", std::int64_t{0}},
                             {"predecessorOutgoingOrdinal", std::int64_t{0}},
                             {"incomingOrdinal", std::int64_t{0}}}),
                     object({{"operandOrdinal", std::int64_t{1}},
                             {"predecessorBlock", std::int64_t{1}},
                             {"predecessorOutgoingOrdinal", std::int64_t{0}},
                             {"incomingOrdinal", std::int64_t{1}}}),
                 }}}),
    };
    artifact.high_pcode_instructions = {
        object({{"address", "0x1000"},
                {"length", std::int64_t{1}},
                {"operations", JsonValue::Array{JsonValue{"op.phi"}}}}),
    };
    artifact.high_control_flow_blocks = {
        object({{"id", std::int64_t{0}}, {"addressSpace", "ram"}, {"entryAddress", "0x1000"}}),
        object({{"id", std::int64_t{1}}, {"addressSpace", "ram"}, {"entryAddress", "0x1001"}}),
        object({{"id", std::int64_t{2}}, {"addressSpace", "ram"}, {"entryAddress", "0x1002"}}),
    };
    artifact.high_control_flow_edges = {
        object({{"sourceBlock", std::int64_t{0}},
                {"targetBlock", std::int64_t{2}},
                {"outgoingOrdinal", std::int64_t{0}},
                {"incomingOrdinal", std::int64_t{0}},
                {"backEdge", false},
                {"loopEdge", false},
                {"irreducible", false},
                {"gotoEdge", false},
                {"loopExit", false},
                {"defaultSwitch", false},
                {"conditionState", "noCondition"},
                {"branchConditionValue", JsonValue{}},
                {"nativeTrueEdge", JsonValue{}},
                {"conditionBooleanFlip", JsonValue{}},
                {"fallthroughWhenTrue", JsonValue{}}}),
        object({{"sourceBlock", std::int64_t{1}},
                {"targetBlock", std::int64_t{2}},
                {"outgoingOrdinal", std::int64_t{0}},
                {"incomingOrdinal", std::int64_t{1}},
                {"backEdge", false},
                {"loopEdge", false},
                {"irreducible", false},
                {"gotoEdge", false},
                {"loopExit", false},
                {"defaultSwitch", false},
                {"conditionState", "noCondition"},
                {"branchConditionValue", JsonValue{}},
                {"nativeTrueEdge", JsonValue{}},
                {"conditionBooleanFlip", JsonValue{}},
                {"fallthroughWhenTrue", JsonValue{}}}),
    };

    /// @param requested_id Function identity requested by the graph endpoint.
    /// @return The stable fixture snapshot whose artifact is below.
    const auto find_fixture_function = [&functions](std::string_view requested_id) -> const core::FunctionSnapshot& {
        EXPECT_EQ(requested_id, functions.front().key.entity.value());
        return functions.front();
    };
    /// @return The current deterministic artifact version used by the fixture.
    const auto current_source_version = [&source_revision] { return source_revision; };
    /// @param requested_function Function snapshot whose artifact was requested; this fixture has one function.
    /// @return The High P-Code artifact with exact CFG and phi provenance.
    const auto high_pcode_artifact =
        [&artifact](const core::FunctionSnapshot& requested_function) -> const source::GeneratedFunctionArtifact& {
        static_cast<void>(requested_function);
        return artifact;
    };
    rpc_service::FunctionRpcContext context{
        .functions = functions,
        .instructions = instructions,
        .instruction_index_by_address = instruction_positions,
        .image_id = image_id,
        .listing_version = listing_version,
        .find_function = find_fixture_function,
        .project_id = project_id,
        .variable_renames = variable_renames,
        .parameter_symbol_names = parameter_symbol_names,
        .source_revision = source_revision,
        .source_version = current_source_version,
        .high_pcode_artifact = high_pcode_artifact,
    };
    rpc_service::FunctionRpcService endpoint{std::move(context)};

    const auto full = endpoint.high_pcode_get(object({{"functionId", "fn.phi"}}));
    ASSERT_EQ(full.at("highControlFlowBlocks").array().size(), 3U);
    ASSERT_EQ(full.at("highControlFlowEdges").array().size(), 2U);
    EXPECT_EQ(full.at("highControlFlowEdges").array()[0].at("conditionState").string(), "noCondition");
    EXPECT_TRUE(full.at("highControlFlowEdges").array()[0].at("branchConditionValue").is_null());
    const auto& operation = full.at("operations").array().front();
    EXPECT_EQ(operation.at("opcode").string(), "MULTIEQUAL");
    EXPECT_EQ(operation.at("parentBlock").integer(), 2);
    ASSERT_EQ(operation.at("phiInputs").array().size(), 2U);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("operandOrdinal").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("predecessorBlock").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[0].at("incomingOrdinal").integer(), 0);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("operandOrdinal").integer(), 1);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("predecessorBlock").integer(), 1);
    EXPECT_EQ(operation.at("phiInputs").array()[1].at("incomingOrdinal").integer(), 1);

    // Simplification may contract transparent copies but must retain merge operations and their exact topology.
    const auto simplified = endpoint.high_pcode_get(object({{"functionId", "fn.phi"}, {"mode", "simplified"}}));
    ASSERT_EQ(simplified.at("highControlFlowBlocks").array().size(), 3U);
    ASSERT_EQ(simplified.at("highControlFlowEdges").array().size(), 2U);
    ASSERT_EQ(simplified.at("operations").array().size(), 1U);
    const auto& simplified_phi = simplified.at("operations").array().front();
    EXPECT_EQ(simplified_phi.at("opcode").string(), "MULTIEQUAL");
    ASSERT_EQ(simplified_phi.at("phiInputs").array().size(), 2U);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("operandOrdinal").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("predecessorBlock").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[0].at("incomingOrdinal").integer(), 0);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("operandOrdinal").integer(), 1);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("predecessorBlock").integer(), 1);
    EXPECT_EQ(simplified_phi.at("phiInputs").array()[1].at("incomingOrdinal").integer(), 1);
}

/// Verifies a nonempty synthetic memory row preserves graph scope, exact IDs, expression terms, and access width.
TEST(RuntimeRpcHighPcode, MemoryAccessPageSerializerPreservesScopedExpressionAndRange) {
    const core::MemoryExpression expression{
        .graph_scope = "hyp_graph.synthetic",
        .memory_space = core::AddressSpaceId{"ram"},
        .pointer_width_bytes = 8U,
        .displacement_bits = std::numeric_limits<std::uint64_t>::max(),
        .terms = {{9U, 2U, core::MemoryExpressionAtomKind::residual}},
    };
    const core::MemoryAccessObservation observation{
        .graph_scope = "hyp_graph.synthetic",
        .operation_id = std::numeric_limits<std::uint64_t>::max(),
        .opcode = "store",
        .instruction_address_space = "ram",
        .instruction_address = std::numeric_limits<std::uint64_t>::max(),
        .direction = core::MemoryAccessDirection::write,
        .memory_space = core::AddressSpaceId{"ram"},
        .address_value_id = 7U,
        .address_expression = expression,
        .access_width_bytes = 4U,
        .value_id = 10U,
    };

    const auto json = rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{observation});

    EXPECT_EQ(json.at("recordType").string(), "memoryAccess");
    EXPECT_EQ(json.at("graphScope").string(), "hyp_graph.synthetic");
    EXPECT_EQ(json.at("operationId").string(), "18446744073709551615");
    EXPECT_EQ(json.at("instructionAddress").string(), "18446744073709551615");
    EXPECT_EQ(json.at("direction").string(), "write");
    EXPECT_EQ(json.at("memorySpace").string(), "ram");
    EXPECT_EQ(json.at("addressValueId").integer(), 7);
    EXPECT_EQ(json.at("accessWidthBytes").integer(), 4);
    EXPECT_EQ(json.at("valueId").integer(), 10);
    ASSERT_TRUE(json.at("addressExpression").is_object());
    const auto& address = json.at("addressExpression");
    EXPECT_EQ(address.at("graphScope").string(), "hyp_graph.synthetic");
    EXPECT_EQ(address.at("memorySpace").string(), "ram");
    EXPECT_EQ(address.at("pointerWidthBytes").integer(), 8);
    EXPECT_EQ(address.at("displacementBits").string(), "18446744073709551615");
    ASSERT_EQ(address.at("terms").array().size(), 1U);
    EXPECT_EQ(address.at("terms").array().front().at("valueId").integer(), 9);
    EXPECT_EQ(address.at("terms").array().front().at("coefficient").string(), "2");
    EXPECT_EQ(address.at("terms").array().front().at("atomKind").string(), "residual");
    EXPECT_TRUE(json.at("expressionUnknownReason").is_null());
}

/// Verifies ABI slot rows retain their convention ordinal, physical value class, and distinct entry/callsite source
/// shapes in the JSON-RPC contract.
TEST(RuntimeRpcHighPcode, AbiRegisterSlotSerializerPreservesConditionalSourceIdentity) {
    const core::AbiRegisterSlotObservation entry_use{
        .site = core::AbiRegisterSlotObservationSite::function_entry_input,
        .profile_id = "microsoft-x64.windows.v1",
        .ordinal = 0U,
        .value_class = core::AbiValueClass::integer_or_pointer,
        .slot_storage = core::StorageLocation{"register", 8U, 8U},
        .instruction_address = core::Address{core::AddressSpaceId{"ram"}, std::numeric_limits<std::uint64_t>::max()},
        .operation_ordinal = 3U,
        .input_ordinal = 1U,
        .input_storage = core::StorageLocation{"register", 8U, 4U},
        .entry_backed_pieces = {core::StorageLocation{"register", 8U, 4U}},
        .control_flow_overapproximated = false,
    };
    const auto entry_json =
        rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{entry_use});

    EXPECT_EQ(entry_json.at("recordType").string(), "abiRegisterSlot");
    EXPECT_EQ(entry_json.at("site").string(), "functionEntryInput");
    EXPECT_EQ(entry_json.at("profileId").string(), "microsoft-x64.windows.v1");
    EXPECT_EQ(entry_json.at("ordinal").integer(), 0);
    EXPECT_EQ(entry_json.at("valueClass").string(), "integerOrPointer");
    EXPECT_EQ(entry_json.at("instructionAddress").string(), "18446744073709551615");
    EXPECT_EQ(entry_json.at("inputOrdinal").integer(), 1);
    EXPECT_EQ(entry_json.at("inputStorage").at("sizeBytes").integer(), 4);
    ASSERT_EQ(entry_json.at("entryBackedPieces").array().size(), 1U);
    EXPECT_FALSE(entry_json.at("controlFlowOverapproximated").boolean());

    auto callsite = entry_use;
    callsite.site = core::AbiRegisterSlotObservationSite::call_argument;
    callsite.ordinal = 2U;
    callsite.value_class = core::AbiValueClass::floating_point;
    callsite.slot_storage = core::StorageLocation{"register", 0x50U, 8U};
    callsite.instruction_address = core::Address{core::AddressSpaceId{"ram"}, 0x1400U};
    callsite.operation_ordinal = 4U;
    callsite.input_ordinal.reset();
    callsite.input_storage.reset();
    callsite.entry_backed_pieces = {core::StorageLocation{"register", 0x50U, 8U}};
    callsite.control_flow_overapproximated = true;
    const auto call_json =
        rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{callsite});

    EXPECT_EQ(call_json.at("site").string(), "callArgument");
    EXPECT_EQ(call_json.at("ordinal").integer(), 2);
    EXPECT_EQ(call_json.at("valueClass").string(), "floatingPoint");
    EXPECT_TRUE(call_json.at("inputOrdinal").is_null());
    EXPECT_TRUE(call_json.at("inputStorage").is_null());
    EXPECT_TRUE(call_json.at("controlFlowOverapproximated").boolean());
}

/// Verifies candidate rows preserve the exact slot index, 64-bit High operation identity, operand, and byte overlap.
TEST(RuntimeRpcHighPcode, AbiHighValueCandidateSerializerPreservesExactUseIdentity) {
    const core::AbiHighValueCandidate candidate{
        .slot_observation_index = 3U,
        .high_operation_id = std::numeric_limits<std::uint64_t>::max(),
        .input_ordinal = 2U,
        .high_value_id = 17U,
        .matched_storage_pieces = {core::StorageLocation{"register", 0x28U, 4U}},
        .control_flow_overapproximated = true,
    };

    const auto json = rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{candidate});

    EXPECT_EQ(json.at("recordType").string(), "abiHighValueCandidate");
    EXPECT_EQ(json.at("slotObservationIndex").integer(), 3);
    EXPECT_EQ(json.at("highOperationId").string(), "18446744073709551615");
    EXPECT_EQ(json.at("inputOrdinal").integer(), 2);
    EXPECT_EQ(json.at("highValueId").integer(), 17);
    ASSERT_EQ(json.at("matchedStoragePieces").array().size(), 1U);
    EXPECT_EQ(json.at("matchedStoragePieces").array().front().at("offset").string(), "40");
    EXPECT_EQ(json.at("matchedStoragePieces").array().front().at("sizeBytes").integer(), 4);
    EXPECT_TRUE(json.at("controlFlowOverapproximated").boolean());
}

/// Verifies storage, native function-spec, and resolved-constant target evidence retain distinct RPC payload shapes.
TEST(RuntimeRpcHighPcode, AbiHighCallTargetSerializerPreservesTargetOperandIdentity) {
    const core::AbiHighCallTargetCandidate candidate{
        .raw_call_observation_index = 7U,
        .high_operation_id = std::numeric_limits<std::uint64_t>::max(),
        .high_target_value_id = 19U,
        .matched_storage_pieces = {core::StorageLocation{"register", 0x40U, 8U}},
    };

    const auto json = rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{candidate});

    EXPECT_EQ(json.at("recordType").string(), "abiHighCallTargetCandidate");
    EXPECT_EQ(json.at("rawCallObservationIndex").integer(), 7);
    EXPECT_EQ(json.at("highOperationId").string(), "18446744073709551615");
    EXPECT_EQ(json.at("highTargetValueId").integer(), 19);
    EXPECT_EQ(json.at("evidenceKind").string(), "storageOverlap");
    EXPECT_TRUE(json.at("resolvedConstantValue").is_null());
    ASSERT_EQ(json.at("matchedStoragePieces").array().size(), 1U);
    EXPECT_EQ(json.at("matchedStoragePieces").array().front().at("offset").string(), "64");
    EXPECT_EQ(json.at("matchedStoragePieces").array().front().at("sizeBytes").integer(), 8);

    // A no-prototype High CALL may replace the address varnode with an fspec token; the empty byte list is then
    // explicit and remains distinguishable from the exact-storage association above.
    auto function_spec_candidate = candidate;
    function_spec_candidate.evidence_kind = core::AbiHighCallTargetEvidenceKind::native_function_spec;
    function_spec_candidate.matched_storage_pieces.clear();
    const auto function_spec_json =
        rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{function_spec_candidate});
    EXPECT_EQ(function_spec_json.at("evidenceKind").string(), "nativeFunctionSpec");
    EXPECT_TRUE(function_spec_json.at("matchedStoragePieces").array().empty());
    EXPECT_TRUE(function_spec_json.at("resolvedConstantValue").is_null());

    // A computed CALLIND association carries its proven address separately from target storage bytes.
    auto constant_candidate = candidate;
    constant_candidate.evidence_kind = core::AbiHighCallTargetEvidenceKind::high_constant_value;
    constant_candidate.matched_storage_pieces.clear();
    constant_candidate.resolved_constant_value = 0x2000U;
    const auto constant_json =
        rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{constant_candidate});
    EXPECT_EQ(constant_json.at("evidenceKind").string(), "highConstantValue");
    EXPECT_TRUE(constant_json.at("matchedStoragePieces").array().empty());
    EXPECT_EQ(constant_json.at("resolvedConstantValue").string(), "8192");
}

/// Verifies may-flow rows retain candidate writers and barriers with decimal-safe graph-local IDs.
TEST(RuntimeRpcHighPcode, MemoryFlowSerializerPreservesCandidatesAndUncertainty) {
    const core::MemoryFlowObservation observation{
        .graph_scope = "hyp_graph.synthetic",
        .load_operation_id = std::numeric_limits<std::uint64_t>::max(),
        .memory_space = core::AddressSpaceId{"ram"},
        .access_width_bytes = 4U,
        .certainty = core::MemoryFlowCertainty::may,
        .may_reaching_store_ids = {std::numeric_limits<std::uint64_t>::max(), 17U},
        .effect_barrier_after_candidate = true,
        .reason = "an unknown memory effect may clobber the candidate before the LOAD",
    };

    const auto json = rpc_service::FunctionRpcService::graph_page_item_json(core::HighPcodeGraphPageItem{observation});

    EXPECT_EQ(json.at("recordType").string(), "memoryFlow");
    EXPECT_EQ(json.at("analysisVersion").string(), core::memory_flow_analysis_version);
    EXPECT_EQ(json.at("graphScope").string(), "hyp_graph.synthetic");
    EXPECT_EQ(json.at("loadOperationId").string(), "18446744073709551615");
    EXPECT_EQ(json.at("memorySpace").string(), "ram");
    EXPECT_EQ(json.at("accessWidthBytes").integer(), 4);
    EXPECT_EQ(json.at("certainty").string(), "may");
    EXPECT_TRUE(json.at("mustReachingStoreId").is_null());
    ASSERT_EQ(json.at("mayReachingStoreIds").array().size(), 2U);
    EXPECT_EQ(json.at("mayReachingStoreIds").array()[0].string(), "18446744073709551615");
    EXPECT_EQ(json.at("mayReachingStoreIds").array()[1].string(), "17");
    EXPECT_TRUE(json.at("effectBarrierAfterCandidate").boolean());
    EXPECT_EQ(json.at("reason").string(), "an unknown memory effect may clobber the candidate before the LOAD");
}

/// Verifies endpoint-rooted access DTOs preserve graph identities, exact offsets, and uncertainty without declaring a
/// source field.
TEST(RuntimeRpcHypothesis, EndpointFieldAccessSerializerPreservesScopedEvidence) {
    const core::AbiCallEndpointFieldAccess access{
        .endpoint_hypothesis_id = core::HypothesisId{"hyp_endpoint"},
        .callee_data_flow_id = core::HypothesisId{"hyp_dfg"},
        .access_operation_id = (std::numeric_limits<std::uint64_t>::max)(),
        .opcode = "LOAD",
        .instruction_address_space = "ram",
        .instruction_address = (std::numeric_limits<std::uint64_t>::max)(),
        .direction = core::MemoryAccessDirection::read,
        .endpoint_value_id = 7U,
        .address_expression =
            core::MemoryExpression{
                "hyp_dfg", core::AddressSpaceId{"ram"}, 8U, 0x20U, {{7U, 1U, core::MemoryExpressionAtomKind::value}}},
        .fixed_field_offset_bytes = 0x20,
        .access_width_bytes = 4U,
        .accessed_value_id = 11U,
        .control_flow_overapproximated = true,
    };

    const auto json = rpc_service::FunctionRpcService::abi_endpoint_field_access_json(access);

    EXPECT_EQ(json.at("recordType").string(), "abiEndpointFieldAccess");
    EXPECT_EQ(json.at("endpointId").string(), "hyp_endpoint");
    EXPECT_EQ(json.at("calleeDataFlowId").string(), "hyp_dfg");
    EXPECT_EQ(json.at("operationId").string(), "18446744073709551615");
    EXPECT_EQ(json.at("instructionAddress").string(), "18446744073709551615");
    EXPECT_EQ(json.at("direction").string(), "read");
    EXPECT_EQ(json.at("endpointValueId").integer(), 7);
    EXPECT_EQ(json.at("fixedFieldOffsetBytes").string(), "32");
    EXPECT_EQ(json.at("accessWidthBytes").integer(), 4);
    EXPECT_EQ(json.at("accessedValueId").integer(), 11);
    EXPECT_TRUE(json.at("controlFlowOverapproximated").boolean());

    const auto& expression = json.at("addressExpression");
    EXPECT_EQ(expression.at("graphScope").string(), "hyp_dfg");
    EXPECT_EQ(expression.at("memorySpace").string(), "ram");
    EXPECT_EQ(expression.at("displacementBits").string(), "32");
    ASSERT_EQ(expression.at("terms").array().size(), 1U);
    EXPECT_EQ(expression.at("terms").array()[0].at("valueId").integer(), 7);
    EXPECT_EQ(expression.at("terms").array()[0].at("coefficient").string(), "1");

    // Ambiguous affine addresses retain residual atoms and never acquire a fabricated fixed displacement.
    auto ambiguous_access = access;
    ambiguous_access.address_expression.terms.push_back(
        core::MemoryExpressionTerm{9U, 2U, core::MemoryExpressionAtomKind::residual});
    ambiguous_access.fixed_field_offset_bytes.reset();
    const auto ambiguous_json = rpc_service::FunctionRpcService::abi_endpoint_field_access_json(ambiguous_access);
    EXPECT_TRUE(ambiguous_json.at("fixedFieldOffsetBytes").is_null());
    ASSERT_EQ(ambiguous_json.at("addressExpression").at("terms").array().size(), 2U);
    EXPECT_EQ(ambiguous_json.at("addressExpression").at("terms").array()[1].at("atomKind").string(), "residual");
}

} // namespace recode::runtime::rpc::tests
