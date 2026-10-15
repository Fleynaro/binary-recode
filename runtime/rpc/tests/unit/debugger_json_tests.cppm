// Module purpose: Protects portable debugger DTO shapes and JSON Unicode, duplicate-key, numeric-boundary, and container-alias behavior.
// It checks stable serialization values independently of the framed transport and server dispatch layer.
module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.debugger_json;

import recode.runtime.rpc.tests;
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
} // namespace
} // namespace recode::runtime::rpc::tests
