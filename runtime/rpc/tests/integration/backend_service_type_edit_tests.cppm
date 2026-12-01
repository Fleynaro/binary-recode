// Module purpose: Covers prototype repair, imported pointer types, bit-field access, and analyzer fixture structures.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.type_edit_integration_tests;

import recode.runtime.rpc.backend_service.integration_tests;
import recode.runtime.rpc.backend_service;
import recode.runtime.rpc.debugger_sessions;
import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import recode.runtime.rpc.high_pcode_simplifier;
import recode.runtime.rpc.service.runtime_patch;
import recode.runtime.rpc.service.source.function_artifact_builder;
import recode.runtime.rpc.tests.pdb_symbol_resolver;
import recode.core;
import recode.core.debugger;
import recode.core.pcode_opcode;
import recode.observability.telemetry;
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Verifies a complete edited prototype regenerates the function header and restores shared fixture state.
/// The selected fixture's PDB import supplies the ABI that the ordinary native decompiler projection cannot infer.
TEST_F(BackendServiceIntegrationTest, OrdinaryFunctionPrototypeCanBeReplacedAndRestored) {
    std::string rpc_stage{"broad analysis"};
    try {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"update_entity_pointer"};
    rpc_stage = "focused PDB analysis";
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    rpc_stage = "function and prototype lookup";
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("update_entity_pointer");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end());
    const auto original_block_count = function->at("blockCount").integer();
    ASSERT_GT(original_block_count, 0);
    rpc_stage = "decompilation before editable function metadata";
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    rpc_stage = "function and prototype lookup";
    const auto original = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_NE(original.find("prototype"), nullptr);

    const JsonValue::Array parameters{
        object({{"id", "first"},
                {"name", "param_1"},
                {"typeId", "type.uint32"},
                {"ordinal", std::int64_t{0}},
                {"comment", "Input value"}}),
        object({{"id", "second"}, {"name", "context"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{1}}}),
        object({{"id", "third"}, {"name", "param_3"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{2}}}),
    };
    const auto prototype = object({
        {"comment", "Combines the supplied values"},
        {"returnTypeId", "type.uint32"},
        {"returnTypeName", "uint32_t"},
        {"callingConvention", "cdecl"},
        {"compilerSpecId", "windows"},
        {"varargs", false},
        {"noReturn", false},
        {"inline", true},
        {"thisCall", false},
        {"parameters", JsonValue{parameters}},
    });
    /// Confirms an invalid duplicate name is rejected without first replacing the saved prototype.
    const JsonValue::Array duplicate_parameters{
        parameters[0],
        object({{"name", "param_1"}, {"typeId", "type.uint32"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto duplicate_prototype = object({
        {"returnTypeId", "type.uint32"},
        {"callingConvention", "cdecl"},
        {"parameters", JsonValue{duplicate_parameters}},
    });
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/set",
                                    object({{"functionId", function_id}, {"prototype", duplicate_prototype}}));
        },
        -32602, "parameter names must be unique");
    const JsonValue::Array duplicate_id_parameters{
        parameters[0],
        object({{"id", "first"}, {"name", "another"}, {"typeId", "type.uint32"}}),
    };
    const auto duplicate_id_prototype = object({
        {"returnTypeId", "type.uint32"},
        {"callingConvention", "cdecl"},
        {"parameters", JsonValue{duplicate_id_parameters}},
    });
    expect_rpc_error(
        [&] {
            return service().handle("function/prototype/set",
                                    object({{"functionId", function_id}, {"prototype", duplicate_id_prototype}}));
        },
        -32602, "parameter IDs must be unique");
    recode::observability::telemetry::SpanCaptureScope captured_prototype;
    const auto updated =
        service().handle("function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}}));
    EXPECT_EQ(std::ranges::count_if(captured_prototype.spans(), [](const auto& span) {
                  return span.name == "rpc.model.function_snapshot.refresh";
              }),
              1U);
    const auto function_refresh = std::ranges::find_if(captured_prototype.spans(), [](const auto& span) {
        return span.name == "rpc.model.function_snapshot.refresh";
    });
    ASSERT_NE(function_refresh, captured_prototype.spans().end());
    const auto reused_blocks = std::ranges::find_if(function_refresh->attributes, [](const auto& field) {
        return field.key == "recode.rpc.model.reused_basic_block_count";
    });
    ASSERT_NE(reused_blocks, function_refresh->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(reused_blocks->value));
    EXPECT_EQ(std::get<std::int64_t>(reused_blocks->value), original_block_count);
    EXPECT_EQ(std::ranges::count_if(captured_prototype.spans(), [](const auto& span) {
                  return span.name == "projection.listing.compatibility_materialize";
              }),
              0U);
    EXPECT_EQ(updated.at("entityId").string(), function_id);
    EXPECT_TRUE(std::ranges::any_of(updated.at("invalidatedFiles").array(),
                                    [](const auto& path) { return path.string().ends_with(".h"); }));
    rpc_stage = "asynchronous decompilation after prototype update";
    static_cast<void>(decompiler_get_when_ready(service(), function_id));

    const auto current = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(current.at("callingConvention").string(), "cdecl");
    EXPECT_EQ(current.at("parameterCount").integer(), 3);
    EXPECT_EQ(current.at("prototype").at("compilerSpecId").string(), "windows");
    EXPECT_EQ(current.at("prototype").at("comment").string(), "Combines the supplied values");
    EXPECT_TRUE(current.at("prototype").at("inline").boolean());
    ASSERT_EQ(current.at("prototype").at("parameters").array().size(), 3U);
    EXPECT_EQ(current.at("prototype").at("parameters").array()[2].at("name").string(), "param_3");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[0].at("comment").string(), "Input value");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[0].at("id").string(), "first");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[1].at("id").string(), "second");
    EXPECT_EQ(current.at("prototype").at("parameters").array()[2].at("id").string(), "third");

    // This assertion covers one edited function, so wait only for its queued source instead of queueing every fixture function.
    rpc_stage = "asynchronous source-file publication";
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto source_tree = wait_for_function_source_files(function_id);
    const auto header = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "header" && source_file_has_member(candidate, "function", function_id, "declaration");
    });
    ASSERT_NE(header, source_tree.at("files").array().end());
    std::ifstream generated_header(header->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_header);
    const std::string generated((std::istreambuf_iterator<char>(generated_header)), std::istreambuf_iterator<char>());
    generated_header.close();
    EXPECT_NE(generated.find("uint32_t param_3"), std::string::npos) << generated;
    EXPECT_NE(generated.find("// Function comment: Combines the supplied values"), std::string::npos) << generated;
    EXPECT_NE(generated.find("// Parameter comment (param_1): Input value"), std::string::npos) << generated;

    const auto implementation = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
    });
    ASSERT_NE(implementation, source_tree.at("files").array().end());
    std::ifstream generated_source(implementation->at("absolutePath").string(), std::ios::binary);
    ASSERT_TRUE(generated_source);
    const std::string implementation_text((std::istreambuf_iterator<char>(generated_source)),
                                          std::istreambuf_iterator<char>());
    generated_source.close();
    EXPECT_NE(implementation_text.find("// Function comment: Combines the supplied values"), std::string::npos)
        << implementation_text;
    EXPECT_NE(implementation_text.find("// Parameter comment (param_1): Input value"), std::string::npos)
        << implementation_text;

    rpc_stage = "source map for generated header";
    const auto header_map = source_map_when_ready(
        service(), object({{"documentPath", header->at("absolutePath")}}), function_id);
    const auto parameter_comment = std::ranges::find_if(header_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(parameter_comment, header_map.at("entries").array().end());
    rpc_stage = "resolve parameter comment";
    const auto resolved_parameter_comment = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", header->at("absolutePath")},
                           {"line", parameter_comment->at("range").at("startLine")},
                           {"character", parameter_comment->at("range").at("startCharacter")}}),
        function_id);
    ASSERT_FALSE(resolved_parameter_comment.is_null());
    EXPECT_EQ(resolved_parameter_comment.at("editTarget").string(), "comment");
    EXPECT_EQ(resolved_parameter_comment.at("comment").string(), "Input value");

    rpc_stage = "source map for generated implementation";
    const auto implementation_map = source_map_when_ready(
        service(), object({{"documentPath", implementation->at("absolutePath")}}), function_id);
    EXPECT_TRUE(std::ranges::any_of(implementation_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "parameter" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    }));
    rpc_stage = "parameter comment mutation";
    const auto parameter_comment_update = function_source_rpc_when_ready(
        service(), "source/setComment",
        object({{"symbolId", parameter_comment->at("entityId")}, {"comment", "Updated input"}}), function_id);
    EXPECT_EQ(parameter_comment_update.at("entityId").string(), parameter_comment->at("entityId").string());

    const auto function_comment = std::ranges::find_if(header_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.find("editTarget") != nullptr &&
               entry.at("editTarget").string() == "comment";
    });
    ASSERT_NE(function_comment, header_map.at("entries").array().end());
    rpc_stage = "function comment mutation";
    const auto function_comment_update = function_source_rpc_when_ready(
        service(), "source/setComment",
        object({{"symbolId", function_comment->at("entityId")}, {"comment", "Updated function"}}), function_id);
    EXPECT_EQ(function_comment_update.at("entityId").string(), function_id);
    rpc_stage = "decompilation after comment mutations";
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    rpc_stage = "read updated prototype metadata";
    const auto edited = service().handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(edited.at("prototype").at("comment").string(), "Updated function");
    EXPECT_EQ(edited.at("prototype").at("parameters").array()[0].at("comment").string(), "Updated input");

    /// Moves parameter rows while keeping each parameter's durable identity attached to its name and data.
    const JsonValue::Array reordered_parameters{parameters[1], parameters[0], parameters[2]};
    auto reordered_prototype = prototype;
    reordered_prototype.object()["parameters"] = JsonValue{reordered_parameters};
    static_cast<void>(service().handle("function/prototype/set",
                                       object({{"functionId", function_id}, {"prototype", reordered_prototype}})));
    rpc_stage = "decompilation after parameter reorder";
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    rpc_stage = "read reordered prototype";
    const auto reordered = service().handle("function/get", object({{"functionId", function_id}}));
    ASSERT_EQ(reordered.at("prototype").at("parameters").array().size(), 3U);
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[0].at("name").string(), "context");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[0].at("id").string(), "second");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[1].at("name").string(), "param_1");
    EXPECT_EQ(reordered.at("prototype").at("parameters").array()[1].at("id").string(), "first");

    rpc_stage = "restore original prototype";
    const auto restored = function_source_rpc_when_ready(
        service(), "function/prototype/set",
        object({{"functionId", function_id}, {"prototype", original.at("prototype")}}), function_id);
    EXPECT_EQ(restored.at("entityId").string(), function_id);
    } catch (const std::exception& error) {
        FAIL() << "RPC scenario failed during " << rpc_stage << ": " << error.what();
    }
}

