// Module purpose: Keep malformed diagnostic-snapshot input checks independent from the larger cancellation and
// compact-container codec modules while preserving strict rejection of invalid JSON schema shapes.
module;

#include <gtest/gtest.h>

export module recode.service.class_recovery.snapshot_input_validation_tests;

import std;
import recode.core.diagnostics;
import recode.service.class_recovery;
import recode.service.global_dfg;

namespace recode::services::class_recovery::snapshot_input_validation_tests {

using recode::core::DiagnosticCode;

/// Rejects duplicate schema properties, incorrect table types, and truncated input before rows can escape.
/// @post Every malformed document returns a typed invalid-argument diagnostic without partial reconstruction.
TEST(ClassRecoverySnapshotCodec, RejectsDuplicatePropertiesWrongTypesAndTruncatedDocuments) {
    auto global_dfg = recode::services::global_dfg::make_global_dfg_service();
    auto semantic_service = recode::services::class_recovery::make_class_recovery_service();
    const auto model = semantic_service->build(*global_dfg, "snapshot-codec-malformed-input-v1");
    ASSERT_TRUE(model) << model.error().message;
    const auto encoded = semantic_service->encode_snapshot(**model);
    ASSERT_TRUE(encoded) << encoded.error().message;

    auto duplicate_property = *encoded;
    ASSERT_FALSE(duplicate_property.empty());
    duplicate_property.insert(1U, "\"model_id\":\"shadow\",");
    const auto duplicate_result = semantic_service->decode_snapshot(duplicate_property);
    ASSERT_FALSE(duplicate_result);
    EXPECT_EQ(duplicate_result.error().code, DiagnosticCode::invalid_argument);

    auto wrong_table_type = *encoded;
    const auto empty_function_table = wrong_table_type.find("\"functions\":[]");
    ASSERT_NE(empty_function_table, std::string::npos)
        << "The empty-program fixture should encode a recognized empty function table.";
    wrong_table_type.replace(empty_function_table, std::string_view{"\"functions\":[]"}.size(),
                             "\"functions\":false");
    const auto wrong_type_result = semantic_service->decode_snapshot(wrong_table_type);
    ASSERT_FALSE(wrong_type_result);
    EXPECT_EQ(wrong_type_result.error().code, DiagnosticCode::invalid_argument);

    auto truncated = *encoded;
    ASSERT_FALSE(truncated.empty());
    truncated.pop_back();
    const auto truncated_result = semantic_service->decode_snapshot(truncated);
    ASSERT_FALSE(truncated_result);
    EXPECT_EQ(truncated_result.error().code, DiagnosticCode::invalid_argument);
}

} // namespace recode::services::class_recovery::snapshot_input_validation_tests
