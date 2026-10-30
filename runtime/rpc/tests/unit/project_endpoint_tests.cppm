// Module purpose: This module verifies project status and lifecycle behavior exposed by project RPC endpoints.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.project_endpoints;

import recode.runtime.rpc.json;
import recode.runtime.rpc.protocol.error;
import recode.runtime.rpc.service.project;
import std;

namespace recode::runtime::rpc::tests {

namespace service = recode::runtime::rpc::service;
using recode::runtime::rpc::JsonValue;
using recode::runtime::rpc::RpcError;

/// Verifies closed/open lifecycle DTOs and the workspace snapshot's established field names and defaults.
TEST(RuntimeRpcProjectEndpoints, MapsLifecycleAndWorkspaceSnapshots) {
    const auto closed = service::ProjectRpcService::status({});
    EXPECT_EQ(closed.at("state").string(), "closed");
    EXPECT_EQ(closed.at("analysisStatus").string(), "not-analyzed");
    EXPECT_EQ(closed.find("project"), nullptr);

    const service::ProjectStatusSnapshot project{
        true, true, "p-1", "Example", "C:/work", "C:/input.exe", "x86:LE:64:default", "windows"};
    const auto opened = service::ProjectRpcService::status(project);
    EXPECT_EQ(opened.at("state").string(), "open");
    EXPECT_EQ(opened.at("analysisStatus").string(), "ready");
    EXPECT_EQ(opened.at("project").at("analysisComplete").boolean(), true);
    EXPECT_EQ(opened.at("project").at("binaryPath").string(), "C:/input.exe");

    const service::WorkspaceSnapshot workspace{project,  "image-1",     "Example", "x86:LE:64:default",
                                               "0x1000", "0x140000000", "0x1FFF",  JsonValue::Array{JsonValue{"fn-1"}}};
    const auto loaded = service::ProjectRpcService::workspace_load(workspace);
    EXPECT_EQ(loaded.at("image").at("imageId").string(), "image-1");
    EXPECT_EQ(loaded.at("image").at("imageEnd").string(), "0x1FFF");
    EXPECT_EQ(loaded.at("functions").array().size(), 1U);
    EXPECT_EQ(loaded.at("project").at("state").string(), "open");
    EXPECT_EQ(service::ProjectRpcService::workspace_load({}).at("image").at("name").string(), "workspace");
}

/// Verifies project creation and workspace initialization validate input before invoking lifecycle callbacks.
TEST(RuntimeRpcProjectEndpoints, ValidatesAndRunsLifecycleCallbacks) {
    const auto descriptor = JsonValue::Object{{"id", "p-1"}};
    const JsonValue params{JsonValue::Object{{"project", descriptor}}};
    service::ProjectStatusSnapshot project{};
    int opens = 0;
    int tree_reads = 0;
    service::ProjectRpcContext context{
        .project_open = false,
        .current_project = [&] { return project; },
        .current_workspace = [](std::size_t, std::size_t) { return service::WorkspaceSnapshot{}; },
        .open_project =
            [&](const JsonValue&) {
                ++opens;
                project.open = true;
            },
        .close_project = [] {},
        .take_cleanup_error = [] { return std::string{}; },
        .source_tree =
            [&] {
                ++tree_reads;
                return JsonValue::Object{{"files", JsonValue::Array{}}};
            },
    };

    const auto created = service::ProjectRpcService::create(params, context);
    EXPECT_EQ(created.at("state").string(), "open");
    EXPECT_EQ(opens, 1);
    context.project_open = true;
    const auto initialized = service::ProjectRpcService::workspace_initialize(params, context);
    EXPECT_EQ(initialized.at("files").array().size(), 0U);
    EXPECT_EQ(tree_reads, 1);

    const JsonValue invalid{JsonValue::Object{{"project", "invalid"}}};
    try {
        static_cast<void>(service::ProjectRpcService::workspace_initialize(invalid, context));
        FAIL() << "Expected invalid project descriptor to be rejected";
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), -32602);
    }
    EXPECT_EQ(opens, 1);
    EXPECT_THROW(static_cast<void>(service::ProjectRpcService::create(JsonValue::Object{}, context)), RpcError);
}

/// Verifies close reports cleanup failures only after invoking the project shutdown callback.
TEST(RuntimeRpcProjectEndpoints, ClosesProjectAndPropagatesCleanupFailure) {
    bool closed = false;
    const service::ProjectRpcContext context{
        .project_open = true,
        .current_project = [&] { return service::ProjectStatusSnapshot{!closed}; },
        .current_workspace = [](std::size_t, std::size_t) { return service::WorkspaceSnapshot{}; },
        .open_project = [](const JsonValue&) {},
        .close_project = [&] { closed = true; },
        .take_cleanup_error = [] { return std::string{"Unable to remove generated files"}; },
        .source_tree = [] { return JsonValue{}; },
    };
    try {
        static_cast<void>(service::ProjectRpcService::close(context));
        FAIL() << "Expected cleanup failure to be reported";
    } catch (const RpcError& error) {
        EXPECT_EQ(error.code(), -32001);
        EXPECT_NE(std::string(error.what()).find("generated files"), std::string::npos);
    }
    EXPECT_TRUE(closed);
}

} // namespace recode::runtime::rpc::tests
