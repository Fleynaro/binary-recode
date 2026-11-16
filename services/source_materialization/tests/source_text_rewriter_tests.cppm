// Module purpose: Verifies source-service local declaration lookup and type replacement on generated C++ text.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.source_text_rewriter;

import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace source = recode::services::source_materialization;

TEST(SourceMaterializationTextRewrite, RewritesStableNativeTypeIdsToSourceTypes) {
    std::string text =
        "void lookup() { auto value = (type.pdb.primitive.void_pointer)address; }\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_id_spellings(text));
    EXPECT_NE(text.find("(void_t*)address"), std::string::npos) << text;
    EXPECT_EQ(text.find("type.pdb.primitive.void_pointer"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsStandaloneCStylePointerAssignmentsForCpp) {
    std::string text =
        "void f() {\n"
        "    void_t* raw;\n"
        "    int1* bytes;\n"
        "    ulong64 value;\n"
        "    bytes = raw;\n"
        "    value = bytes;\n"
        "    if (bytes == raw) { value = 1; }\n"
        "    int4 declaration_initializer = 0;\n"
        "    for (; bytes = raw; value = value) {}\n"
        "    // bytes = raw;\n"
        "    const char* literal = \"bytes = raw;\";\n"
        "}\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_c_assignment_conversions(text, 4096U));
    EXPECT_NE(text.find("bytes = recode_materialized_assignment_detail::convert<"
                        "::std::remove_reference_t<decltype(bytes)>>(raw);"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("value = recode_materialized_assignment_detail::convert<"
                        "::std::remove_reference_t<decltype(value)>>(bytes);"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("if (bytes == raw) { value = 1; }"), std::string::npos) << text;
    EXPECT_NE(text.find("int4 declaration_initializer = 0;"), std::string::npos) << text;
    EXPECT_NE(text.find("for (; bytes = raw; value = value) {}"), std::string::npos) << text;
    EXPECT_NE(text.find("// bytes = raw;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"bytes = raw;\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsErasedIndirectCallsToTypedVariadicShim) {
    std::string text =
        "void f() {\n"
        "    void_t* callback;\n"
        "    int4 result;\n"
        "    result = (*callback)(1, nested(2));\n"
        "    (*callback)();\n"
        "    int4 initialized = (*callback)(3);\n"
        "    return (*callback)();\n"
        "    // (*callback)(4);\n"
        "    const char* note = \"(*callback)(5)\";\n"
        "}\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_indirect_unknown_calls(text, 4096U));
    EXPECT_NE(text.find("invoke_unknown<decltype(result)>(callback, 1, nested(2))"), std::string::npos) << text;
    EXPECT_NE(text.find("invoke_unknown<void>(callback)"), std::string::npos) << text;
    EXPECT_NE(text.find("invoke_unknown<decltype(initialized)>(callback, 3)"), std::string::npos) << text;
    EXPECT_NE(text.find("return (*callback)();"), std::string::npos) << text;
    EXPECT_NE(text.find("// (*callback)(4);"), std::string::npos) << text;
    EXPECT_NE(text.find("\"(*callback)(5)\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, MapsReservedNativeTypeSpellingsToEmittedNames) {
    const std::vector<std::pair<std::string, std::string>> spellings{
        {"__crt_cached_ptd_host_", "__crt_cached_ptd_host__"},
    };
    std::string text =
        "void f() { __crt_cached_ptd_host_ local; /* __crt_cached_ptd_host_ */ "
        "const char* text = \"__crt_cached_ptd_host_\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_spellings(text, spellings, 4096U));
    EXPECT_NE(text.find("__crt_cached_ptd_host__ local"), std::string::npos) << text;
    EXPECT_NE(text.find("/* __crt_cached_ptd_host_ */"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__crt_cached_ptd_host_\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RewritesQualifiedNativeTypeNamespacesToEmittedNamespaces) {
    core::NamespacePathMappingIndex mappings;
    mappings.current_by_original.emplace("__FrameHandler3", "FrameHandler3_ns");
    mappings.current_by_original.emplace("std", "std_");
    std::string text =
        "__FrameHandler3::TryBlockMap_ stack_value; std::pair___FrameHandler3_iterator pair_value; "
        "/* std::commented */ const char* text = \"std::literal\";";

    auto rewritten = source::SourceTextRewriter::rewrite_namespace_qualified_names_bounded(
        std::move(text), mappings, [](std::string_view name_space) { return std::string{name_space}; }, 4096U);

    ASSERT_TRUE(rewritten);
    EXPECT_NE(rewritten->find("FrameHandler3_ns::TryBlockMap_"), std::string::npos) << *rewritten;
    EXPECT_NE(rewritten->find("std_::pair___FrameHandler3_iterator"), std::string::npos) << *rewritten;
    EXPECT_NE(rewritten->find("/* std::commented */"), std::string::npos) << *rewritten;
    EXPECT_NE(rewritten->find("\"std::literal\""), std::string::npos) << *rewritten;
}

TEST(SourceMaterializationTextRewrite, QualifiesCStyleEnumValuesForScopedCppEnums) {
    const std::vector<std::pair<std::string, std::string>> spellings{
        {"ExceptionContinueSearch", "::_EXCEPTION_DISPOSITION::ExceptionContinueSearch"},
        {"__acrt_heap_lock", "::__acrt_lock_id::__acrt_heap_lock"},
    };
    std::string text =
        "auto disposition = ExceptionContinueSearch; __acrt_unlock(__acrt_heap_lock); "
        "// ExceptionContinueSearch\nconst char* text = \"__acrt_heap_lock\";";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_spellings(text, spellings, 4096U));
    EXPECT_NE(text.find("::_EXCEPTION_DISPOSITION::ExceptionContinueSearch"), std::string::npos) << text;
    EXPECT_NE(text.find("::__acrt_lock_id::__acrt_heap_lock"), std::string::npos) << text;
    EXPECT_NE(text.find("// ExceptionContinueSearch"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__acrt_heap_lock\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, QualifiesKnownMsvcEnumValuesOutsideTheSelectedTypeClosure) {
    std::string text =
        "void f() { __acrt_lock(__acrt_locale_lock); auto status = uninitialized; "
        "auto id = FlsGetValue_id; auto policy = AppPolicyProcessTerminationMethod_ExitProcess; "
        "auto cleanup = _crt_exit_no_cleanup; }\n"
        "// __acrt_locale_lock must remain a comment\n"
        "const char* literal = \"FlsGetValue_id\";\n"
        "void already_scoped() { auto lock = ::__acrt_lock_id::__acrt_locale_lock; }\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_known_msvc_enum_values(text, 4096U));
    EXPECT_NE(text.find("::__acrt_lock_id::__acrt_locale_lock"), std::string::npos) << text;
    EXPECT_NE(text.find("::locale_status::uninitialized"), std::string::npos) << text;
    EXPECT_NE(text.find("::_anon_14174AEA::function_id::FlsGetValue_id"), std::string::npos) << text;
    EXPECT_NE(text.find("::AppPolicyProcessTerminationMethod::AppPolicyProcessTerminationMethod_ExitProcess"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("::_crt_exit_cleanup_mode::_crt_exit_no_cleanup"), std::string::npos) << text;
    EXPECT_NE(text.find("// __acrt_locale_lock must remain a comment"), std::string::npos) << text;
    EXPECT_NE(text.find("\"FlsGetValue_id\""), std::string::npos) << text;
    EXPECT_NE(text.find("auto lock = ::__acrt_lock_id::__acrt_locale_lock;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsCCharacterStringReturnsToRecoveredPointerType) {
    std::string text = "int1* kind() { return \"Ped\"; }\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_c_character_string_returns(text, "int1*"));
    EXPECT_NE(text.find("return reinterpret_cast<int1*>(const_cast<char*>(\"Ped\"));"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, PreservesCommentsAndAdjacentStringLiteralReturns) {
    std::string text = "int1* kind() { // return \"comment\";\n return \"Ve\" \"hicle\"; }\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_c_character_string_returns(text, "int1*"));
    EXPECT_NE(text.find("// return \"comment\";"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<int1*>(const_cast<char*>(\"Ve\" \"hicle\"))"), std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, LeavesUnresolvedImportCallsVisibleAndPreservesOtherText) {
    std::string text =
        "void f() { __imp_GetTickCount(); __imp_pointer; // __imp_CommentedOut()\n"
        "const char* text = \"__imp_StringLiteral()\"; (*__imp_GetCurrentProcessId)(); }\n";

    EXPECT_FALSE(source::SourceTextRewriter::rewrite_imported_function_calls(text));
    EXPECT_NE(text.find("__imp_GetTickCount();"), std::string::npos) << text;
    EXPECT_NE(text.find("(*__imp_GetCurrentProcessId)();"), std::string::npos) << text;
    EXPECT_NE(text.find("__imp_pointer;"), std::string::npos) << text;
    EXPECT_NE(text.find("// __imp_CommentedOut()"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__imp_StringLiteral()\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RewritesVerifiedImportCallsToDirectFunctionNames) {
    std::string text =
        "void f() { __imp_WriteFile(file, buffer, count, written, nullptr); "
        "(*__imp_ReadFile)(file, buffer, count, read, nullptr); "
        "// __imp_WriteFile(fake); const char* s = \"__imp_WriteFile(fake)\"; }\n";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"WriteFile", "WriteFile", "KERNEL32.DLL", "types/libs/kernel32.h"},
        {"ReadFile", "ReadFile", "KERNEL32.DLL", "types/libs/kernel32.h"}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("WriteFile(file, buffer, count, written, nullptr);"), std::string::npos) << text;
    EXPECT_NE(text.find("ReadFile(file, buffer, count, read, nullptr);"), std::string::npos) << text;
    EXPECT_EQ(text.find("recode_materialized_import_detail"), std::string::npos) << text;
    EXPECT_NE(text.find("// __imp_WriteFile(fake)"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__imp_WriteFile(fake)\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, MaterializesHiddenAggregateReturnStorageForValueReturns) {
    std::string text =
        "result_type __cdecl build_result(int value) {\n"
        "  rethidden->error_code = value;\n"
        "  if (value == 0) return rethidden;\n"
        "  return rethidden;\n"
        "}\n";

    EXPECT_TRUE(source::SourceTextRewriter::materialize_hidden_return_storage(
        text, "build_result", "result_type __recode_return_storage"));
    EXPECT_NE(text.find("result_type __recode_return_storage{};\n  auto* rethidden = &__recode_return_storage;"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("if (value == 0) return *rethidden;"), std::string::npos) << text;
    EXPECT_NE(text.find("return *rethidden;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RewritesGhidraByteSubpieceAccessesToPortableExtraction) {
    std::string text =
        "void f() { auto value = buffer[0]._1_1_; auto other = word._1_1_; "
        "// ignored._1_1_\n const char* s = \"text._1_1_\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_byte_subpiece_accesses(text, 4096U));
    EXPECT_NE(text.find("static_cast<::std::uint8_t>((static_cast<::std::uint64_t>(buffer[0]) >> 8U) & 0xffU)"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("static_cast<::std::uint8_t>((static_cast<::std::uint64_t>(word) >> 8U) & 0xffU)"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("// ignored._1_1_"), std::string::npos) << text;
    EXPECT_NE(text.find("\"text._1_1_\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RewritesWiderSubpiecesAsBoundedOffsetReads) {
    std::string text =
        "void f() { auto first = record.first._0_8_; auto field = record.child._18_2_; "
        "auto array_value = values[2]._1_4_; // ignored._0_8_\n"
        "const char* note = \"text._18_2_\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_subpiece_accesses(text, 4096U));
    EXPECT_NE(text.find("recode_materialized_subpiece<0U, 8U>(record.first)"), std::string::npos) << text;
    EXPECT_NE(text.find("recode_materialized_subpiece<18U, 2U>(record.child)"), std::string::npos) << text;
    EXPECT_NE(text.find("recode_materialized_subpiece<1U, 4U>(values[2])"), std::string::npos) << text;
    EXPECT_NE(text.find("// ignored._0_8_"), std::string::npos) << text;
    EXPECT_NE(text.find("\"text._18_2_\""), std::string::npos) << text;
}

/// Lowers generated fallback members to their byte offset because generated layouts represent gaps as padding arrays.
TEST(SourceMaterializationTextRewrite, RewritesRawOffsetMembersWithoutTouchingCommentsOrLiterals) {
    std::string text =
        "void f(Asset* this_ptr) { auto value = *(uint4*)&this_ptr->field_0x8; "
        "this_ptr->field_0x10 = value; // this_ptr->field_0x18\n"
        "const char* note = \"this_ptr->field_0x20\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_offset_members(text, 4096U));
    EXPECT_NE(text.find("*(uint4*)&(*((::std::uint8_t*)(this_ptr) + 8U))"), std::string::npos) << text;
    EXPECT_NE(text.find("(*((::std::uint8_t*)(this_ptr) + 16U)) = value"), std::string::npos) << text;
    EXPECT_NE(text.find("// this_ptr->field_0x18"), std::string::npos) << text;
    EXPECT_NE(text.find("\"this_ptr->field_0x20\""), std::string::npos) << text;
}

/// Keeps a Ghidra fallback spelling when the selected imported type declares that member.
TEST(SourceMaterializationTextRewrite, PreservesDeclaredRawOffsetMemberNames) {
    std::string text = "void f(Ped_* param_1) { param_1->field_0x18 = 3; param_1->field_0x20 = 4; }";
    constexpr std::array<std::string_view, 1> declared_members{"field_0x18"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_offset_members(text, 4096U, declared_members));
    EXPECT_NE(text.find("param_1->field_0x18 = 3"), std::string::npos) << text;
    EXPECT_NE(text.find("(*((::std::uint8_t*)(param_1) + 32U)) = 4"), std::string::npos) << text;
}

/// Makes fixed vector-byte locals assignable while leaving comments, literals, and multidimensional buffers intact.
TEST(SourceMaterializationTextRewrite, WrapsFixedUndefinedByteArraysForVectorAssignments) {
    std::string text =
        "void f() { undefined1 auVar1 [32]; uint8_t bytes[8]; undefined1 (*vector_ptr) [16]; "
        "undefined1 (*array_ptr)[32] = (undefined1 (*)[32])&auVar1; uint8_t (*byte_ptr)[8]; "
        "undefined1 matrix[4][2]; *(undefined8 *)auVar1; *(undefined8 *)*array_ptr; "
        "*(uint4 *)*byte_ptr; "
        "auVar1 = vmovntdq_avx(auVar1); // undefined1 ignored[16];\n"
        "const char* note = \"undefined1 text[16];\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_fixed_undefined1_arrays(text, 4096U));
    EXPECT_NE(text.find("recode_materialized_array<undefined1, 32U> auVar1"), std::string::npos) << text;
    EXPECT_NE(text.find("recode_materialized_array<uint8_t, 8U> bytes"), std::string::npos) << text;
    EXPECT_NE(text.find("recode_materialized_array<undefined1, 16U>* vector_ptr"), std::string::npos) << text;
    EXPECT_NE(text.find("recode_materialized_array<undefined1, 32U>* array_ptr"), std::string::npos) << text;
    EXPECT_NE(text.find("(recode_materialized_array<undefined1, 32U>*) auVar1.data()"), std::string::npos) << text;
    EXPECT_NE(text.find("*(undefined8 *) auVar1.data()"), std::string::npos) << text;
    EXPECT_NE(text.find("*(undefined8 *) (*array_ptr).data()"), std::string::npos) << text;
    EXPECT_NE(text.find("*(uint4 *) (*byte_ptr).data()"), std::string::npos) << text;
    EXPECT_NE(text.find("undefined1 matrix[4][2]"), std::string::npos) << text;
    EXPECT_NE(text.find("// undefined1 ignored[16];"), std::string::npos) << text;
    EXPECT_NE(text.find("\"undefined1 text[16];\""), std::string::npos) << text;
}

/// Preserves exact Ghidra float/double bit patterns while ignoring comments and string literals.
TEST(SourceMaterializationTextRewrite, RewritesGhidraFloatingConstantsToTypedBitCasts) {
    std::string text =
        "void f() { auto f32 = __real_3e800000; auto f64 = __real_3ff0000000000000; "
        "// __real_40000000\n const char* note = \"__real_40000000\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_ghidra_float_constants(text, 4096U));
    EXPECT_NE(text.find("::std::bit_cast<float>(::std::uint32_t{0x3e800000U})"), std::string::npos) << text;
    EXPECT_NE(text.find("::std::bit_cast<double>(::std::uint64_t{0x3ff0000000000000ULL})"), std::string::npos)
        << text;
    EXPECT_NE(text.find("// __real_40000000"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__real_40000000\""), std::string::npos) << text;
}

/// Routes only unqualified square-root calls through the inline materialized helper.
TEST(SourceMaterializationTextRewrite, RewritesUnqualifiedSquareRootCalls) {
    std::string text =
        "void f() { auto a = sqrt(x); auto b = sqrt (y); auto c = ::std::sqrt(z); object.sqrt(w); "
        "// sqrt(comment)\n const char* s = \"sqrt(literal)\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_unqualified_sqrt_calls(text, 4096U));
    EXPECT_NE(text.find("recode_materialized_sqrt(x)"), std::string::npos) << text;
    EXPECT_NE(text.find("recode_materialized_sqrt (y)"), std::string::npos) << text;
    EXPECT_NE(text.find("::std::sqrt(z)"), std::string::npos) << text;
    EXPECT_NE(text.find("object.sqrt(w)"), std::string::npos) << text;
    EXPECT_NE(text.find("// sqrt(comment)"), std::string::npos) << text;
    EXPECT_NE(text.find("\"sqrt(literal)\""), std::string::npos) << text;
}

/// Makes the implicit this pointer an ordinary identifier in emitted free-function definitions.
TEST(SourceMaterializationTextRewrite, MatchesEmittedThisReceiverAndPreservesCommentsOrLiterals) {
    std::string text =
        "void f() { auto value = this; this_->member = value; /* this */ const char* note = \"this_\"; "
        "return value; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_implicit_this_identifier(text, "this_"));
    EXPECT_NE(text.find("auto value = this_"), std::string::npos) << text;
    EXPECT_NE(text.find("this_->member"), std::string::npos) << text;
    EXPECT_NE(text.find("/* this */"), std::string::npos) << text;
    EXPECT_NE(text.find("\"this_\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, NormalizesReceiverAliasesWhenDeclarationEmitsThisUnderscore) {
    std::string text = "void f() { this_ptr->member = this; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_implicit_this_identifier(text));
    EXPECT_NE(text.find("this_->member = this_"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, CastsVerifiedImportArgumentsToMigratedPrototypeTypes) {
    std::string text =
        "void f() { __imp_WriteFile((void_t*)file, make(buffer, size), count, (void_t*)written, 0); }";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"WriteFile", "KERNEL32_DLL::WriteFile", "KERNEL32.DLL", "types/libs/kernel32.h",
         {"HANDLE", "LPCVOID", "DWORD", "LPDWORD", "LPOVERLAPPED"}}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("KERNEL32_DLL::WriteFile((HANDLE)((void_t*)file),(LPCVOID)( make(buffer, size)),"
                        "(DWORD)( count),(LPDWORD)( (void_t*)written),(LPOVERLAPPED)( 0))"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, FindsMultidimensionalArrayDeclarationButNotUseSites) {
    constexpr std::string_view text =
        "void update_state() {\n"
        "    int matrix[2][3] = {};\n"
        "    if (matrix[0][0]) {\n"
        "        return;\n"
        "    }\n"
        "    consume(matrix);\n"
        "}\n";

    const auto declaration = source::SourceTextRewriter::find_local_declaration_range(text, "update_state", "matrix");
    ASSERT_TRUE(declaration.has_value());
    EXPECT_EQ(text.substr(declaration->first, declaration->second - declaration->first), "matrix");

    const auto type_ranges = source::SourceTextRewriter::find_local_declaration_type_ranges(text, "update_state", "matrix");
    ASSERT_EQ(type_ranges.size(), 2U);
    EXPECT_EQ(text.substr(type_ranges[0].first, type_ranges[0].second - type_ranges[0].first), "int");
    EXPECT_EQ(text.substr(type_ranges[1].first, type_ranges[1].second - type_ranges[1].first), "[2][3]");
}

TEST(SourceMaterializationTextRewrite, ReplacesCompleteDeclaratorAndPreservesInitializer) {
    std::string text = "void update_state() {\n    int matrix[2][3] = {};\n}\n";

    ASSERT_TRUE(source::SourceTextRewriter::replace_local_declaration(
        text, "update_state", "matrix", "std::uint8_t matrix[6]"));

    EXPECT_NE(text.find("    std::uint8_t matrix[6] = {};"), std::string::npos);
    EXPECT_EQ(text.find("matrix[2][3]"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, RecognizesPointerToArraySuffix) {
    constexpr std::string_view text = "void update_state() {\n    int (*matrix)[3] = nullptr;\n}\n";

    const auto declaration = source::SourceTextRewriter::find_local_declaration_range(text, "update_state", "matrix");
    ASSERT_TRUE(declaration.has_value());
    const auto type_ranges = source::SourceTextRewriter::find_local_declaration_type_ranges(text, "update_state", "matrix");
    ASSERT_EQ(type_ranges.size(), 2U);
    EXPECT_EQ(text.substr(type_ranges[1].first, type_ranges[1].second - type_ranges[1].first), ")[3]");
}

TEST(SourceMaterializationTextRewrite, RejectsExpressionUseAndMissingFunctionBody) {
    constexpr std::string_view text =
        "void update_state() {\n"
        "    if (counter) {\n"
        "        consume(counter);\n"
        "    }\n"
        "}\n";
    std::string mutable_text{text};

    EXPECT_FALSE(source::SourceTextRewriter::find_local_declaration_range(text, "update_state", "counter").has_value());
    EXPECT_FALSE(source::SourceTextRewriter::find_local_declaration_range(text, "missing", "counter").has_value());
    EXPECT_FALSE(source::SourceTextRewriter::replace_local_declaration(
        mutable_text, "update_state", "missing_local", "std::uint32_t missing_local"));
}

TEST(SourceMaterializationTextRewrite, ReplacesCodeIdentifiersWithoutTouchingStringsOrComments) {
    const auto rewritten = source::SourceTextRewriter::replace_identifier(
        "void f() { old_name(); old_name_extra(); const char* text = \"old_name\"; "
        "/* old_name */ // old_name\n auto raw = R\"tag(old_name)tag\"; }",
        "old_name", "new_name");

    EXPECT_NE(rewritten.find("new_name();"), std::string::npos);
    EXPECT_NE(rewritten.find("old_name_extra();"), std::string::npos);
    EXPECT_NE(rewritten.find("\"old_name\""), std::string::npos);
    EXPECT_NE(rewritten.find("/* old_name */"), std::string::npos);
    EXPECT_NE(rewritten.find("// old_name"), std::string::npos);
    EXPECT_NE(rewritten.find("R\"tag(old_name)tag\""), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, ReconcilesFunctionDeclarationAndPreservesAnnotations) {
    const source::SourceMaterializationService materializer;
    auto rewritten = materializer.rewrite_function_declaration(
        "// recovered declaration\nint * foo(int a)\n\n{\n    return a;\n}\n",
        "std::int32_t* foo(std::int32_t value)", 1024U);

    ASSERT_TRUE(rewritten.has_value());
    EXPECT_TRUE(rewritten->changed);
    EXPECT_NE(rewritten->source.find("// recovered declaration\nstd::int32_t* foo(std::int32_t value)"),
              std::string::npos);
    EXPECT_NE(rewritten->source.find("    return a;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, RewritesOnlyTheFunctionDeclarationInsideNamespaceWrappers) {
    const source::SourceMaterializationService materializer;
    const std::string original =
        "namespace FrameHandler3_ns {\n"
        "// <recode-function id=\"FUN_140006550\">\n"
        "int4 __FrameHandler3::GetRangeOfTrysToCheck(int4 value)\n"
        "{\n"
        "    return value;\n"
        "}\n"
        "} // namespace FrameHandler3_ns\n";

    auto rewritten = materializer.rewrite_function_declaration(
        original, "std::int32_t FrameHandler3_ns::GetRangeOfTrysToCheck(std::int32_t value)", 1024U);

    ASSERT_TRUE(rewritten.has_value());
    ASSERT_TRUE(rewritten->changed);
    EXPECT_NE(rewritten->source.find("namespace FrameHandler3_ns {\n"), std::string::npos)
        << rewritten->source;
    EXPECT_NE(rewritten->source.find("// <recode-function id=\"FUN_140006550\">\n"), std::string::npos)
        << rewritten->source;
    EXPECT_NE(rewritten->source.find(
                  "std::int32_t FrameHandler3_ns::GetRangeOfTrysToCheck(std::int32_t value)"),
              std::string::npos)
        << rewritten->source;
    EXPECT_EQ(rewritten->source.find("int4 __FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos)
        << rewritten->source;
    EXPECT_NE(rewritten->source.find("    return value;\n"), std::string::npos) << rewritten->source;
}

TEST(SourceMaterializationTextRewrite, KeepsWrappedPointerDeclaratorsInsideMultilineFunctionDeclarations) {
    const source::SourceMaterializationService materializer;
    const std::string original =
        "namespace FrameHandler3_ns {\n"
        "// <recode-function id=\"FUN_140006550\">\n"
        "std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator * __cdecl\n"
        "__FrameHandler3::GetRangeOfTrysToCheck\n"
        "          (std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator\n"
        "           *rethidden,__FrameHandler3::TryBlockMap* param_1,int param_2)\n"
        "{\n"
        "    return rehidden;\n"
        "}\n"
        "} // namespace FrameHandler3_ns\n";

    auto rewritten = materializer.rewrite_function_declaration(
        original,
        "std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator * __cdecl "
        "GetRangeOfTrysToCheck(std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator "
        "*rethidden,__FrameHandler3::TryBlockMap* param_1,int param_2)",
        4096U);

    ASSERT_TRUE(rewritten.has_value());
    ASSERT_TRUE(rewritten->changed) << rewritten->source;
    EXPECT_EQ(rewritten->source.find("__FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos)
        << rewritten->source;
    EXPECT_NE(rewritten->source.find("GetRangeOfTrysToCheck(std::pair___FrameHandler3"), std::string::npos)
        << rewritten->source;
    EXPECT_NE(rewritten->source.find("    return rehidden;\n"), std::string::npos) << rewritten->source;
}

TEST(SourceMaterializationTextRewrite, KeepsWhitespaceEquivalentFunctionDeclarationStable) {
    const source::SourceMaterializationService materializer;
    const std::string original = "int* foo ( int value )\n{\n    return value;\n}\n";
    auto rewritten = materializer.rewrite_function_declaration(original, "int * foo(int value)", 1024U);

    ASSERT_TRUE(rewritten.has_value());
    EXPECT_FALSE(rewritten->changed);
    EXPECT_EQ(rewritten->source, original);
}

TEST(SourceMaterializationTextRewrite, EnforcesFunctionDeclarationRewriteByteBudget) {
    const source::SourceMaterializationService materializer;
    auto rewritten = materializer.rewrite_function_declaration("int foo() { return 0; }", "long foo()", 4U);

    ASSERT_FALSE(rewritten.has_value());
    EXPECT_EQ(rewritten.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationTextRewrite, AppliesOrderedFunctionTextEditsAndReportsScopedGlobals) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "int f(int this) { engine::Asset::`vftable'; return this; }";
    request.render_source_namespace = [](std::string_view name_space) {
        return name_space == "engine::Asset" ? std::string{"engine::Asset_"} : std::string{name_space};
    };
    request.edits = {
        {core::SourceMaterializationFunctionTextEditKind::identifier, "this", "this", {}},
        {core::SourceMaterializationFunctionTextEditKind::source_identifier, "this", {}, {}},
        {core::SourceMaterializationFunctionTextEditKind::scoped_msvc_global_names, {}, {}, {}},
    };

    auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value());
    EXPECT_NE(rewritten->source.find("int this_"), std::string::npos);
    EXPECT_NE(rewritten->source.find("return this_;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("engine::Asset_::vftable"), std::string::npos);
    EXPECT_EQ(rewritten->source.find("engine::Asset::vftable"), std::string::npos);
    EXPECT_TRUE(rewritten->has_scoped_msvc_global_names);
}

TEST(SourceMaterializationTextRewrite, AppliesSparseNamespaceRenamesToQualifiedCodeNamesOnly) {
    const source::SourceMaterializationService materializer;
    auto namespace_paths = std::make_shared<core::NamespacePathMappingIndex>();
    namespace_paths->current_by_original.emplace("engine", "eng");

    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void update() {\n"
                     "    engine::Entity* entity = (engine::Ped*)this_;\n"
                     "    engine::Entity::update();\n"
                     "    myengine::Entity untouched;\n"
                     "    const char* text = \"engine::Entity\";\n"
                     "    const char* raw = u8R\"(engine::Ped)\";\n"
                     "    /* engine::Entity */\n"
                     "    // engine::Ped\n"
                     "}\n";
    request.namespace_path_mappings = std::move(namespace_paths);
    request.render_source_namespace = [](std::string_view name_space) { return std::string{name_space}; };
    request.edits.push_back(
        {core::SourceMaterializationFunctionTextEditKind::namespace_qualified_names, {}, {}, {}});

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value());
    EXPECT_NE(rewritten->source.find("eng::Entity* entity = (eng::Ped*)this_;"), std::string::npos)
        << rewritten->source;
    EXPECT_NE(rewritten->source.find("eng::Entity::update();"), std::string::npos) << rewritten->source;
    EXPECT_NE(rewritten->source.find("myengine::Entity untouched;"), std::string::npos) << rewritten->source;
    EXPECT_NE(rewritten->source.find("\"engine::Entity\""), std::string::npos) << rewritten->source;
    EXPECT_NE(rewritten->source.find("u8R\"(engine::Ped)\""), std::string::npos) << rewritten->source;
    EXPECT_NE(rewritten->source.find("/* engine::Entity */"), std::string::npos) << rewritten->source;
    EXPECT_NE(rewritten->source.find("// engine::Ped"), std::string::npos) << rewritten->source;
}

TEST(SourceMaterializationTextRewrite, RejectsFunctionTextRewriteWorkAboveBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "int f() { return 0; }";
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier, "old", "new", {}});
    request.maximum_rewrite_work_bytes = 1U;

    auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_FALSE(rewritten.has_value());
    EXPECT_EQ(rewritten.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationTextRewrite, RejectsRepeatedIdentifierExpansionAboveOutputBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "return a + a + a + a + a + a + a + a;";
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::identifier,
                             "a", std::string(1024U, 'x'), {}});
    request.maximum_source_bytes = 1024U;
    request.maximum_output_bytes = 256U;
    request.maximum_edit_text_bytes = 2048U;

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_FALSE(rewritten.has_value());
    EXPECT_EQ(rewritten.error().code, core::DiagnosticCode::invalid_argument);
    EXPECT_NE(rewritten.error().message.find("output"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, RejectsBudgetsAboveServiceHardLimits) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "int f() { return 0; }";
    request.maximum_output_bytes = 73U * 1024U * 1024U;

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_FALSE(rewritten.has_value());
    EXPECT_EQ(rewritten.error().code, core::DiagnosticCode::invalid_argument);
}

TEST(SourceMaterializationTextRewrite, ContinuesPastMsvcScopedGlobalNames) {
    const auto rewritten = source::SourceTextRewriter::replace_identifier(
        "void f() { *(void**)this = engine::Asset::`vftable'; return this; }", "this", "this_");

    EXPECT_NE(rewritten.find("*(void**)this_ = engine::Asset::`vftable';"), std::string::npos);
    EXPECT_NE(rewritten.find("return this_;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, MatchesAndListsNamespacedFunctionSpellings) {
    core::FunctionSnapshot function;
    function.name = "draw";
    function.namespace_name = "engine::graphics";

    EXPECT_EQ(source::SourceTextRewriter::qualified_function_name(function), "engine::graphics::draw");
    EXPECT_TRUE(source::SourceTextRewriter::function_name_matches("draw", function, "FUN_401000"));
    EXPECT_TRUE(source::SourceTextRewriter::function_name_matches("engine::graphics::draw", function, "FUN_401000"));
    EXPECT_TRUE(source::SourceTextRewriter::function_name_matches("graphics::draw", function, "FUN_401000"));
    EXPECT_TRUE(source::SourceTextRewriter::function_name_matches("FUN_401000", function, "FUN_401000"));
    EXPECT_FALSE(source::SourceTextRewriter::function_name_matches("other::draw", function, "FUN_401000"));

    const auto spellings = source::SourceTextRewriter::function_call_spellings(function, "FUN_401000");
    ASSERT_EQ(spellings.size(), 3U);
    EXPECT_EQ(spellings[0], "engine::graphics::draw");
    EXPECT_EQ(spellings[1], "graphics::draw");
    EXPECT_EQ(spellings[2], "FUN_401000");
}

TEST(SourceMaterializationTextRewrite, QualifiesDirectCallsAndPreservesMembersAndOtherNamespaces) {
    core::FunctionSnapshot callee;
    callee.name = "draw";
    callee.namespace_name = "engine::graphics";
    std::string text =
        "void caller() { draw(); engine::graphics::draw(); obj.draw(); other::draw(); ~draw(); }";
    const auto body_start = text.find('{') + 1U;

    source::SourceTextRewriter::qualify_namespaced_calls(text, body_start, callee);

    EXPECT_EQ(text,
              "void caller() { engine::graphics::draw(); engine::graphics::draw(); obj.draw(); other::draw(); ~draw(); }");
}

TEST(SourceMaterializationTextRewrite, AdaptsMismatchedDirectCallAritiesAndPreservesOtherText) {
    core::FunctionSnapshot callee;
    callee.name = "FUN_14000132C";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.int4"};
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
    };
    callee.signature = std::move(signature);
    std::string text =
        "void caller() {\n"
        "  FUN_14000132c();\n"
        "  FUN_14000132c(param_1);\n"
        "  FUN_14000132c(param_1, param_2);\n"
        "  object.FUN_14000132c();\n"
        "  // FUN_14000132c();\n"
        "  auto spelling = \"FUN_14000132c()\";\n"
        "}";
    const auto body_start = text.find('{') + 1U;

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body_start, callee, "FUN_14000132C"));
    EXPECT_NE(text.find("recode_call::invoke(&FUN_14000132c);"), std::string::npos) << text;
    EXPECT_NE(text.find("recode_call::invoke(&FUN_14000132c, param_1);"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("FUN_14000132c(param_1, param_2);"), std::string::npos) << text;
    EXPECT_NE(text.find("object.FUN_14000132c();"), std::string::npos) << text;
    EXPECT_NE(text.find("// FUN_14000132c();"), std::string::npos) << text;
    EXPECT_NE(text.find("\"FUN_14000132c()\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, CountsExplicitReceiverForThiscallArity) {
    core::FunctionSnapshot callee;
    callee.name = "operator_lambda";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
        core::FunctionParameter{.name = "param_3", .type = core::DataTypeId{"type.int4"}, .ordinal = 2U},
    };
    signature.this_call = true;
    callee.signature = std::move(signature);
    std::string text =
        "void caller() { guarded::operator_lambda(receiver, param_1, param_2, param_3); }";
    const auto body_start = text.find('{') + 1U;

    EXPECT_FALSE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body_start, callee, "operator_lambda"));
    EXPECT_NE(text.find("guarded::operator_lambda(receiver, param_1, param_2, param_3)"), std::string::npos)
        << text;
    EXPECT_EQ(text.find("recode_call::invoke"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsLineBrokenQualifiedCallsWithoutRetainingScopePrefix) {
    core::FunctionSnapshot callee;
    callee.name = "operator_lambda";
    callee.namespace_name = "guarded";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
    };
    callee.signature = std::move(signature);
    std::string text = "void caller() { guarded::\n operator_lambda(receiver, param_1, param_2); }";
    const auto body_start = text.find('{') + 1U;

    EXPECT_TRUE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(text, body_start, callee,
                                                                           "operator_lambda"));
    EXPECT_NE(text.find("invoke(&guarded::\n operator_lambda, receiver, param_1, param_2)"), std::string::npos)
        << text;
    EXPECT_EQ(text.find("guarded::\n ::recode_call::invoke"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, PreservesDirectThiscallCallsWhenSignatureAlreadyIncludesReceiver) {
    core::FunctionSnapshot callee;
    callee.name = "Ped";
    callee.namespace_name = "engine::Ped";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.ped_ptr"};
    signature.this_call = true;
    signature.parameters = {
        core::FunctionParameter{.name = "this_", .type = core::DataTypeId{"type.ped_ptr"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"type.char_ptr"}, .ordinal = 2U},
        core::FunctionParameter{.name = "param_3", .type = core::DataTypeId{"type.int4"}, .ordinal = 3U},
    };
    callee.signature = std::move(signature);
    std::string text =
        "void caller() { engine::Ped::Ped(&local_res30, 0x21, engine_banner, 0x32); "
        "engine::Ped::_Ped(&local_res30); }";
    const auto body_start = text.find('{') + 1U;

    EXPECT_FALSE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(text, body_start, callee, "Ped"));
    core::FunctionSnapshot destructor;
    destructor.name = "_Ped";
    destructor.namespace_name = "engine::Ped";
    core::FunctionSignature destructor_signature;
    destructor_signature.return_type = core::DataTypeId{"type.void"};
    destructor_signature.this_call = true;
    destructor_signature.parameters = {
        core::FunctionParameter{.name = "this_", .type = core::DataTypeId{"type.ped_ptr"}, .ordinal = 0U},
    };
    destructor.signature = std::move(destructor_signature);
    EXPECT_FALSE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body_start, destructor, "_Ped"));
    EXPECT_NE(text.find("engine::Ped::Ped(&local_res30, 0x21, engine_banner, 0x32)"), std::string::npos) << text;
    EXPECT_NE(text.find("engine::Ped::_Ped(&local_res30)"), std::string::npos) << text;
    EXPECT_EQ(text.find("recode_call::invoke"), std::string::npos) << text;

    core::FunctionSnapshot update;
    update.name = "update";
    update.namespace_name = "engine::Entity";
    core::FunctionSignature update_signature;
    update_signature.return_type = core::DataTypeId{"type.int4"};
    update_signature.this_call = true;
    update_signature.parameters = {
        core::FunctionParameter{.name = "this_", .type = core::DataTypeId{"type.entity_ptr"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 1U},
    };
    update.signature = std::move(update_signature);
    std::string update_text = "void caller() { engine::Entity::update((engine::Entity_*)this_, param_1); }";
    const auto update_body_start = update_text.find('{') + 1U;
    EXPECT_FALSE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        update_text, update_body_start, update, "update"));
    EXPECT_NE(update_text.find("engine::Entity::update((engine::Entity_*)this_, param_1)"), std::string::npos)
        << update_text;
    EXPECT_EQ(update_text.find("recode_call::invoke"), std::string::npos) << update_text;
}

} // namespace recode::services::source_materialization::tests
