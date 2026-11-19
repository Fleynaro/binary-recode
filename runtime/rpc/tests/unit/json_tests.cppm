module;

#include <gtest/gtest.h>

export module recode.runtime.rpc.tests.json;

import recode.runtime.rpc.json;
import std;

namespace recode::runtime::rpc::tests {
namespace {

using recode::runtime::rpc::JsonValue;

/// Verifies response adapters can safely rewrite nested worker identities while absent keys remain absent.
TEST(JsonValueTests, MutableFindProvidesAnExistingMemberForNestedResponseRemapping) {
    JsonValue response{JsonValue::Object{{"session", JsonValue::Object{{"sessionId", "worker-1"}}}}};

    auto* session = response.find("session");
    ASSERT_NE(session, nullptr);
    auto* session_id = session->find("sessionId");
    ASSERT_NE(session_id, nullptr);
    *session_id = "public-1";

    EXPECT_EQ(response.at("session").at("sessionId").string(), "public-1");
    EXPECT_EQ(response.find("missing"), nullptr);
}

/// Verifies a required-member failure identifies the missing JSON key instead of exposing map implementation text.
TEST(JsonValueTests, MissingRequiredMemberNamesTheMissingKey) {
    const JsonValue response{JsonValue::Object{{"present", true}}};
    try {
        static_cast<void>(response.at("missing"));
        FAIL() << "A required member lookup must throw when the key is absent";
    } catch (const std::out_of_range& error) {
        EXPECT_NE(std::string_view{error.what()}.find("missing"), std::string_view::npos);
    }
}

/// Verifies migration payload validation accepts one complete object while avoiding construction of a result DOM.
/// Valid nested JSON must remain valid, but arrays, scalars, malformed objects, and trailing documents are rejected.
TEST(JsonValueTests, ValidatesObjectDocumentsWithoutAcceptingOtherRootsOrTrailingText) {
    EXPECT_TRUE(JsonValue::is_valid_object(" {\"program\":{\"name\":\"sample\"},\"items\":[1,true,null]} \n"));
    EXPECT_FALSE(JsonValue::is_valid_object("[]"));
    EXPECT_FALSE(JsonValue::is_valid_object("42"));
    EXPECT_FALSE(JsonValue::is_valid_object("{\"program\":}"));
    EXPECT_FALSE(JsonValue::is_valid_object("{} {}"));
}

} // namespace
} // namespace recode::runtime::rpc::tests
