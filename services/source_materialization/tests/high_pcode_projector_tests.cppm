// Module purpose: Verifies bounded High-Pcode labels, reverse-use lists, and display projections.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.high_pcode_projector;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace source = recode::services::source_materialization;

TEST(SourceMaterializationHighPcode, ProjectsStableValueLabelsUsesAndOperationDisplays) {
    core::Decompilation decompilation;
    decompilation.varnode_provenance = {
        {.create_index = 4U, .space = "register", .offset = 0x08U, .high_variable_name = "argument"},
        {.create_index = 5U, .space = "unique", .offset = 0x90U, .defining_op = 3U,
         .high_variable_name = "temporary"},
        {.create_index = 6U, .space = "const", .offset = 0x2AU},
        {.create_index = 7U, .space = "register", .offset = 0x18U},
    };
    decompilation.pcode_provenance = {
        {.sequence = 3U, .opcode = "INT_ADD", .output_varnode = 5U, .input_varnodes = {4U, 6U, 4U}},
        {.sequence = 4U, .opcode = "CALL", .input_varnodes = {99U}},
    };

    const auto projected = source::HighPcodeProjector::project({.decompilation = decompilation});

    ASSERT_TRUE(projected.has_value());
    ASSERT_EQ(projected->values.size(), 4U);
    EXPECT_EQ(core::source_materialization_high_pcode_value_id(4U), "vn.4");
    EXPECT_EQ(projected->values[0].label, "argument");
    EXPECT_EQ(projected->values[0].kind, "parameter");
    EXPECT_EQ(projected->values[0].uses_offset, 0U);
    EXPECT_EQ(projected->values[0].uses_count, 2U);
    EXPECT_EQ(projected->values[1].label, "temporary_5");
    EXPECT_EQ(projected->values[1].kind, "temporary");
    EXPECT_EQ(projected->values[1].uses_count, 0U);
    EXPECT_EQ(projected->values[2].label, "0x2A");
    EXPECT_EQ(projected->values[2].kind, "constant");
    EXPECT_EQ(projected->values[2].uses_offset, 2U);
    EXPECT_EQ(projected->values[2].uses_count, 1U);
    EXPECT_EQ(projected->uses, (std::vector<std::uint64_t>{3U, 3U, 3U}));
    EXPECT_EQ(projected->values[3].label, "RBX");

    ASSERT_EQ(projected->operations.size(), 2U);
    EXPECT_EQ(core::source_materialization_high_pcode_operation_id(3U), "op.3");
    EXPECT_EQ(projected->operations[0].category, "arithmetic");
    EXPECT_EQ(projected->operations[0].display, "INT_ADD argument, 0x2A, argument -> temporary_5");
    EXPECT_EQ(projected->operations[1].category, "call");
    EXPECT_EQ(projected->operations[1].display, "CALL vn.99");
}

TEST(SourceMaterializationHighPcode, CollectsOnlyUniformNamedPointerStrideAndDirectAccessFacts) {
    core::Decompilation decompilation;
    decompilation.varnode_provenance = {
        {.create_index = 1U, .space = "register", .size = 8U, .high_variable_name = "buffer"},
        {.create_index = 2U, .space = "const", .offset = 1U, .size = 8U},
        {.create_index = 3U, .space = "const", .offset = 8U, .size = 8U},
        {.create_index = 4U, .space = "const", .offset = 0U, .size = 8U},
        {.create_index = 5U, .space = "unique", .size = 8U},
    };
    decompilation.pcode_provenance = {
        {.sequence = 1U, .opcode = "+", .output_varnode = 6U, .input_varnodes = {1U, 2U, 3U}},
        {.sequence = 2U, .opcode = "store", .input_varnodes = {4U, 1U, 5U}},
    };

    const auto facts = core::source_materialization_opaque_pointer_facts(decompilation);

    ASSERT_EQ(facts.size(), 1U);
    EXPECT_EQ(facts.front().name, "buffer");
    EXPECT_EQ(facts.front().pointer_stride, 8U);
    EXPECT_EQ(facts.front().direct_access_width, 8U);
}

TEST(SourceMaterializationHighPcode, ClearsConflictingPointerStrideAndDirectAccessWidths) {
    core::Decompilation decompilation;
    decompilation.varnode_provenance = {
        {.create_index = 1U, .space = "register", .size = 8U, .high_variable_name = "buffer"},
        {.create_index = 2U, .space = "const", .offset = 1U, .size = 8U},
        {.create_index = 3U, .space = "const", .offset = 4U, .size = 8U},
        {.create_index = 4U, .space = "const", .offset = 8U, .size = 8U},
        {.create_index = 5U, .space = "const", .offset = 0U, .size = 8U},
        {.create_index = 6U, .space = "unique", .size = 4U},
        {.create_index = 7U, .space = "unique", .size = 8U},
    };
    decompilation.pcode_provenance = {
        {.sequence = 1U, .opcode = "+", .output_varnode = 8U, .input_varnodes = {1U, 2U, 3U}},
        {.sequence = 2U, .opcode = "+", .output_varnode = 9U, .input_varnodes = {1U, 2U, 4U}},
        {.sequence = 3U, .opcode = "store", .input_varnodes = {5U, 1U, 6U}},
        {.sequence = 4U, .opcode = "store", .input_varnodes = {5U, 1U, 7U}},
    };

    const auto facts = core::source_materialization_opaque_pointer_facts(decompilation);

    ASSERT_EQ(facts.size(), 1U);
    EXPECT_EQ(facts.front().pointer_stride, 0U);
    EXPECT_EQ(facts.front().direct_access_width, 0U);
}

TEST(SourceMaterializationHighPcode, EnforcesInputAndRelationshipBudgets) {
    core::Decompilation decompilation;
    decompilation.varnode_provenance.push_back({.create_index = 1U, .space = "unique"});
    decompilation.pcode_provenance.push_back(
        {.sequence = 1U, .opcode = "COPY", .input_varnodes = {1U, 1U}});

    EXPECT_FALSE(source::HighPcodeProjector::project(
                     {.decompilation = decompilation, .maximum_varnodes = 0U})
                     .has_value());
    EXPECT_FALSE(source::HighPcodeProjector::project(
                     {.decompilation = decompilation, .maximum_operand_references = 1U})
                     .has_value());
    EXPECT_FALSE(source::HighPcodeProjector::project(
                     {.decompilation = decompilation, .maximum_output_bytes = 1U})
                     .has_value());
}

TEST(SourceMaterializationHighPcode, RejectsDuplicateNativeVarnodeIdentities) {
    core::Decompilation decompilation;
    decompilation.varnode_provenance = {
        {.create_index = 7U, .space = "register"},
        {.create_index = 7U, .space = "unique"},
    };

    const auto projected = source::HighPcodeProjector::project({.decompilation = decompilation});

    ASSERT_FALSE(projected.has_value());
    EXPECT_EQ(projected.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationHighPcode, HonorsCooperativeCancellation) {
    core::Decompilation decompilation;
    std::stop_source cancellation;
    cancellation.request_stop();

    const auto projected = source::HighPcodeProjector::project(
        {.decompilation = decompilation}, cancellation.get_token());

    ASSERT_FALSE(projected.has_value());
    EXPECT_EQ(projected.error().code, core::DiagnosticCode::cancelled);
}

} // namespace recode::services::source_materialization::tests