/// Verifies prototype edits beyond the resident 512-function page use indexed snapshot reads and return normally.
TEST_F(BackendServiceIntegrationTest, NonresidentFunctionPrototypeMutationUsesBoundedSnapshot) {
    constexpr std::size_t resident_function_limit = 64U;
    const auto isolated_root = project_root_ / "nonresident-function-prototype";
    std::filesystem::create_directories(isolated_root);
    BackendService isolated_backend(DebuggerSessionHosting::managed_workers,
                                    runtime_rpc_test_sqlite_configuration(), resident_function_limit);
    static_cast<void>(isolated_backend.handle(
        "project/create", object({{"project", object({{"id", "rpc-nonresident-function-prototype"},
                                                       {"name", "Nonresident function prototype test"},
                                                       {"rootPath", isolated_root.string()},
                                                       {"binaryPath", fixture_path_.string()},
                                                       {"architecture", "x86-64"},
                                                       {"compiler", "windows-msvc"},
                                                       {"fixtureProfile", "test-analyzers-integration"},
                                                       {"analysisComplete", false}})}})));
    const auto catalog = isolated_backend.handle("analysis/catalog", object({}));
    JsonValue::Array analyzer_ids;
    for (const auto& analyzer : catalog.array())
        if (analyzer.at("id").string() != "pdb-msdia")
            analyzer_ids.emplace_back(analyzer.at("id").string());
    static_cast<void>(start_analysis_when_idle(
        isolated_backend, object({{"analyzerIds", JsonValue{std::move(analyzer_ids)}}})));

    const auto page = isolated_backend.handle(
        "workspace/load",
        object({{"functionOffset", static_cast<std::int64_t>(resident_function_limit)},
                {"functionLimit", std::int64_t{1}}}));
    ASSERT_GT(page.at("functionCount").integer(), static_cast<std::int64_t>(resident_function_limit));
    ASSERT_EQ(page.at("functions").array().size(), 1U);
    const auto function_id = page.at("functions").array().front().at("id").string();
    static_cast<void>(decompiler_get_when_ready(isolated_backend, function_id));
    const auto prototype = object({{"comment", "Nonresident snapshot mutation regression"},
                                   {"returnTypeId", "type.uint32"},
                                   {"callingConvention", "cdecl"},
                                   {"varargs", false},
                                   {"noReturn", false},
                                   {"inline", false},
                                   {"thisCall", false},
                                   {"parameters", JsonValue{JsonValue::Array{}}}});
    recode::observability::telemetry::SpanCaptureScope captured_mutation;
    const auto updated = isolated_backend.handle(
        "function/prototype/set", object({{"functionId", function_id}, {"prototype", prototype}}));

    EXPECT_EQ(updated.at("entityId").string(), function_id);
    ASSERT_EQ(updated.at("invalidatedFiles").array().size(), 2U);
    const auto snapshot_refresh = std::ranges::find_if(captured_mutation.spans(), [](const auto& span) {
        return span.name == "rpc.model.function_snapshot.refresh";
    });
    ASSERT_NE(snapshot_refresh, captured_mutation.spans().end());
    const auto resident_attribute = std::ranges::find_if(snapshot_refresh->attributes, [](const auto& field) {
        return field.key == "recode.rpc.model.function_in_working_set";
    });
    ASSERT_NE(resident_attribute, snapshot_refresh->attributes.end());
    ASSERT_TRUE(std::holds_alternative<bool>(resident_attribute->value));
    EXPECT_FALSE(std::get<bool>(resident_attribute->value));
    EXPECT_EQ(std::ranges::count_if(captured_mutation.spans(), [](const auto& span) {
                  return span.name == "rpc.backend.refresh_model";
              }),
              0U);

    const auto current = isolated_backend.handle("function/get", object({{"functionId", function_id}}));
    EXPECT_EQ(current.at("prototype").at("comment").string(), "Nonresident snapshot mutation regression");
}

