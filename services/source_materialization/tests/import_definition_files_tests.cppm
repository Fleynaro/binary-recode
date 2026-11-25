// Module purpose: Verifies deterministic DLL grouping and safe Windows DEF output for imported function records.
// These checks protect the pure formatter used by runtime after project migration or analysis.
module;
#include <gtest/gtest.h>

export module recode.services.source_materialization.import_definition_files_tests;

import recode.services.source_materialization.import_definition_files;
import std;

namespace recode::services::source_materialization::tests {

/// Ensures repeated functions for one DLL produce one file and one occurrence per export.
TEST(ImportDefinitionFiles, GroupsUniqueExportsByLibrary) {
    const std::array functions{
        ImportedFunctionExport{"KERNEL32_DLL", "WriteFile"},
        ImportedFunctionExport{"KERNEL32.DLL", "ReadFile"},
        ImportedFunctionExport{"KERNEL32_DLL", "WriteFile"},
        ImportedFunctionExport{"USER32.DLL", "MessageBoxW"},
    };

    const auto result = render_import_definition_files(functions);

    ASSERT_TRUE(result);
    ASSERT_EQ(result->size(), 2U);
    EXPECT_EQ(result->at(0).relative_path.generic_string(), "libs/kernel32.def");
    EXPECT_EQ(result->at(0).content,
              "LIBRARY \"kernel32.dll\"\n\nEXPORTS\n    ReadFile\n    WriteFile\n");
    EXPECT_EQ(result->at(1).relative_path.generic_string(), "libs/user32.def");
    EXPECT_EQ(result->at(1).content, "LIBRARY \"user32.dll\"\n\nEXPORTS\n    MessageBoxW\n");
}

/// Rejects export names that could inject additional DEF directives.
TEST(ImportDefinitionFiles, RejectsUnsafeNames) {
    const std::array functions{ImportedFunctionExport{"KERNEL32_DLL", "WriteFile\nEVIL"}};

    const auto result = render_import_definition_files(functions);

    ASSERT_FALSE(result);
    EXPECT_NE(result.error().find("unsafe"), std::string::npos);
}

} // namespace recode::services::source_materialization::tests
