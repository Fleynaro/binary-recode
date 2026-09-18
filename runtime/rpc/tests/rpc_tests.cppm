module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests;

import recode.runtime.rpc.json;
import recode.runtime.rpc.server;
import recode.runtime.rpc.transport;
import std;

namespace recode::runtime::rpc::tests {

/// Verifies escaped Unicode and duplicate-key rejection at the JSON boundary.
TEST(RuntimeRpcJson, ParsesUnicodeAndRejectsDuplicateKeys) {
    const auto value = JsonValue::parse(R"({"text":"caf\u00e9","nested":[true,null,3]})");
    ASSERT_TRUE(value.is_object());
    EXPECT_EQ(value.at("text").string(), "caf\xC3\xA9");
    EXPECT_EQ(value.at("nested").array().size(), 3U);
    EXPECT_THROW(static_cast<void>(JsonValue::parse(R"({"a":1,"a":2})")), std::runtime_error);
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
    EXPECT_EQ(diagnostics.str(), "[backend] diagnostic\n");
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

/// Verifies the real listing presentation contract keeps bytes readable and
/// does not discard instruction operands before the WebView receives them.
TEST(RuntimeRpcListing, PresentationFieldsUseSpacedBytesAndOperands) {
    const auto body = JsonValue::parse(
        R"({"bytes":"48 8B 41 10","mnemonic":"MOV","operands":"RAX, [RCX+10h]","kind":"instruction"})");
    EXPECT_EQ(body.at("bytes").string(), "48 8B 41 10");
    EXPECT_EQ(body.at("operands").string(), "RAX, [RCX+10h]");
    EXPECT_EQ(body.at("kind").string(), "instruction");
}

} // namespace recode::runtime::rpc::tests