/// Verifies inferred native `undefinedN` parameters are returned as editable width-preserving project types.
TEST_F(BackendServiceIntegrationTest, FunctionGetRecoversUndefinedDecompilerParametersForEditing) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    std::optional<std::string> recovered_function_id;
    std::optional<std::string> recovered_placeholder;
    const std::regex undefined_parameter(R"(\b(undefined(?:1|2|4|8)?)\s+[A-Za-z_][A-Za-z0-9_]*\s*(?:,|\)))");
    /// Bounds fixture-wide native decompilation work while still sampling enough unanalyzed functions.
    constexpr std::size_t maximum_inspected_candidates = 48;
    std::size_t inspected_candidates = 0;
    std::string inspected_declarations;
    std::string inspected_summaries;
    std::size_t inspected_functions = 0;

    // Only inspect functions whose summary proves that analysis left the canonical signature unset.
    for (const auto& function : snapshot.at("functions").array()) {
        if (inspected_functions++ < 12)
            inspected_summaries += function.at("entry").string() +
                                   " convention=" + function.at("callingConvention").string() +
                                   " parameters=" + std::to_string(function.at("parameterCount").integer()) +
                                   " blocks=" + std::to_string(function.at("blockCount").integer()) + "\n";
        if (function.at("callingConvention").string() != "unknown" || function.at("parameterCount").integer() != 0)
            continue;
        if (inspected_candidates == maximum_inspected_candidates)
            break;
        ++inspected_candidates;
        if (inspected_candidates == 1U) {
            // A listing selection asks for function metadata before the user explicitly requests decompilation.
            // That bounded read must not trigger the project-wide type-spelling snapshot on an unsigned function.
            telemetry::SpanCaptureScope captured_spans;
            static_cast<void>(service().handle("function/get", object({{"functionId", function.at("id").string()}})));
            EXPECT_EQ(std::ranges::count_if(captured_spans.spans(), [](const auto& span) {
                          return span.name == "source.project_metadata.snapshot";
                      }),
                      0U);
        }
        const auto decompiled = decompiler_get_when_ready(service(), function.at("id").string());
        const auto source = decompiled.at("source").string();
        const auto body_start = source.find('{');
        const auto declaration = source.substr(0, body_start);
        if (inspected_candidates <= 8)
            inspected_declarations += function.at("entry").string() + ": " + declaration.substr(0, 180) + "\n";
        std::smatch match;
        if (std::regex_search(declaration, match, undefined_parameter)) {
            recovered_function_id = function.at("id").string();
            recovered_placeholder = match[1].str();
            break;
        }
    }

    ASSERT_TRUE(recovered_function_id.has_value()) << "The real fixture must contain an unanalyzed prototype with "
                                                      "an undefined-width parameter after inspecting "
                                                   << inspected_candidates << " candidates. First declarations:\n"
                                                   << inspected_declarations << "First function summaries:\n"
                                                   << inspected_summaries;
    const auto metadata = service().handle("function/get", object({{"functionId", *recovered_function_id}}));
    const auto recovered_source =
        decompiler_get_when_ready(service(), *recovered_function_id).at("source").string();
    ASSERT_NE(metadata.find("prototype"), nullptr)
        << "The recovered prototype must be exposed to the editor. Metadata: " << metadata.stringify()
        << "\nNative declaration and body:\n" << recovered_source;
    const auto& parameters = metadata.at("prototype").at("parameters").array();
    ASSERT_FALSE(parameters.empty());
    const auto placeholder_type = service().handle("type/get", object({{"typeId", "type." + *recovered_placeholder}}));
    EXPECT_EQ(placeholder_type.at("kind").string(), "unknown");
    const auto suffix = recovered_placeholder->substr(std::string_view{"undefined"}.size());
    const auto placeholder_size = suffix.empty() ? 1LL : std::stoll(suffix);
    EXPECT_EQ(placeholder_type.at("size").integer(), placeholder_size);
    // The placeholder's stable ID must retain its spelling and storage width for subsequent user edits.
    EXPECT_TRUE(std::ranges::any_of(parameters, [&](const auto& parameter) {
        return (parameter.at("displayType").string() == *recovered_placeholder ||
                parameter.at("displayType").string() == "::" + *recovered_placeholder) &&
               parameter.at("typeId").string() == "type." + *recovered_placeholder;
    })) << "The recovered placeholder may be globally qualified in the rendered source spelling: "
         << metadata.stringify();
    EXPECT_EQ(metadata.at("parameterCount").integer(), static_cast<std::int64_t>(parameters.size()));
}

