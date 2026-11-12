// Module purpose: Covers framed server notifications and the production backend process wire contract.
// Each case exercises the real BackendService dispatcher with the shared fixture and checked-in test inputs.
module;

#include <gtest/gtest.h>
#ifdef _WIN32
#include <windows.h>
#endif

export module recode.runtime.rpc.backend_service.transport_integration_tests;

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
import recode.patch;
import recode.patch.snapshot_test_runtime;
import recode.test_report_snapshots;
import std;

namespace recode::runtime::rpc::tests {
namespace {
/// Verifies framed dispatch, request correlation, and source-change notification publication for real mutations.
TEST_F(BackendServiceIntegrationTest, FramedServerCorrelatesMutationAndNotification) {
    ASSERT_TRUE(ensure_analyzed()) << analysis_error_;
    constexpr std::string_view type_id{"type.rpc.framed-notification"};
    static_cast<void>(service().handle(
        "type/create", object({{"type", object({{"id", std::string{type_id}}, {"name", "RpcFramedNotification"},
                                                {"kind", "struct"}, {"size", std::int64_t{4}},
                                                {"alignment", std::int64_t{4}}})}})));
    const auto request_body = object({{"jsonrpc", "2.0"},
                                      {"id", std::int64_t{71}},
                                      {"method", "source/entity/location/set"},
                                      {"params", object({{"entityKind", "type"}, {"entityId", std::string{type_id}},
                                                         {"role", "declaration"},
                                                         {"relativePath", "types/rpc-framed.h"}})}});
    const auto body = request_body.stringify();
    std::ostringstream framed;
    framed << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    std::istringstream input{framed.str()};
    std::ostringstream output;
    std::ostringstream diagnostics;
    Transport transport{input, output, diagnostics};
    Server server{transport,
                  [&](std::string_view method, const JsonValue& params) { return service().handle(method, params); }};
    server.set_write_completed_hook([&](std::string_view method, const JsonValue& result) {
        if (method == "source/entity/location/set")
            server.notify("source/changed", object({{"changedFiles", result.at("changedFiles")},
                                                    {"removedFiles", result.at("removedFiles")},
                                                    {"invalidatedFiles", result.at("invalidatedFiles")},
                                                    {"sourceVersion", result.at("sourceVersion")}}));
    });
    EXPECT_EQ(server.run(), 0);
    const auto output_text = output.str();
    EXPECT_TRUE(output_text.starts_with("Content-Length: "));
    EXPECT_NE(output_text.find("\"id\":71"), std::string::npos);
    EXPECT_NE(output_text.find("\"method\":\"source/changed\""), std::string::npos);
    EXPECT_TRUE(diagnostics.str().empty());
}

/// Verifies the production backend executable, exact frame lengths, response IDs, and stderr/stdout separation.
TEST_F(BackendServiceIntegrationTest, ProductionBackendFramesRequests) {
    const auto process_root = project_root_ / "rpc-process-project";
    const auto input_path = process_root / "rpc-process-input.txt";
    const auto output_path = process_root / "rpc-process-output.txt";
    const auto diagnostics_path = process_root / "rpc-process-diagnostics.txt";
    std::error_code error;
    std::filesystem::remove_all(process_root, error);
    std::filesystem::create_directories(process_root, error);
    ASSERT_FALSE(error) << "Unable to create process project root: " << error.message();
    std::filesystem::remove(input_path, error);
    std::filesystem::remove(output_path, error);
    std::filesystem::remove(diagnostics_path, error);

    std::ostringstream input;
    const auto append_request = [&](std::int64_t id, std::string_view method, JsonValue params) {
        const auto body =
            object({{"jsonrpc", "2.0"}, {"id", id}, {"method", std::string(method)}, {"params", std::move(params)}})
                .stringify();
        input << "Content-Length: " << body.size() << "\r\n\r\n" << body;
    };
    // ProductionBackend dispatches frames concurrently, so pipelined requests must not depend on order.
    append_request(1, "workspace/load", object({}));
    append_request(2, "analysis/catalog", object({}));
    append_request(3, "missing/method", object({}));
    {
        std::ofstream input_file(input_path, std::ios::binary | std::ios::trunc);
        ASSERT_TRUE(input_file) << "Unable to create process input: " << input_path;
        input_file << input.str();
    }
    const auto process_command = shell_path(std::filesystem::path(RECODE_RUNTIME_RPC_BACKEND_PATH)) + " < " +
                                 shell_path(input_path) + " > " + shell_path(output_path) + " 2> " +
                                 shell_path(diagnostics_path);
    const auto command = "cmd.exe /d /s /c " + shell_path(process_command);
    ASSERT_EQ(std::system(command.c_str()), 0) << "Process command: " << command;
    std::ifstream output_file(output_path, std::ios::binary);
    ASSERT_TRUE(output_file) << "Unable to read process output: " << output_path;
    std::ostringstream output;
    output << output_file.rdbuf();
    std::ifstream diagnostics_file(diagnostics_path, std::ios::binary);
    ASSERT_TRUE(diagnostics_file) << "Unable to read process diagnostics: " << diagnostics_path;
    std::ostringstream diagnostics;
    diagnostics << diagnostics_file.rdbuf();
    const auto messages = parse_framed_output(output.str());
    ASSERT_GE(messages.size(), 3U);
    const auto response_for = [&](std::int64_t id) {
        return std::ranges::find_if(messages, [&](const auto& message) {
            const auto message_id = message.find("id");
            return message_id != nullptr && message_id->integer() == id;
        });
    };
    const auto workspace_response = response_for(1);
    const auto catalog_response = response_for(2);
    const auto error_response = response_for(3);
    ASSERT_NE(workspace_response, messages.end());
    ASSERT_NE(catalog_response, messages.end());
    ASSERT_NE(error_response, messages.end());
    ASSERT_TRUE(workspace_response->find("result") != nullptr) << workspace_response->stringify();
    EXPECT_TRUE(workspace_response->at("result").is_object());
    EXPECT_EQ(workspace_response->at("result").at("image").at("imageId").string(), "no-image");
    ASSERT_TRUE(catalog_response->find("result") != nullptr) << catalog_response->stringify();
    ASSERT_TRUE(catalog_response->at("result").is_array());
    EXPECT_GE(catalog_response->at("result").array().size(), 2U);
    ASSERT_TRUE(error_response->find("error") != nullptr) << error_response->stringify();
    EXPECT_TRUE(error_response->at("error").is_object());
    EXPECT_EQ(error_response->at("error").at("code").integer(), -32601);
    const auto diagnostic_text = diagnostics.str();
    // Telemetry owns bounded stderr summaries during process shutdown; RPC diagnostics and frames must stay separate.
    EXPECT_EQ(diagnostic_text.find("[backend]"), std::string::npos) << diagnostic_text;
    EXPECT_EQ(diagnostic_text.find("Content-Length:"), std::string::npos) << diagnostic_text;
    EXPECT_EQ(diagnostic_text.find("\"jsonrpc\""), std::string::npos) << diagnostic_text;
    std::istringstream diagnostic_lines{diagnostic_text};
    std::string diagnostic_line;
    while (std::getline(diagnostic_lines, diagnostic_line)) {
        EXPECT_TRUE(diagnostic_line.starts_with("ReCode telemetry provider phase=") ||
                    diagnostic_line.starts_with("OpenTelemetry SDK warning/error "))
            << diagnostic_line;
    }
    output_file.close();
    diagnostics_file.close();

    std::filesystem::remove(input_path, error);
    std::filesystem::remove(output_path, error);
    std::filesystem::remove(diagnostics_path, error);
    std::filesystem::remove_all(process_root, error);
    ASSERT_FALSE(error) << "Unable to clean production process fixture: " << error.message();
}
} // namespace
} // namespace recode::runtime::rpc::tests