/// Verifies custom structure-pointer headers are imported by the function header, not duplicated in its source.
TEST_F(BackendServiceIntegrationTest, DamageFunctionStructurePointerTypeImportsHeaderAndRegeneratesSource) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const std::array<std::string_view, 1> pdb_targets{"snapshot_damage"};
    ASSERT_TRUE(ensure_snapshot_functions_analyzed(pdb_targets)) << analysis_error_;
    const auto snapshot = service().handle("workspace/load", object({}));
    const auto function_id = function_id_for_export("snapshot_damage");
    const auto function = std::ranges::find_if(snapshot.at("functions").array(), [&](const auto& candidate) {
        return candidate.at("id").string() == function_id;
    });
    ASSERT_NE(function, snapshot.at("functions").array().end()) << "entity pointer function is not projected";
    const auto original_block_count = function->at("blockCount").integer();
    ASSERT_GT(original_block_count, 0);
    const auto function_name = function->at("name").string();
    /// Reads the canonical parameter type after each durable edit so source publication can be compared with SQLite.
    const auto canonical_parameter_type = [&service = service(), &function_id](std::size_t ordinal) {
        const auto metadata = service.handle("function/get", object({{"functionId", function_id}}));
        const auto& parameters = metadata.at("prototype").at("parameters").array();
        if (ordinal >= parameters.size())
            throw std::runtime_error("Canonical function prototype is missing an edited parameter");
        return parameters[ordinal].at("typeId").string();
    };
    // This regression edits one prototype, so queue only its function and avoid unrelated project-wide work.
    const auto initial_materialization =
        service().handle("source/refreshEntity", object({{"entityId", function_id}}));
    const auto source_relative =
        std::ranges::find_if(initial_materialization.at("invalidatedFiles").array(), [](const auto& path) {
            return std::filesystem::path(path.string()).extension() == ".cpp";
        });
    ASSERT_NE(source_relative, initial_materialization.at("invalidatedFiles").array().end())
        << "damage source file was not invalidated";
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto source_relative_path = std::filesystem::path(source_relative->string());
    const auto source_path = project_root_ / "recode" / source_relative_path;
    /// Reads the regenerated damage function for each mutation assertion.
    const auto read_source = [&source_path]() {
        std::ifstream file(source_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated entity source: " + source_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };

    /// Extracts a parameter declaration from the generated prototype, throwing when its source mapping is
    /// malformed.
    const auto parameter_declaration = [&function_name](const std::string& source, std::string_view parameter_name) {
        const auto signature_start = source.find(function_name + "(");
        if (signature_start == std::string::npos)
            throw std::runtime_error("Generated entity source has no function signature");
        const auto open = source.find('(', signature_start);
        const auto close = source.find(')', open);
        const auto name = source.find(parameter_name, open + 1U);
        if (close == std::string::npos || name == std::string::npos || name >= close)
            throw std::runtime_error("Generated entity signature is missing parameter: " + std::string(parameter_name));
        const auto comma = source.rfind(',', name);
        auto begin = comma != std::string::npos && comma > open ? comma + 1U : open + 1U;
        while (begin < name && (source[begin] == ' ' || source[begin] == '\t'))
            ++begin;
        auto end = name;
        while (end > begin && (source[end - 1U] == ' ' || source[end - 1U] == '\t'))
            --end;
        return source.substr(begin, end - begin) + std::string(parameter_name);
    };

    const auto original_source = read_source();
    const auto original_param_1 = parameter_declaration(original_source, "param_1");
    const auto parameter_2_id = function_id + ".parameter.1";
    recode::observability::telemetry::SpanCaptureScope captured_parameter_type;
    const auto first_parameter_2_type = service().handle(
        "source/setSymbolType", object({{"symbolId", parameter_2_id},
                                         {"targetKind", "parameter"},
                                         {"ownerTypeId", function_id},
                                         {"newTypeId", "type.uint64"}}));
    EXPECT_EQ(std::ranges::count_if(captured_parameter_type.spans(), [](const auto& span) {
                  return span.name == "source.tree";
              }),
              0U);
    EXPECT_EQ(std::ranges::count_if(captured_parameter_type.spans(), [](const auto& span) {
                  return span.name == "rpc.types.function_mutation_response";
              }),
              1U);
    const auto function_refresh = std::ranges::find_if(captured_parameter_type.spans(), [](const auto& span) {
        return span.name == "rpc.model.function_snapshot.refresh";
    });
    ASSERT_NE(function_refresh, captured_parameter_type.spans().end());
    const auto reused_blocks = std::ranges::find_if(function_refresh->attributes, [](const auto& field) {
        return field.key == "recode.rpc.model.reused_basic_block_count";
    });
    ASSERT_NE(reused_blocks, function_refresh->attributes.end());
    ASSERT_TRUE(std::holds_alternative<std::int64_t>(reused_blocks->value));
    EXPECT_EQ(std::get<std::int64_t>(reused_blocks->value), original_block_count);
    EXPECT_EQ(std::ranges::count_if(captured_parameter_type.spans(), [](const auto& span) {
                  return span.name == "projection.listing.compatibility_materialize";
              }),
              0U);
    EXPECT_EQ(first_parameter_2_type.at("entityId").string(), parameter_2_id);
    EXPECT_TRUE(first_parameter_2_type.at("changedFiles").array().empty());
    ASSERT_EQ(first_parameter_2_type.at("invalidatedFiles").array().size(), 2U);
    static_cast<void>(wait_for_function_source_files(function_id));
    EXPECT_EQ(canonical_parameter_type(1U), "type.uint64");
    const auto first_typed_source = read_source();
    EXPECT_NE(first_typed_source.find("uint64_t param_2"), std::string::npos) << first_typed_source;
    EXPECT_EQ(parameter_declaration(first_typed_source, "param_1"), original_param_1) << first_typed_source;

    const auto second_parameter_2_type =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_2_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.uint32"}}));
    EXPECT_EQ(second_parameter_2_type.at("entityId").string(), parameter_2_id);
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(wait_for_function_source_files(function_id));
    EXPECT_EQ(canonical_parameter_type(1U), "type.uint32");
    const auto second_typed_source = read_source();
    EXPECT_NE(second_typed_source.find("uint32_t param_2"), std::string::npos) << second_typed_source;
    EXPECT_EQ(parameter_declaration(second_typed_source, "param_1"), original_param_1) << second_typed_source;

    const auto structure = object({
        {"id", "type.rpc.damage.ped"},
        {"name", "Ped"},
        {"kind", "struct"},
        {"size", std::int64_t{32}},
        {"alignment", std::int64_t{8}},
        {"fields", JsonValue{JsonValue::Array{object({{"id", "field.rpc.damage.ped.18"},
                                                      {"name", "field_0x18"},
                                                      {"typeId", "type.uint32"},
                                                      {"offset", std::int64_t{24}},
                                                      {"length", std::int64_t{4}},
                                                      {"ordinal", std::int64_t{0}}})}}},
    });
    static_cast<void>(service().handle("type/create", object({{"type", structure}})));
    static_cast<void>(
        service().handle("type/create", object({{"type", object({{"id", "type.rpc.damage.ped.pointer"},
                                                                 {"name", "PedPtr"},
                                                                 {"kind", "pointer"},
                                                                 {"size", std::int64_t{8}},
                                                                 {"alignment", std::int64_t{8}},
                                                                 {"targetTypeId", "type.rpc.damage.ped"}})}})));
    constexpr std::string_view damage_header_path{"types/rpc-damage-ped.h"};
    for (const auto type_id : {std::string_view{"type.rpc.damage.ped"},
                               std::string_view{"type.rpc.damage.ped.pointer"}})
        static_cast<void>(service().handle(
            "source/entity/location/set",
            object({{"entityKind", "type"}, {"entityId", std::string{type_id}},
                    {"role", "declaration"}, {"relativePath", std::string{damage_header_path}}})));

    const auto parameter_id = function_id + ".parameter.0";
    const auto assigned =
        service().handle("source/setSymbolType", object({{"symbolId", parameter_id},
                                                         {"targetKind", "parameter"},
                                                         {"ownerTypeId", function_id},
                                                         {"newTypeId", "type.rpc.damage.ped.pointer"}}));
    EXPECT_EQ(assigned.at("entityId").string(), parameter_id);
    EXPECT_EQ(canonical_parameter_type(0U), "type.rpc.damage.ped.pointer");
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto typed_source = read_source();
    EXPECT_NE(typed_source.find("field_0x18"), std::string::npos) << typed_source;
    EXPECT_NE(typed_source.find("uint32_t param_2"), std::string::npos) << typed_source;
    const std::string type_include = "#include \"types/rpc-damage-ped.h\"";
    const std::string primitives_include = "#include \"types/builtins.h\"";
    // The implementation is self-contained for body-only operations; its paired declaration header also carries
    // these dependencies for standalone signature navigation and compilation.
    EXPECT_NE(typed_source.find(type_include), std::string::npos) << typed_source;
    EXPECT_NE(typed_source.find(primitives_include), std::string::npos) << typed_source;
    auto function_header_path = source_relative_path;
    function_header_path.replace_extension(".h");
    const auto function_header_include = std::format("#include \"{}\"", function_header_path.generic_string());
    EXPECT_NE(typed_source.find(function_header_include), std::string::npos) << typed_source;

    auto header_path = source_path;
    header_path.replace_extension(".h");
    std::ifstream header_file(header_path, std::ios::binary);
    ASSERT_TRUE(header_file) << "Unable to read generated damage header: " << header_path;
    std::ostringstream header_content;
    header_content << header_file.rdbuf();
    header_file.close();
    EXPECT_NE(header_content.str().find(type_include), std::string::npos) << header_content.str();
    EXPECT_NE(header_content.str().find(primitives_include), std::string::npos) << header_content.str();
    const auto type_path = project_root_ / "recode" / "types" / "rpc-damage-ped.h";
    std::ifstream type_file(type_path, std::ios::binary);
    ASSERT_TRUE(type_file) << "Unable to read generated custom type header: " << type_path;
    const std::string type_content((std::istreambuf_iterator<char>(type_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_content.find(primitives_include), std::string::npos) << type_content;
    EXPECT_NE(type_content.find("uint32_t field_0x18;"), std::string::npos) << type_content;
    type_file.close();

    const auto function_map = source_map_when_ready(
        service(), object({{"documentPath", source_path.string()}}), function_id);
    // Generated tokens preserve function identity plus return and parameter type owners in readonly files.
    const auto function_name_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id;
    });
    ASSERT_NE(function_name_entry, function_map.at("entries").array().end())
        << "generated function definition did not map its own name";
    const auto resolved_function = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", source_path.string()},
                           {"line", function_name_entry->at("range").at("startLine")},
                           {"character", function_name_entry->at("range").at("startCharacter")}}),
        function_id);
    ASSERT_FALSE(resolved_function.is_null());
    EXPECT_EQ(resolved_function.at("entityType").string(), "function");
    EXPECT_EQ(resolved_function.at("entityId").string(), function_id);
    const auto return_type_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("ownerTypeId") != nullptr && entry.at("ownerTypeId").string() == function_id &&
               entry.find("fieldId") == nullptr && entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(return_type_entry, function_map.at("entries").array().end())
        << "generated function source did not map its return type";
    const auto resolved_return_type = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", source_path.string()},
                           {"line", return_type_entry->at("range").at("startLine")},
                           {"character", return_type_entry->at("range").at("startCharacter")}}),
        function_id);
    ASSERT_FALSE(resolved_return_type.is_null());
    EXPECT_EQ(resolved_return_type.at("editTarget").string(), "type");
    EXPECT_EQ(resolved_return_type.at("ownerTypeId").string(), function_id);
    const auto parameter_type_entry = std::ranges::find_if(function_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("fieldId") != nullptr && entry.at("fieldId").string() == parameter_2_id &&
               entry.at("editTarget").string() == "type";
    });
    ASSERT_NE(parameter_type_entry, function_map.at("entries").array().end())
        << "generated function source did not map its parameter type";
    EXPECT_EQ(parameter_type_entry->at("typeId").string(), "type.uint32");

    const auto header_map = source_map_when_ready(
        service(), object({{"documentPath", header_path.string()}}), function_id);
    EXPECT_TRUE(std::ranges::any_of(header_map.at("entries").array(), [&](const auto& entry) {
        return entry.at("entityType").string() == "function" && entry.at("entityId").string() == function_id;
    }));
    EXPECT_TRUE(std::ranges::any_of(header_map.at("entries").array(), [&](const auto& entry) {
        return entry.find("ownerTypeId") != nullptr && entry.at("ownerTypeId").string() == function_id &&
               entry.at("editTarget").string() == "type";
    }));
    const auto previous_return_type_source_run_id = latest_function_source_run_id(function_id);
    recode::observability::telemetry::SpanCaptureScope captured_materialization;
    const auto return_type_assigned = service().handle("source/setSymbolType", object({{"symbolId", function_id},
                                                                                       {"targetKind", "return-type"},
                                                                                       {"ownerTypeId", function_id},
                                                                                       {"newTypeId", "type.uint32"}}));
    EXPECT_EQ(return_type_assigned.at("entityId").string(), function_id);
    EXPECT_EQ(canonical_parameter_type(0U), "type.rpc.damage.ped.pointer");
    static_cast<void>(wait_for_function_source_task_after(function_id, previous_return_type_source_run_id));
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    // Preserve the selected return type while accepting the imported calling convention in the declaration.
    const auto has_typed_signature = [&](std::string_view source_text) {
        const auto name_offset = source_text.find(function_name + "(");
        if (name_offset == std::string_view::npos)
            return false;
        const auto line_start = source_text.rfind('\n', name_offset);
        const auto declaration_start = line_start == std::string_view::npos ? 0U : line_start + 1U;
        return source_text.substr(declaration_start, name_offset - declaration_start).find("uint32_t") !=
               std::string_view::npos;
    };
    EXPECT_TRUE(has_typed_signature(read_source())) << read_source();
    std::ifstream changed_header_file(header_path, std::ios::binary);
    ASSERT_TRUE(changed_header_file) << "Unable to read generated damage header: " << header_path;
    const std::string changed_header((std::istreambuf_iterator<char>(changed_header_file)),
                                     std::istreambuf_iterator<char>());
    changed_header_file.close();
    EXPECT_TRUE(has_typed_signature(changed_header)) << changed_header;

    recode::observability::telemetry::SpanCaptureScope captured_member_mapping;
    const auto updated_function_map = source_map_when_ready(
        service(), object({{"documentPath", source_path.string()}}), function_id);
    const auto member_mapping_span = std::ranges::find(captured_member_mapping.spans(),
                                                        "source.function.member_access_map",
                                                        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(member_mapping_span, captured_member_mapping.spans().end())
        << "member-map service diagnostic span was not emitted";
    const auto persisted_field_map_span = std::ranges::find(
        captured_member_mapping.spans(), "source.map.function.persisted_field_map",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    ASSERT_NE(persisted_field_map_span, captured_member_mapping.spans().end())
        << "persisted function field-map diagnostic span was not emitted";
    const auto span_count = [&](std::string_view key) -> std::int64_t {
        const auto attribute = std::ranges::find_if(member_mapping_span->attributes,
                                                     [key](const auto& value) { return value.key == key; });
        return attribute == member_mapping_span->attributes.end() ||
                       !std::holds_alternative<std::int64_t>(attribute->value)
                   ? -1
                   : std::get<std::int64_t>(attribute->value);
    };
    SCOPED_TRACE(std::format("member map: variables={}, markup_fields={}, varnode_types={}, type_lookups={}, "
                             "resolved_types={}, mapped_fields={}, source_bytes={}, search_start={}, "
                             "variable_source_matches={}, arrows={}",
                             span_count("recode.source.function.member_variable_count"),
                             span_count("recode.source.function.markup_field_count"),
                             span_count("recode.source.function.varnode_type_count"),
                             span_count("recode.source.function.type_lookup_count"),
                             span_count("recode.source.function.type_lookup_result_count"),
                             span_count("recode.source.function.mapped_field_count"),
                             span_count("recode.source.function.source_bytes"),
                             span_count("recode.source.function.search_start"),
                             span_count("recode.source.function.member_variable_source_match_count"),
                             span_count("recode.source.function.member_access_operator_count")));
    const auto persisted_field_count = std::ranges::find_if(
        persisted_field_map_span->attributes, [](const auto& value) {
            return value.key == "recode.source.map.persisted_field_entry_count";
        });
    const auto merged_field_count = std::ranges::find_if(
        persisted_field_map_span->attributes, [](const auto& value) {
            return value.key == "recode.source.map.merged_field_entry_count";
        });
    const auto persisted_total_entry_count = std::ranges::find_if(
        persisted_field_map_span->attributes, [](const auto& value) {
            return value.key == "recode.source.map.persisted_total_entry_count";
        });
    const auto persisted_file_generation = std::ranges::find_if(
        persisted_field_map_span->attributes, [](const auto& value) {
            return value.key == "recode.source.map.persisted_file_generation";
        });
    const auto int_attribute = [](const auto& attributes, const auto& selected) -> std::int64_t {
        return selected == attributes.end() || !std::holds_alternative<std::int64_t>(selected->value)
                   ? -1
                   : std::get<std::int64_t>(selected->value);
    };
    SCOPED_TRACE(std::format("persisted field map: stored={}, merged={}, total={}, generation={}",
                             persisted_field_count == persisted_field_map_span->attributes.end()
                                 ? -1
                                 : std::get<std::int64_t>(persisted_field_count->value),
                             merged_field_count == persisted_field_map_span->attributes.end()
                                 ? -1
                                 : std::get<std::int64_t>(merged_field_count->value),
                             int_attribute(persisted_field_map_span->attributes, persisted_total_entry_count),
                             int_attribute(persisted_field_map_span->attributes, persisted_file_generation)));
    const auto implementation_materialize_span = std::ranges::find(
        captured_materialization.spans(), "source.function.implementation.materialize",
        &recode::observability::telemetry::CapturedSpanRecord::name);
    std::int64_t materialized_field_count{-1};
    if (implementation_materialize_span != captured_materialization.spans().end()) {
        const auto count = std::ranges::find_if(implementation_materialize_span->attributes,
                                                [](const auto& value) {
                                                    return value.key ==
                                                           "recode.source.file.materialized_field_map_entry_count";
                                                });
        if (count != implementation_materialize_span->attributes.end() &&
            std::holds_alternative<std::int64_t>(count->value))
            materialized_field_count = std::get<std::int64_t>(count->value);
    }
    SCOPED_TRACE(implementation_materialize_span == captured_materialization.spans().end()
                     ? "implementation materialization diagnostic span was not captured"
                     : std::format("materialized field-map count: {}", materialized_field_count));
    const auto mapped_field_source_offset = typed_source.find("field_0x18");
    SCOPED_TRACE(mapped_field_source_offset == std::string::npos
                     ? "generated source has no field_0x18 spelling"
                     : std::format("generated field context: {}",
                                   typed_source.substr(mapped_field_source_offset > 48U
                                                           ? mapped_field_source_offset - 48U
                                                           : 0U,
                                                       std::min<std::size_t>(typed_source.size() -
                                                                                 (mapped_field_source_offset > 48U
                                                                                      ? mapped_field_source_offset - 48U
                                                                                      : 0U),
                                                                             128U))));
    const auto field_entry = std::ranges::find_if(updated_function_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.rpc.damage.ped.18";
    });
    ASSERT_NE(field_entry, updated_function_map.at("entries").array().end())
        << "generated function source did not map its structure field occurrence: "
        << updated_function_map.stringify();
    const auto field_symbol = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", source_path.string()},
                           {"line", field_entry->at("range").at("startLine")},
                           {"character", field_entry->at("range").at("startCharacter")}}),
        function_id);
    ASSERT_FALSE(field_symbol.is_null());
    EXPECT_EQ(field_symbol.at("entityType").string(), "field");
    EXPECT_EQ(field_symbol.at("fieldId").string(), "field.rpc.damage.ped.18");

    const auto previous_function_source_run_id = latest_function_source_run_id(function_id);
    const auto renamed = service().handle("source/renameSymbol",
                                          object({{"symbolId", "field.rpc.damage.ped.18"},
                                                  {"ownerTypeId", "type.rpc.damage.ped"},
                                                  {"newName", "index"}}));
    EXPECT_EQ(renamed.at("entityId").string(), "field.rpc.damage.ped.18");
    static_cast<void>(wait_for_function_source_task_after(function_id, previous_function_source_run_id));
    // Ensure publication sees the renamed type after the dependency invalidation task has completed.
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_function_source_files(function_id));
    const auto rename_deadline = std::chrono::steady_clock::now() + std::chrono::seconds{10};
    std::string renamed_source;
    do {
        renamed_source = read_source();
        if (renamed_source.find("index") != std::string::npos)
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds{25});
    } while (std::chrono::steady_clock::now() < rename_deadline);
    EXPECT_NE(renamed_source.find("index"), std::string::npos) << renamed_source;
    EXPECT_EQ(renamed_source.find("field_0x18"), std::string::npos) << renamed_source;
    EXPECT_NE(renamed_source.find("uint32_t param_2"), std::string::npos) << renamed_source;
    const auto renamed_function_map = source_map_when_ready(
        service(), object({{"documentPath", source_path.string()}}), function_id);
    const auto renamed_field_entry = std::ranges::find_if(renamed_function_map.at("entries").array(), [](const auto& entry) {
        return entry.at("entityType").string() == "field" && entry.at("entityId").string() == "field.rpc.damage.ped.18";
    });
    ASSERT_NE(renamed_field_entry, renamed_function_map.at("entries").array().end())
        << "renamed generated field no longer has a source-map entry: " << renamed_function_map.stringify();
    EXPECT_EQ(renamed_field_entry->at("name").string(), "index");
    const auto renamed_field_symbol = source_resolve_symbol_when_ready(
        service(), object({{"documentPath", source_path.string()},
                           {"line", renamed_field_entry->at("range").at("startLine")},
                           {"character", renamed_field_entry->at("range").at("startCharacter")}}),
        function_id);
    ASSERT_FALSE(renamed_field_symbol.is_null());
    EXPECT_EQ(renamed_field_symbol.at("fieldId").string(), "field.rpc.damage.ped.18");
}

/// Verifies the default packet-control bitfield seed maps through RPC onto the fixture mutator and renders named
/// accesses.
TEST_F(BackendServiceIntegrationTest, BitFieldPointerTypeRendersFixtureReadsAndWrites) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    const auto workspace = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& candidate) {
        return candidate.at("name").string() == "update_packet_control_flags";
    });
    ASSERT_NE(function, workspace.at("functions").array().end())
        << "The compiled PE is missing its packet-control bitfield mutator";
    const auto function_id = function->at("id").string();
    const auto source_tree = wait_for_generated_source_tree();
    const auto source_file = std::ranges::find_if(source_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "implementation" && source_file_has_member(candidate, "function", function_id, "definition");
    });
    ASSERT_NE(source_file, source_tree.at("files").array().end())
        << "The packet-control mutator source file is not generated";
    /// Reads the fixture function's regenerated C++ after its RPC prototype changes.
    const auto read_source = [](const std::filesystem::path& source_path) {
        std::ifstream file(source_path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated bitfield mutator source: " + source_path.string());
        std::ostringstream content;
        content << file.rdbuf();
        return content.str();
    };

    /// Confirms that the fresh-project seed preserves the fixture's exact storage and bit ranges over the RPC DTO.
    const auto seeded_type = service().handle("type/get", object({{"typeId", "type.packet_control_flags"}}));
    ASSERT_EQ(seeded_type.at("name").string(), "PacketControlFlags");
    ASSERT_EQ(seeded_type.at("fields").array().size(), 4U);
    for (const auto [index, bit_offset, bit_size] :
         {std::tuple<std::size_t, std::int64_t, std::int64_t>{0U, 0, 1}, {1U, 1, 3}, {2U, 4, 4}, {3U, 8, 8}}) {
        EXPECT_EQ(seeded_type.at("fields").array()[index].at("bitOffset").integer(), bit_offset);
        EXPECT_EQ(seeded_type.at("fields").array()[index].at("bitSize").integer(), bit_size);
    }
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", "type.rpc.bitfield.packet-control-pointer"},
                                                {"name", "PacketControlFlagsPtr"},
                                                {"kind", "pointer"},
                                                {"size", std::int64_t{8}},
                                                {"alignment", std::int64_t{8}},
                                                {"targetTypeId", "type.packet_control_flags"}})}})));
    static_cast<void>(service().handle(
        "source/entity/location/set",
        object({{"entityKind", "type"}, {"entityId", "type.rpc.bitfield.packet-control-pointer"},
                {"role", "declaration"}, {"relativePath", "types/test_analyzers_integration.h"}})));
    const auto source_refreshes_before_mutation = service().handle(
        "taskQueue/list", object({{"taskKind", "source_refresh"}, {"status", "all"}, {"limit", std::int64_t{100}}}));
    std::int64_t previous_source_refresh_task_id{};
    for (const auto& task : source_refreshes_before_mutation.at("tasks").array())
        if (task.at("taskName").string() == "Refresh changed source dependencies" &&
            task.at("taskId").integer() > previous_source_refresh_task_id)
            previous_source_refresh_task_id = task.at("taskId").integer();
    const JsonValue::Array parameters{
        object({{"id", "flags"},
                {"name", "flags"},
                {"typeId", "type.rpc.bitfield.packet-control-pointer"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "mode"}, {"name", "mode"}, {"typeId", "type.uint4"}, {"ordinal", std::int64_t{1}}}),
        object(
            {{"id", "retry-count"}, {"name", "retry_count"}, {"typeId", "type.uint4"}, {"ordinal", std::int64_t{2}}}),
    };
    const auto assigned = service().handle("function/prototype/set",
                                           object({{"functionId", function_id},
                                                   {"prototype", object({{"returnTypeId", "type.uint4"},
                                                                         {"callingConvention", "unknown"},
                                                                         {"compilerSpecId", "windows"},
                                                                         {"varargs", false},
                                                                         {"noReturn", false},
                                                                         {"inline", false},
                                                                         {"thisCall", false},
                                                                         {"parameters", JsonValue{parameters}}})}}));
    EXPECT_EQ(assigned.at("entityId").string(), function_id);

    // Prototype changes can queue decompilation and source publication independently. First wait for the updated
    // decompiler artifact, then explicitly request the function's source refresh and wait for that exact publication
    // before reading the current source-tree path.
    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    static_cast<void>(wait_for_latest_source_refresh(service(), std::chrono::seconds{180},
                                                     previous_source_refresh_task_id));
    const auto refreshed_source_tree = wait_for_function_source_files(function_id);
    const auto refreshed_source_file = std::ranges::find_if(
        refreshed_source_tree.at("files").array(), [&](const auto& candidate) {
            return candidate.at("kind").string() == "implementation" &&
                   source_file_has_member(candidate, "function", function_id, "definition");
        });
    ASSERT_NE(refreshed_source_file, refreshed_source_tree.at("files").array().end())
        << "The refreshed packet-control mutator implementation is not generated";
    const auto decompiled_source =
        read_source(std::filesystem::path{refreshed_source_file->at("absolutePath").string()});
    for (const auto field_name : {"flags->enabled", "flags->mode", "flags->retry_count", "flags->payload_class"})
        EXPECT_NE(decompiled_source.find(field_name), std::string::npos) << decompiled_source;
    EXPECT_EQ(decompiled_source.find("flags.payload_class"), std::string::npos) << decompiled_source;
    const auto type_path =
        std::filesystem::path(source_tree.at("rootPath").string()) / "types" / "test_analyzers_integration.h";
    std::ifstream type_file(type_path, std::ios::binary);
    ASSERT_TRUE(type_file) << "Unable to read generated bitfield type header: " << type_path;
    const std::string type_header((std::istreambuf_iterator<char>(type_file)), std::istreambuf_iterator<char>());
    EXPECT_NE(type_header.find("std::uint32_t enabled : 1;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("std::uint32_t mode : 3;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("std::uint32_t retry_count : 4;"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("std::uint32_t payload_class : 8;"), std::string::npos) << type_header;
}

/// Verifies the real analyzer fixture structures are available in their own generated header and can type a function
/// parameter through runtime RPC.
TEST_F(BackendServiceIntegrationTest, AnalyzerFixtureStructuresAreSeededAndAssignable) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;

    /// Reads the durable marker to ensure the test-only opt-in survives later folder activation.
    /// @return Complete marker text for the currently open fixture project.
    const auto read_project_marker = [] {
        std::ifstream marker(project_root_ / ".recode" / "project.json", std::ios::binary);
        if (!marker)
            throw std::runtime_error("Unable to read the explicit analyzer fixture project marker");
        return std::string{std::istreambuf_iterator<char>(marker), std::istreambuf_iterator<char>()};
    };
    EXPECT_NE(read_project_marker().find("\"fixtureProfile\":\"test-analyzers-integration\""),
              std::string::npos);

    const auto source_files = service().handle(
        "source/file/search", object({{"pathPrefix", "types/test_analyzers_integration.h"},
                                      {"kind", "header"}, {"limit", std::int64_t{10}}}));
    const auto integration_file = std::ranges::find_if(source_files.at("files").array(), [](const auto& candidate) {
        return candidate.at("relativePath").string() == "types/test_analyzers_integration.h";
    });
    ASSERT_NE(integration_file, source_files.at("files").array().end())
        << "The analyzer fixture source header was not in the generic file catalog";
    const auto integration_layout = service().handle(
        "source/file/get", object({{"fileId", integration_file->at("fileId")}}));
    EXPECT_TRUE(source_file_has_member(integration_layout, "type", "type.packet_control_flags", "declaration"));

    /// Checks a seeded type's source name, ABI size/alignment, and ordered byte offsets through the RPC descriptor.
    const auto verify_type = [&](std::string_view type_id, std::string_view name, std::int64_t size,
                                 std::int64_t alignment, std::initializer_list<std::int64_t> expected_offsets) {
        const auto detail = service().handle("type/get", object({{"typeId", std::string{type_id}}}));
        EXPECT_EQ(detail.at("name").string(), name);
        EXPECT_EQ(detail.at("size").integer(), size);
        EXPECT_EQ(detail.at("alignment").integer(), alignment);
        ASSERT_EQ(detail.at("fields").array().size(), expected_offsets.size());
        auto expected_offset = expected_offsets.begin();
        for (const auto& field : detail.at("fields").array()) {
            EXPECT_EQ(field.at("offset").integer(), *expected_offset);
            ++expected_offset;
        }
    };
    verify_type("type.integration.engine_config", "EngineConfig", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.calculator", "Calculator", 1, 1, {});
    verify_type("type.integration.entity", "Entity", 24, 8, {0, 8, 16});
    verify_type("type.integration.vehicle", "Vehicle", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.ped", "Ped", 32, 8, {0, 8, 16, 24});
    verify_type("type.integration.player", "EnginePlayer", 32, 8, {0, 8, 16, 24, 28});
    verify_type("type.integration.asset", "Asset", 16, 8, {0, 8});
    verify_type("type.integration.texture_asset", "TextureAsset", 24, 8, {0, 8, 16, 20});
    verify_type("type.integration.script_asset", "ScriptAsset", 24, 8, {0, 8, 16});

    const auto entity_pointer = service().handle("type/get", object({{"typeId", "type.integration.entity_pointer"}}));
    EXPECT_EQ(entity_pointer.at("kind").string(), "pointer");
    EXPECT_EQ(entity_pointer.at("targetTypeId").string(), "type.integration.entity");

    const auto source_tree = wait_for_generated_source_tree();
    const auto source_root = std::filesystem::path(source_tree.at("rootPath").string());
    /// Reads one generated header and returns its complete text so both moved and retained files can be checked.
    const auto read_generated_header = [](const std::filesystem::path& path) {
        std::ifstream file(path, std::ios::binary);
        if (!file)
            throw std::runtime_error("Unable to read generated type header: " + path.string());
        return std::string{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
    };
    const auto integration_header = read_generated_header(source_root / "types" / "test_analyzers_integration.h");
    for (const auto type_id :
         {"type.integration.engine_config", "type.integration.calculator", "type.integration.entity",
          "type.integration.vehicle", "type.integration.ped", "type.integration.player", "type.integration.asset",
          "type.integration.texture_asset", "type.integration.script_asset", "type.packet_control_flags"})
        EXPECT_NE(integration_header.find("// <recode-type id=\"" + std::string{type_id} + "\">"), std::string::npos)
            << integration_header;
    for (const auto type_id :
         {"type.integration.char_pointer", "type.integration.int_pointer", "type.integration.vtable_pointer",
          "type.integration.entity_pointer", "type.integration.vehicle_pointer", "type.integration.ped_pointer",
          "type.integration.player_pointer", "type.integration.asset_pointer", "type.integration.texture_asset_pointer",
          "type.integration.script_asset_pointer"})
        EXPECT_EQ(integration_header.find("<recode-type id=\"" + std::string{type_id} + "\">"), std::string::npos)
            << integration_header;
    const auto player_header = read_generated_header(source_root / "types" / "player.h");
    EXPECT_NE(player_header.find("// <recode-type id=\"type.player\">"), std::string::npos) << player_header;
    EXPECT_EQ(player_header.find("PacketControlFlags"), std::string::npos) << player_header;

    const auto workspace = service().handle("workspace/load", object({}));
    const auto function = std::ranges::find_if(workspace.at("functions").array(), [](const auto& candidate) {
        return candidate.at("name").string() == "update_entity_pointer";
    });
    ASSERT_NE(function, workspace.at("functions").array().end())
        << "The compiled PE is missing its entity pointer fixture function";
    const auto function_id = function->at("id").string();
    const JsonValue::Array parameters{
        object({{"id", "entity"},
                {"name", "entity"},
                {"typeId", "type.integration.entity_pointer"},
                {"ordinal", std::int64_t{0}}}),
        object({{"id", "tick"}, {"name", "tick"}, {"typeId", "type.int4"}, {"ordinal", std::int64_t{1}}}),
    };
    const auto assigned = service().handle("function/prototype/set",
                                           object({{"functionId", function_id},
                                                   {"prototype", object({{"returnTypeId", "type.int4"},
                                                                         {"callingConvention", "unknown"},
                                                                         {"compilerSpecId", "windows"},
                                                                         {"varargs", false},
                                                                         {"noReturn", false},
                                                                         {"inline", false},
                                                                         {"thisCall", false},
                                                                         {"parameters", JsonValue{parameters}}})}}));
    EXPECT_EQ(assigned.at("entityId").string(), function_id);

    static_cast<void>(decompiler_get_when_ready(service(), function_id));
    // Prototype mutation invalidates the owning files; explicitly request their source refresh and wait for the
    // function-specific publication before reading the declaration header.
    static_cast<void>(service().handle("source/refreshEntity", object({{"entityId", function_id}})));
    const auto updated_tree = wait_for_function_source_files(function_id);
    const auto function_header = std::ranges::find_if(updated_tree.at("files").array(), [&](const auto& candidate) {
        return candidate.at("kind").string() == "header" && source_file_has_member(candidate, "function", function_id, "declaration");
    });
    ASSERT_NE(function_header, updated_tree.at("files").array().end())
        << "The entity pointer function header was not regenerated";
    const auto function_source = read_generated_header(function_header->at("absolutePath").string());
    EXPECT_NE(function_source.find("#include \"types/test_analyzers_integration.h\""), std::string::npos)
        << function_source;
    EXPECT_NE(function_source.find("Entity* entity"), std::string::npos) << function_source;
}
} // namespace
} // namespace recode::runtime::rpc::tests
