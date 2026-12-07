// Module purpose: Verifies source-service local declaration lookup and type replacement on generated C++ text.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.source_text_rewriter;

import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace source = recode::services::source_materialization;

TEST(SourceMaterializationTextRewrite, AdaptsBareAddressStoresWithoutGlobalMetadata) {
    std::string text =
        "#include \"globals/data/snapshot/default.h\"\n"
        "namespace snapshot {\n"
        "// <recode-function id=\"fixture\">\n"
        "void publish(uint4* parameter)\n"
        "{\n"
        "  uint4 *p;\n"
        "  uint4 *local;\n"
        "  uint8 bits;\n"
        "  int4 scalar;\n"
        "  p = parameter;\n"
        "  local = p;\n"
        "  bits = p;\n"
        "  published = p;\n"
        "  snapshot::graph = parameter;\n"
        "  ordinary = scalar;\n"
        "  *p = 7;\n"
        "  object.member = p;\n"
        "  array[0] = p;\n"
        "  if (p == 0) {}\n"
        "}\n"
        "// </recode-function>\n"
        "}\n";
    const auto original = text;
    const auto rewrite = [](std::string& source_text, bool allow_unbound) {
        return source::SourceTextRewriter::rewrite_imported_function_calls(
            source_text, {}, {}, {}, {}, {}, {}, {}, {}, allow_unbound);
    };
    auto without_global_headers = original;
    static_cast<void>(rewrite(without_global_headers, false));
    EXPECT_NE(without_global_headers.find("published = p;"), std::string::npos);
    EXPECT_TRUE(rewrite(text, true));
    EXPECT_NE(text.find("published = ::re::address_store_value<decltype(published)>(p);"), std::string::npos)
        << text;
    EXPECT_NE(text.find("snapshot::graph = ::re::address_store_value<decltype(snapshot::graph)>(parameter);"),
              std::string::npos) << text;
    EXPECT_NE(text.find("bits = reinterpret_cast<::std::uintptr_t>(p);"), std::string::npos) << text;
    for (const auto* unchanged : {"p = parameter;", "local = p;", "ordinary = scalar;",
                                  "*p = 7;", "object.member = p;", "array[0] = p;", "if (p == 0)"})
        EXPECT_NE(text.find(unchanged), std::string::npos) << text;
    const auto once = text;
    EXPECT_FALSE(rewrite(text, true)) << text;
    EXPECT_EQ(text, once);
}

TEST(SourceMaterializationTextRewrite, NormalizesProvenPointerAddressEquality) {
    std::string text =
        "void f(void_t** p, undefined1** q, int8 address) {\n"
        "  if (p != q) {}\n"
        "  if (p == (undefined1**)0x14000c590) {}\n"
        "  if (*(int8 *)(address + 0x18) != global_ptr) {}\n"
        "  if (global_ptr != 0x140005040) {}\n"
        "  if (p == 0) {}\n"
        "  if (address == 1) {}\n"
        "}\n";
    const auto pointer = [](std::string_view name) { return name == "global_ptr"; };
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, {}, {}, pointer));
    EXPECT_NE(text.find("reinterpret_cast<::std::uintptr_t>(p) != reinterpret_cast<::std::uintptr_t>(q)"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<::std::uintptr_t>(p) == reinterpret_cast<::std::uintptr_t>((undefined1**)0x14000c590)"), std::string::npos) << text;
    EXPECT_NE(text.find("*(int8 *)(address + 0x18) != reinterpret_cast<::std::uintptr_t>(global_ptr)"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<::std::uintptr_t>(global_ptr) != 0x140005040"), std::string::npos) << text;
    EXPECT_NE(text.find("if (p == 0)"), std::string::npos) << text;
    EXPECT_NE(text.find("if (address == 1)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsUnknownByteOperandToProvenPointerType) {
    std::string text =
        "auto pointer = reinterpret_cast<void*>(value);\n"
        "auto callback = reinterpret_cast<void (*)(void)>(value);\n"
        "auto unchanged = reinterpret_cast<void*>(address);\n";
    const auto unknown_type = [](std::string_view) { return false; };
    const auto unknown_operand = [](std::string_view name) { return name == "value"; };
    const auto pointer_type = [](std::string_view type) { return type == "void*" || type == "void (*)(void)"; };
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_unknown_byte_casts(text, unknown_type, unknown_operand, pointer_type));
    EXPECT_NE(text.find("static_cast<void*>( value )"), std::string::npos) << text;
    EXPECT_NE(text.find("static_cast<void (*)(void)>( value )"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<void*>(address)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RewritesStableNativeTypeIdsToSourceTypes) {
    std::string text =
        "void lookup() { auto value = (type.pdb.primitive.void_pointer)address; "
        "const char* name = \"type.pdb.primitive.void_pointer\"; "
        "/* type.pdb.primitive.void_pointer */ }\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_id_spellings(text));
    EXPECT_NE(text.find("(void_t*)address"), std::string::npos) << text;
    EXPECT_NE(text.find("\"type.pdb.primitive.void_pointer\""), std::string::npos) << text;
    EXPECT_NE(text.find("/* type.pdb.primitive.void_pointer */"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RepairsOpaqueLoadAfterNativePointerCast) {
    std::string text =
        "void f(void_t* p, int8 n) { auto a = (int4*)*p; "
        "auto b = **(uint8 **)*p; auto c = (n + 1)*p; }";
    const std::vector<core::SourceMaterializationOpaquePointerFact> facts{{"p", 0U, 8U}};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_opaque_void_pointer_expressions(text, facts, 4096U));
    EXPECT_NE(text.find("(int4*)*reinterpret_cast<::undefined8*>(p)"), std::string::npos) << text;
    EXPECT_NE(text.find("**(uint8 **)*reinterpret_cast<::undefined8*>(p)"), std::string::npos) << text;
    EXPECT_NE(text.find("(n + 1)*p"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AppliesNativeStrideAndAccessWidthToOpaquePointerExpressions) {
    std::string text =
        "void_t* copy(void_t* destination, void_t* source) {\n"
        "    *destination = 0x14000c378;\n"
        "    *(undefined4 *)(destination + 1) = value;\n"
        "    destination[2] = value;\n"
        "    // destination + 3; *destination\n"
        "    const char* note = \"destination + 4\";\n"
        "    return source;\n"
        "}\n";
    const std::vector<core::SourceMaterializationOpaquePointerFact> facts{
        {"destination", 8U, 8U}, {"source", 8U, 8U}};

    ASSERT_TRUE(source::SourceTextRewriter::rewrite_opaque_void_pointer_expressions(text, facts, 4096U));
    EXPECT_NE(text.find("*reinterpret_cast<::undefined8*>(destination) = 0x14000c378;"), std::string::npos)
        << text;
    EXPECT_NE(text.find("*(undefined4 *)(reinterpret_cast<::undefined8*>(destination) + 1) = value;"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("reinterpret_cast<::undefined8*>(destination)[2] = value;"), std::string::npos)
        << text;
    EXPECT_NE(text.find("// destination + 3; *destination"), std::string::npos) << text;
    EXPECT_NE(text.find("\"destination + 4\""), std::string::npos) << text;
    EXPECT_NE(text.find("return source;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, LeavesOpaquePointerAccessesWithoutUniqueNativeWidthUntouched) {
    std::string text = "void_t* get(void_t* value) { return *value; }";
    const std::vector<core::SourceMaterializationOpaquePointerFact> facts{{"value", 0U, 0U}};

    EXPECT_FALSE(source::SourceTextRewriter::rewrite_opaque_void_pointer_expressions(text, facts, 4096U));
    EXPECT_EQ(text, "void_t* get(void_t* value) { return *value; }");
}

TEST(SourceMaterializationTextRewrite, EmitsInlineCastsForErasedCallsAndPreservesKnownFunctionPointers) {
    std::string text =
        "void f(int4 (__cdecl *typed_callback)(int4)) {\n"
        "    void_t* erased_callback;\n"
        "    int4 result;\n"
        "    result = (*erased_callback)(1, nested(2));\n"
        "    (*erased_callback)();\n"
        "    int4 initialized = (*erased_callback)(3);\n"
        "    int4 typed_result = (*typed_callback)(4);\n"
        "    return (*erased_callback)();\n"
        "    // (*erased_callback)(5);\n"
        "    const char* note = \"(*erased_callback)(6)\";\n"
        "}\n";
    const std::vector<std::string> typed_parameters{"typed_callback"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_erased_indirect_calls(text, 4096U, typed_parameters));
    EXPECT_NE(text.find("(*reinterpret_cast<decltype(result) (*)(...)>(::re::unverified_call_target(erased_callback)))(1, nested(2))"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("(*reinterpret_cast<void (*)(...)>(::re::unverified_call_target(erased_callback)))()"),
              std::string::npos) << text;
    EXPECT_NE(text.find("(*reinterpret_cast<decltype(initialized) (*)(...)>(::re::unverified_call_target(erased_callback)))(3)"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("typed_result = (*typed_callback)(4);"), std::string::npos) << text;
    EXPECT_NE(text.find("return (*erased_callback)();"), std::string::npos) << text;
    EXPECT_NE(text.find("// (*erased_callback)(5);"), std::string::npos) << text;
    EXPECT_NE(text.find("\"(*erased_callback)(6)\""), std::string::npos) << text;
    EXPECT_EQ(text.find("invoke_unknown"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RestoresDirectCallsToKnownSleighOperationsAfterErasure) {
    std::string text =
        "void f() { (*reinterpret_cast<void_t (__cdecl *)(...)>(&LOCK))(); "
        "(*reinterpret_cast<void_t (__cdecl *)(...)>(&UNLOCK))(); "
        "(*reinterpret_cast<void_t (__cdecl *)(...)>(unknown_target))(); }";
    const std::vector<std::string> operations{"LOCK", "UNLOCK"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_erased_user_operation_calls(text, operations, 4096U));
    EXPECT_NE(text.find("LOCK();"), std::string::npos) << text;
    EXPECT_NE(text.find("UNLOCK();"), std::string::npos) << text;
    EXPECT_NE(text.find("(*reinterpret_cast<void_t (__cdecl *)(...)>(unknown_target))();"),
              std::string::npos)
        << text;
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

TEST(SourceMaterializationTextRewrite, MapsHostTypesWithoutLeadingUnderscoresToEmittedAliases) {
    const std::vector<std::pair<std::string, std::string>> spellings{
        {"FILE", "::FILE_"},
        {"SETJMP_FLOAT128", "::SETJMP_FLOAT128_"},
    };
    std::string text = "void f() { FILE* stream{}; SETJMP_FLOAT128* state{}; FILE(); "
                       "/* FILE */ const char* note = \"SETJMP_FLOAT128\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_spellings(text, spellings, 4096U));
    EXPECT_NE(text.find("::FILE_* stream"), std::string::npos) << text;
    EXPECT_NE(text.find("::SETJMP_FLOAT128_* state"), std::string::npos) << text;
    EXPECT_NE(text.find("FILE();"), std::string::npos) << text;
    EXPECT_NE(text.find("/* FILE */"), std::string::npos) << text;
    EXPECT_NE(text.find("\"SETJMP_FLOAT128\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, DoesNotPrefixAlreadyQualifiedNativeTypesAgain) {
    const std::vector<std::pair<std::string, std::string>> spellings{
        {"_EXCEPTION_POINTERS", "::excpt_h::_EXCEPTION_POINTERS_"},
    };
    std::string text = "void f() { excpt_h::_EXCEPTION_POINTERS* existing{}; "
                       "_EXCEPTION_POINTERS* native_name{}; other_h::_EXCEPTION_POINTERS* unrelated{}; "
                       "::_EXCEPTION_POINTERS* global_scope{}; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_spellings(text, spellings, 4096U));
    EXPECT_NE(text.find("excpt_h::_EXCEPTION_POINTERS_* existing"), std::string::npos) << text;
    EXPECT_NE(text.find("::excpt_h::_EXCEPTION_POINTERS_* native_name"), std::string::npos) << text;
    EXPECT_NE(text.find("other_h::_EXCEPTION_POINTERS* unrelated"), std::string::npos) << text;
    EXPECT_NE(text.find("::excpt_h::_EXCEPTION_POINTERS_* global_scope"), std::string::npos) << text;
    EXPECT_EQ(text.find("excpt_h::::excpt_h"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, DoesNotRewriteCallableNamesAsNativeTypeAliases) {
    const std::vector<std::pair<std::string, std::string>> spellings{
        {"_LocaleUpdate__", "::_LocaleUpdate__"},
    };
    std::string text = "void f() { _LocaleUpdate__(); _LocaleUpdate__* value{}; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_spellings(text, spellings, 4096U));
    EXPECT_NE(text.find("{ _LocaleUpdate__();"), std::string::npos) << text;
    EXPECT_NE(text.find("::_LocaleUpdate__* value"), std::string::npos) << text;
    EXPECT_EQ(text.find("{ ::_LocaleUpdate__();"), std::string::npos) << text;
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

TEST(SourceMaterializationTextRewrite, PreservesMaterializerBuiltinNamespaceDuringNativeNamespaceAdaptation) {
    core::NamespacePathMappingIndex mappings;
    mappings.current_by_original.emplace("re", "acrt");
    std::string text = "auto value = re::subpiece<0U, 4U>(source);";

    auto rewritten = source::SourceTextRewriter::rewrite_namespace_qualified_names_bounded(
        std::move(text), mappings, [](std::string_view name_space) { return std::string{name_space}; }, 4096U);

    ASSERT_TRUE(rewritten);
    EXPECT_EQ(*rewritten, "auto value = re::subpiece<0U, 4U>(source);");
}

TEST(SourceMaterializationTextRewrite, KeepsQualifiedGlobalOperandWhenLoweringRawSubpieces) {
    std::string text = "auto value = acrt::initial_locale_pointers.locinfo._0_4_;";

    ASSERT_TRUE(source::SourceTextRewriter::rewrite_raw_subpiece_accesses(text, 4096U));

    EXPECT_EQ(text,
              "auto value = re::subpiece<0U, 4U>(acrt::initial_locale_pointers.locinfo);");
}

TEST(SourceMaterializationTextRewrite, QualifiesCStyleEnumValuesForScopedCppEnums) {
    const std::vector<std::pair<std::string, std::string>> spellings{
        {"ExceptionContinueSearch", "::_EXCEPTION_DISPOSITION::ExceptionContinueSearch"},
        {"__acrt_heap_lock", "::acrt::lock_id::__acrt_heap_lock"},
    };
    std::string text =
        "auto disposition = ExceptionContinueSearch; __acrt_unlock(__acrt_heap_lock); "
        "// ExceptionContinueSearch\nconst char* text = \"__acrt_heap_lock\";";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_type_spellings(text, spellings, 4096U));
    EXPECT_NE(text.find("::_EXCEPTION_DISPOSITION::ExceptionContinueSearch"), std::string::npos) << text;
    EXPECT_NE(text.find("::acrt::lock_id::__acrt_heap_lock"), std::string::npos) << text;
    EXPECT_NE(text.find("// ExceptionContinueSearch"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__acrt_heap_lock\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsRecoveredLocaleStatusAssignmentsToTheScopedEnum) {
    std::string text =
        "void f() { state._locale_status = locale_changed == 0; "
        "if (state._locale_status == uninitialized) {} "
        "// state._locale_status = false;\nconst char* note = \"_locale_status = true;\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_typed_member_assignments(
        text, 4096U, [](auto root, auto field, bool pointer) -> std::string {
            return root == "state" && field == "_locale_status" && !pointer
                       ? "::crt::cached_ptd_host::locale_status" : "";
        }));
    EXPECT_NE(text.find("state._locale_status = static_cast<::crt::cached_ptd_host::locale_status>(locale_changed == 0);"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("state._locale_status == uninitialized"), std::string::npos) << text;
    EXPECT_NE(text.find("// state._locale_status = false;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"_locale_status = true;\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RestoresScopedEnumTypeWhenIntegerCastFeedsEnumReturn) {
    std::string text = "process_end_policy choose() { return (uint4)(value != zero); }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_enum_class_integer_returns(text, "process_end_policy", 4096U));
    EXPECT_NE(text.find("return static_cast<process_end_policy>((uint4)(value != zero));"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RemovesRepeatedNamespaceFromLoweredThisCallFunctionAddresses) {
    std::string text =
        "(*reinterpret_cast<void (__cdecl *)(...)>(&__crt_seh_guarded_call_void::\n"
        "       __crt_seh_guarded_call_void::operator_lambda_hash))(value); "
        "// &name::name::comment;\nconst char* note = \"&name::name::literal\";";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_duplicate_namespace_qualifiers(text, 4096U));
    EXPECT_NE(text.find("reinterpret_cast<void (__cdecl *)(...)>(&__crt_seh_guarded_call_void::\n       operator_lambda_hash)"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("// &name::name::comment;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"&name::name::literal\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RemovesRepeatedNamespaceFromLoweredThisCallDirectCalls) {
    std::string text =
        "void caller() { __crt_seh_guarded_call_void::\n"
        "  __crt_seh_guarded_call_void::operator_lambda_hash(value); "
        "// __crt_seh_guarded_call_void::__crt_seh_guarded_call_void::operator_lambda_ignored();\n"
        "const char* note = \"__crt_seh_guarded_call_void::__crt_seh_guarded_call_void::operator_lambda_ignored()\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_duplicate_namespace_qualifiers(text, 4096U));
    EXPECT_NE(text.find("__crt_seh_guarded_call_void::\n  operator_lambda_hash(value)"), std::string::npos) << text;
    EXPECT_NE(text.find("// __crt_seh_guarded_call_void::__crt_seh_guarded_call_void::operator_lambda_ignored();"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("\"__crt_seh_guarded_call_void::__crt_seh_guarded_call_void::operator_lambda_ignored()\""),
              std::string::npos)
        << text;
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
        {"WriteFile", "WriteFile", "KERNEL32.DLL", "libs/kernel32.h"},
        {"ReadFile", "ReadFile", "KERNEL32.DLL", "libs/kernel32.h"}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("WriteFile(file, buffer, count, written, nullptr);"), std::string::npos) << text;
    EXPECT_NE(text.find("ReadFile(file, buffer, count, read, nullptr);"), std::string::npos) << text;
    EXPECT_EQ(text.find("recode_materialized_import_detail"), std::string::npos) << text;
    EXPECT_NE(text.find("// __imp_WriteFile(fake)"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__imp_WriteFile(fake)\""), std::string::npos) << text;
}

/// Imported-call binding must never rename a wrapper definition and must qualify a globally qualified import use.
TEST(SourceMaterializationTextRewrite, PreservesWrapperDefinitionAndQualifiesGlobalImportCall) {
    std::string text =
        "namespace runtime_ns {\n"
        "void_t* __cdecl GetValue(unsigned long index) {\n"
        "  return ::GetValue(index);\n"
        "}\n"
        "}\n";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"GetValue", "platform_api::GetValue", "PLATFORM.DLL", "libs/platform.h"}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("void_t* __cdecl GetValue(unsigned long index)"), std::string::npos) << text;
    EXPECT_NE(text.find("return platform_api::GetValue(index);"), std::string::npos) << text;
    EXPECT_EQ(text.find("platform_api::GetValue(unsigned long index)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RebindsImportedSlotInsideRecoveredFunctionPointerCast) {
    std::string text =
        "uint8 f() { return (*reinterpret_cast<uint8 (*)(undefined8,undefined8,void_t*)>(__imp_HeapSize))"
        "(heap, 0, pointer); }";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"HeapSize", "KERNEL32_DLL::HeapSize", "KERNEL32_DLL", "libs/kernel32.h"}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("reinterpret_cast<uint8 (*)(undefined8,undefined8,void_t*)>(&KERNEL32_DLL::HeapSize)"),
              std::string::npos)
        << text;
    EXPECT_EQ(text.find("__imp_HeapSize"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, QualifiesVerifiedDirectImportedCallsWithoutChangingArguments) {
    std::string text =
        "uint4 f() { auto error = GetLastError(); KERNEL32_DLL::GetTickCount(); "
        "// GetLastError() is only a comment\n const char* text = \"GetLastError()\"; return error; }";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"GetLastError", "KERNEL32_DLL::GetLastError", "KERNEL32_DLL", "libs/kernel32.h",
         {"WinDef_h::DWORD"}}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("auto error = KERNEL32_DLL::GetLastError();"), std::string::npos) << text;
    EXPECT_NE(text.find("KERNEL32_DLL::GetTickCount();"), std::string::npos) << text;
    EXPECT_NE(text.find("// GetLastError() is only a comment"), std::string::npos) << text;
    EXPECT_NE(text.find("\"GetLastError()\""), std::string::npos) << text;
    EXPECT_EQ(text.find("(WinDef_h::DWORD)("), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsOnlyKnownScalarArgumentsForImportedPointerParameters) {
    std::string text =
        "void f() {\n"
        "  int8 raw_handle;\n"
        "  int4 byte_count;\n"
        "  uint4 words[2];\n"
        "  KERNEL32_DLL::WriteFile(raw_handle, byte_count, nullptr);\n"
        "  KERNEL32_DLL::UseBuffer(words);\n"
        "}";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"WriteFile", "KERNEL32_DLL::WriteFile", "KERNEL32_DLL", "libs/kernel32.h",
         {"WinDef_h::HANDLE", "WinDef_h::DWORD", "void_t*"}, {}, {true, false, true}},
        {"UseBuffer", "KERNEL32_DLL::UseBuffer", "KERNEL32_DLL", "libs/kernel32.h",
         {"const uint4*"}, {true}, {true}}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("WriteFile(reinterpret_cast<WinDef_h::HANDLE>(raw_handle), byte_count, nullptr)"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("UseBuffer(words)"), std::string::npos) << text;
}

/// Recognizes an explicitly cast scalar member operand when restoring an imported pointer parameter.
TEST(SourceMaterializationTextRewrite, ConvertsIntegralCStyleCastsAtImportedPointerArguments) {
    std::string text =
        "void f(uint4 param_1) { KERNEL32_DLL::UseAddress((uint8)param_1); }";
    core::SourceMaterializationImportedFunctionCall import{
        "UseAddress", "KERNEL32_DLL::UseAddress", "KERNEL32.DLL", "libs/kernel32.h",
        {"winnt_h::PVOID"}, {false}, {true}};
    import.pointer_pointee_type_spellings = {"void_t"};
    import.void_pointer_parameters = {true};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<winnt_h::PVOID>((uint8)param_1))"), std::string::npos)
        << text;
}

/// A previously adapted argument must not prevent repair of a different argument from the same verified import.
/// Check named casts containing template commas, and ensure an ambiguous non-cast template is still left alone.
TEST(SourceMaterializationTextRewrite, RepairsImportedArgumentsAlongsideExistingNamedCasts) {
    std::string text = "void f(uint8 raw, uint8 address, void_t* buf) {\n"
                       "  platform::Use(reinterpret_cast<void_t*>(raw), address);\n"
                       "  platform::Use(address, static_cast<re::array<uint8, 2U>*>(buf));\n"
                       "  platform::Use(address, make_buffer<uint8, 2U>());\n"
                       "}";
    const std::array imports{core::SourceMaterializationImportedFunctionCall{
        "Use", "platform::Use", "platform", "libs/platform.h",
        {"void_t*", "void_t*"}, {false, false}, {true, true}}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_EQ(text, "void f(uint8 raw, uint8 address, void_t* buf) {\n"
                    "  platform::Use(reinterpret_cast<void_t*>(raw), reinterpret_cast<void_t*>(address));\n"
                    "  platform::Use(reinterpret_cast<void_t*>(address), static_cast<re::array<uint8, 2U>*>(buf));\n"
                    "  platform::Use(address, make_buffer<uint8, 2U>());\n"
                    "}");
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
}

/// Dereferencing a pointer-to-pointer still yields a pointer. Only the genuinely integral operand needs a cast.
TEST(SourceMaterializationTextRewrite, PreservesAlreadyCompatiblePointerDereference) {
    std::string text = "void f(int8** pointers, int8* addresses) {\n"
                       "  int8* result;\n"
                       "  result = *pointers;\n"
                       "  result = *addresses;\n"
                       "}";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text));
    EXPECT_EQ(text, "void f(int8** pointers, int8* addresses) {\n"
                    "  int8* result;\n"
                    "  result = *pointers;\n"
                    "  result = reinterpret_cast<decltype(result)>(*addresses);\n"
                    "}");
}

/// Uses explicit local pointer declarators when descriptor lookup cannot resolve the pointee spelling.
TEST(SourceMaterializationTextRewrite, ConvertsTypedIntegralMemberStoresToPointerLocals) {
    std::string text = "void f() {\n"
                       "  void_t* handle;\n"
                       "  int8 raw_handle;\n"
                       "  handle = raw_handle;\n"
                       "}";
    const auto integral_member = [](std::string_view expression) { return expression == "raw_handle"; };
    const auto pointer_target = [](std::string_view name) { return name == "handle"; };

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, {}, integral_member, pointer_target));
    EXPECT_NE(text.find("handle = reinterpret_cast<decltype(handle)>(raw_handle);"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RestoresErasedPointerForAddressOfIndexedMember) {
    std::string text =
        "void f() { KERNEL32_DLL::DeleteCriticalSection((void_t*)&__piob[iVar2]->_lock); }";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"DeleteCriticalSection", "KERNEL32_DLL::DeleteCriticalSection", "KERNEL32.DLL",
         "libs/kernel32.h", {"winbase_h::LPCRITICAL_SECTION"}, {true}, {true}}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("DeleteCriticalSection(static_cast<winbase_h::LPCRITICAL_SECTION>("
                        "(void_t*)&__piob[iVar2]->_lock))"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsNonNullIntegerLiteralsButPreservesNullPointerConstants) {
    std::string text = "void f() { KERNEL32_DLL::UseAddress(0x1400ULL); "
                       "KERNEL32_DLL::UseAddress(0); KERNEL32_DLL::UseAddress(0x0U); }";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"UseAddress", "KERNEL32_DLL::UseAddress", "KERNEL32.DLL", "libs/kernel32.h",
         {"winnt_h::PRUNTIME_FUNCTION"}, {true}, {true}}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<winnt_h::PRUNTIME_FUNCTION>(0x1400ULL))"), std::string::npos)
        << text;
    EXPECT_NE(text.find("UseAddress(0)"), std::string::npos) << text;
    EXPECT_NE(text.find("UseAddress(0x0U)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsIntegralPointerIndexAndArithmeticExpressionsAtImportedPointerCalls) {
    std::string text = "void f() {\n"
                       "  uint4* unwind_table;\n"
                       "  uint4 index;\n"
                       "  uint8 image_base;\n"
                       "  KERNEL32_DLL::UseAddress(unwind_table[index * 4U + 4U] + image_base);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "UseAddress", "KERNEL32_DLL::UseAddress", "KERNEL32.DLL", "libs/kernel32.h",
        {"winnt_h::PVOID"}, {false}, {true}};
    import.pointer_pointee_type_spellings = {"void_t"};
    import.void_pointer_parameters = {true};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<winnt_h::PVOID>(unwind_table[index * 4U + 4U] + image_base))"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsIntegralDereferenceButPreservesPointerArithmeticAndZero) {
    std::string text = "void f() {\n"
                       "  uint8* raw_address;\n"
                       "  uint8* object_pointer;\n"
                       "  uint8 offset;\n"
                       "  KERNEL32_DLL::UseAddress(*raw_address);\n"
                       "  KERNEL32_DLL::UseAddress(object_pointer + offset);\n"
                       "  KERNEL32_DLL::UseAddress(0);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "UseAddress", "KERNEL32_DLL::UseAddress", "KERNEL32.DLL", "libs/kernel32.h",
        {"winnt_h::PVOID"}, {false}, {true}};
    import.pointer_pointee_type_spellings = {"void_t"};
    import.void_pointer_parameters = {true};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<winnt_h::PVOID>(*raw_address))"), std::string::npos)
        << text;
    EXPECT_NE(text.find("UseAddress(object_pointer + offset)"), std::string::npos) << text;
    EXPECT_NE(text.find("UseAddress(0)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, UsesResolvedIntegralMemberTypesForPointerCallsAndAssignments) {
    std::string text = "void f() {\n"
                       "  WinDef_h::HANDLE handle;\n"
                       "  handle = __pioinfo[index][slot].osfhnd;\n"
                       "  KERNEL32_DLL::UseHandle(__pioinfo[index][slot].osfhnd);\n"
                       "  handle = already_typed_pointer;\n"
                       "  handle = 0;\n"
                       "}";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"UseHandle", "KERNEL32_DLL::UseHandle", "KERNEL32.DLL", "libs/kernel32.h",
         {"WinDef_h::HANDLE"}, {false}, {true}}};
    const auto integral_member = [](std::string_view expression) {
        return expression == "__pioinfo[index][slot].osfhnd";
    };

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, imports, integral_member, [](std::string_view target) { return target == "handle"; }));
    EXPECT_NE(text.find("handle = reinterpret_cast<decltype(handle)>(__pioinfo[index][slot].osfhnd);"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("UseHandle(reinterpret_cast<WinDef_h::HANDLE>(__pioinfo[index][slot].osfhnd))"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("handle = already_typed_pointer;"), std::string::npos) << text;
    EXPECT_NE(text.find("handle = 0;"), std::string::npos) << text;
}

/// A store to a pointer variable requires a cast, but a scalar store through it must keep its original type,
/// including after switch or jump labels whose colons are not part of a qualified C++ type name.
TEST(SourceMaterializationTextRewrite, DoesNotTreatDereferencedPointerStoresAsPointerAssignments) {
    std::string text = "void f(int4* output, void_t* this_) {\n"
                       "  void_t* relocated;\n"
                       "  relocated = 0x1400;\n"
                       "  *output = 0x16;\n"
                       "  *(undefined8*)this_ = 0x14000c378;\n"
                       "  switch (int4{0}) {\n"
                       "    case 0: *output = 0x17; break;\n"
                       "    default: *output = 0x18;\n"
                       "  }\n"
                       "}\n";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, {}));
    EXPECT_NE(text.find("relocated = reinterpret_cast<decltype(relocated)>(0x1400);"), std::string::npos) << text;
    EXPECT_NE(text.find("*output = 0x16;"), std::string::npos) << text;
    EXPECT_NE(text.find("*(undefined8*)this_ = 0x14000c378;"), std::string::npos) << text;
    EXPECT_NE(text.find("case 0: *output = 0x17;"), std::string::npos) << text;
    EXPECT_NE(text.find("default: *output = 0x18;"), std::string::npos) << text;
    EXPECT_EQ(text.find("reinterpret_cast<decltype(output)>(0x16)"), std::string::npos) << text;
    EXPECT_EQ(text.find("reinterpret_cast<decltype(this_)>(0x14000c378)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, InitializesAUnionFormalThroughItsVerifiedIntegralMember) {
    std::string text = "void f(int8 distance) { Library::SetPosition(distance); Library::SetUnknown(distance); }";
    std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"SetPosition", "Library::SetPosition", "LIBRARY.DLL", "libs/library.h",
         {"::abi::LargeDistance"}, {false}, {false}},
        {"SetUnknown", "Library::SetUnknown", "LIBRARY.DLL", "libs/library.h",
         {"::abi::UnresolvedUnion"}, {false}, {false}}};
    imports.front().integral_union_member_names = {"QuadPart"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("Library::SetPosition(::abi::LargeDistance{.QuadPart = distance})"), std::string::npos)
        << text;
    EXPECT_NE(text.find("Library::SetUnknown(distance)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RecognizesIntegerDereferencesThroughNativePointerCasts) {
    std::string text = "void f(int8 base, int8 offset) { Library::UseAddress(*(int8 *)(base + offset)); }";
    core::SourceMaterializationImportedFunctionCall import{
        "UseAddress", "Library::UseAddress", "LIBRARY.DLL", "libs/library.h",
        {"::abi::Address"}, {false}, {true}};
    import.pointer_pointee_type_spellings = {"void_t"};
    import.void_pointer_parameters = {true};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<::abi::Address>(*(int8 *)(base + offset)))"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsIntegralDereferencesAndIndexedArithmeticAtImportedCalls) {
    std::string text = "void f(ulong64* param_1) {\n"
                       "  ulong64* puVar11;\n"
                       "  uint4 uVar3;\n"
                       "  ulong64 uVar10;\n"
                       "  Library::UseAddress(*param_1);\n"
                       "  Library::UseAddress(puVar11[uVar3 * 4 + 4] + uVar10);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "UseAddress", "Library::UseAddress", "LIBRARY.DLL", "libs/library.h",
        {"::abi::Address"}, {false}, {true}};
    import.pointer_pointee_type_spellings = {"void_t"};
    import.void_pointer_parameters = {true};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<::abi::Address>(*param_1))"), std::string::npos) << text;
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<::abi::Address>(puVar11[uVar3 * 4 + 4] + uVar10))"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsOnlyIncompatibleKnownPointerArguments) {
    std::string text = "void f() {\n"
                       "runtime_function* compatible;\n"
                       "int8* different;\n"
                       "int8 local;\n"
                       "uint4 values[2];\n"
                       "KERNEL32_DLL::UseAddress(&local);\n"
                       "KERNEL32_DLL::UseAddress(different);\n"
                       "KERNEL32_DLL::UseAddress(values);\n"
                       "KERNEL32_DLL::UseAddress(compatible);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "UseAddress", "KERNEL32_DLL::UseAddress", "KERNEL32.DLL", "libs/kernel32.h",
        {"runtime_function*"}, {true}, {true}};
    import.pointer_pointee_type_spellings = {"runtime_function"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<runtime_function*>(&local))"), std::string::npos) << text;
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<runtime_function*>(different))"), std::string::npos) << text;
    EXPECT_NE(text.find("UseAddress(reinterpret_cast<runtime_function*>(values))"), std::string::npos) << text;
    EXPECT_NE(text.find("UseAddress(compatible)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsTypedPointerArgumentFromSpacedArrayDeclaration) {
    std::string text = "void f() {\n"
                       "undefined4 old_protection [2];\n"
                       "KERNEL32_DLL::VirtualProtect(page, size, protection, old_protection);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "VirtualProtect", "KERNEL32_DLL::VirtualProtect", "KERNEL32.DLL", "libs/kernel32.h",
        {"void_t*", "size_t", "uint4", "WinDef_h::PDWORD"}, {false, false, false, true},
        {true, false, false, true}};
    import.pointer_pointee_type_spellings = {"void_t", "", "", "WinDef_h::DWORD"};
    import.void_pointer_parameters = {true, false, false, false};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("VirtualProtect(page, size, protection, "
                        "reinterpret_cast<WinDef_h::PDWORD>(old_protection))"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsTypedPointerArgumentFromSpacedPointerDeclaration) {
    std::string text = "void f() {\n"
                       "undefined4 *wide_text;\n"
                       "KERNEL32_DLL::GetString(wide_text);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "GetString", "KERNEL32_DLL::GetString", "KERNEL32.DLL", "libs/kernel32.h",
        {"winnt_h::LPCWSTR"}, {true}, {true}};
    import.pointer_pointee_type_spellings = {"wchar_t"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("GetString(reinterpret_cast<winnt_h::LPCWSTR>(wide_text))"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsIntegralElementOfSingleDimensionArrayToImportedPointer) {
    std::string text = "void f() {\n"
                       "int8 module_handles [2];\n"
                       "KERNEL32_DLL::GetProcAddress(module_handles[0], name);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "GetProcAddress", "KERNEL32_DLL::GetProcAddress", "KERNEL32.DLL", "libs/kernel32.h",
        {"WinDef_h::HMODULE", "winnt_h::LPCSTR"}, {true, false}, {true, false}};
    import.pointer_pointee_type_spellings = {"WinDef_h::HINSTANCE__", "char"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("GetProcAddress(reinterpret_cast<WinDef_h::HMODULE>(module_handles[0]), name)"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, CastsPointerReturningImportAssignedToPointerWidthInteger) {
    std::string text = "void f() {\n"
                       "  undefined8 raw_handle;\n"
                       "  raw_handle = KERNEL32_DLL::GetHandle();\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall import{
        "GetHandle", "KERNEL32_DLL::GetHandle", "KERNEL32.DLL", "libs/kernel32.h", {}, {}, {}};
    import.pointer_return = true;

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("raw_handle = reinterpret_cast<decltype(raw_handle)>(KERNEL32_DLL::GetHandle())"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, ConvertsTypedPointerParameterUsingItsDeclaredType) {
    std::string text = "void f(undefined4* source_text) { KERNEL32_DLL::GetString(source_text); }";
    core::SourceMaterializationImportedFunctionCall import{
        "GetString", "KERNEL32_DLL::GetString", "KERNEL32.DLL", "libs/kernel32.h",
        {"winnt_h::LPCWSTR"}, {true}, {true}};
    import.pointer_pointee_type_spellings = {"wchar_t"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&import, 1U}));
    EXPECT_NE(text.find("GetString(reinterpret_cast<winnt_h::LPCWSTR>(source_text))"), std::string::npos) << text;
}

/// Restores pointer arguments and results only for matched direct callees, retaining unrelated scopes and arities.
TEST(SourceMaterializationTextRewrite, AdaptsPointerArgumentsAtExactDirectCallsOnly) {
    std::string text = "void f(int4* wrong, byte* matching, byte* shadowed) {\n"
                       "  uintptr_t address;\n"
                       "  address = api::get();\n"
                       "  matching = api::get();\n"
                       "  consume(raw_address);\n"
                       "  api::consume(wrong);\n"
                       "  api::consume(matching);\n"
                       "  api::consume(0);\n"
                       "  api::consume(wrong, 7);\n"
                       "  other::consume(raw_address);\n"
                       "  object.consume(raw_address);\n"
                       "  shadowed(raw_address);\n"
                       "  __imp_consume(raw_address);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall binding;
    binding.call_name = "consume";
    binding.parameter_type_spellings = {"byte*"};
    binding.typed_object_pointer_parameters = {true};
    binding.pointer_parameters = {true};
    binding.pointer_pointee_type_spellings = {"byte"};
    binding.exact_direct_call = true;
    std::vector bindings{binding, binding, binding, core::SourceMaterializationImportedFunctionCall{}};
    bindings[1].call_name = "api::consume";
    bindings[2].call_name = "shadowed";
    bindings[3].call_name = "api::get";
    bindings[3].exact_direct_call = true;
    bindings[3].pointer_return = true;
    const std::array<std::string, 1> address_cells{"raw_address"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, bindings, {}, {}, address_cells));
    EXPECT_EQ(text, "void f(int4* wrong, byte* matching, byte* shadowed) {\n"
                    "  uintptr_t address;\n"
                    "  address = reinterpret_cast<decltype(address)>(api::get());\n"
                    "  matching = api::get();\n"
                    "  consume(reinterpret_cast<byte*>(raw_address));\n"
                    "  api::consume(reinterpret_cast<byte*>(wrong));\n"
                    "  api::consume(matching);\n"
                    "  api::consume(0);\n"
                    "  api::consume(wrong, 7);\n"
                    "  other::consume(raw_address);\n"
                    "  object.consume(raw_address);\n"
                    "  shadowed(raw_address);\n"
                    "  __imp_consume(raw_address);\n"
                    "}");
}

/// Keeps ordinary object-to-void pointer conversions implicit instead of adding casts to compatible calls.
TEST(SourceMaterializationTextRewrite, AdaptsStringLiteralAtExplicitIndirectCallBoundary) {
    std::string text = "void f() { (*::re::unverified_call_target("
        "reinterpret_cast<int4 (*)(int8,char*)>(callback)))(1,L\"m\"); "
        "auto ptr = reinterpret_cast<int4 (*)(int8,char*)>(callback); }";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_explicit_indirect_string_literal_arguments(text));
    EXPECT_NE(text.find("1,reinterpret_cast<char*>(const_cast<wchar_t*>(L\"m\"))"), std::string::npos) << text;
    EXPECT_NE(text.find("auto ptr = reinterpret_cast<int4 (*)(int8,char*)>(callback)"), std::string::npos) << text;
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_explicit_indirect_string_literal_arguments(text));
}

TEST(SourceMaterializationTextRewrite, AdaptsNativeCharacterPointerReturnWithoutSignature) {
    std::string text = "char* __fastcall f() { return \"hello\"; }";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_native_character_string_returns(text));
    EXPECT_NE(text.find("const_cast<char*>(\"hello\")"), std::string::npos);
    std::string scalar = "int4 f(char* p) { return 0; }";
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_native_character_string_returns(scalar));
}

TEST(SourceMaterializationTextRewrite, AdaptsAddressArgumentsToExactPointerWidthScalarFormals) {
    std::string text = "void f(int4* ptr, int4* other, int8 offset) {\n"
                       "  undefined8 array[4];\n"
                       "  consume(ptr);\n"
                       "  consume(array);\n"
                       "  consume(ptr + offset);\n"
                       "  consume(ptr - other);\n"
                       "  consume(offset);\n"
                       "  consume(0);\n"
                       "  consume(ptr, 1);\n"
                       "  narrow(ptr);\n"
                       "  other_ns::consume(ptr);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall binding;
    binding.call_name = "consume";
    binding.exact_direct_call = true;
    binding.parameter_type_spellings = {"int8"};
    binding.pointer_width_scalar_parameters = {true};
    auto narrow = binding;
    narrow.call_name = "narrow";
    narrow.parameter_type_spellings = {"int4"};
    narrow.pointer_width_scalar_parameters = {false};
    const std::array bindings{binding, narrow};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, bindings));
    EXPECT_NE(text.find("consume(static_cast<int8>(reinterpret_cast<::std::uintptr_t>(ptr)))"), std::string::npos) << text;
    EXPECT_NE(text.find("consume(static_cast<int8>(reinterpret_cast<::std::uintptr_t>(array)))"), std::string::npos) << text;
    EXPECT_NE(text.find("consume(static_cast<int8>(reinterpret_cast<::std::uintptr_t>(ptr + offset)))"), std::string::npos) << text;
    EXPECT_NE(text.find("consume(ptr - other);"), std::string::npos) << text;
    EXPECT_NE(text.find("consume(offset);"), std::string::npos) << text;
    EXPECT_NE(text.find("consume(0);"), std::string::npos) << text;
    EXPECT_NE(text.find("consume(ptr, 1);"), std::string::npos) << text;
    EXPECT_NE(text.find("narrow(ptr);"), std::string::npos) << text;
    EXPECT_NE(text.find("other_ns::consume(ptr);"), std::string::npos) << text;
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_imported_function_calls(text, bindings));
}

TEST(SourceMaterializationTextRewrite, RepairsQualifiedAddressLabelsAndNativeIntegerAliases) {
    std::string text = "void f(__int64 raw, int4* input) {\n"
                       "  api::FUN_140001abc(raw);\n"
                       "  other::FUN_140001abc(raw);\n"
                       "  api::FUN_140001abc(input);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall binding;
    binding.call_name = "api::FUN_140001ABC";
    binding.exact_direct_call = true;
    binding.parameter_type_spellings = {"int4*"};
    binding.pointer_parameters = {true};
    binding.typed_object_pointer_parameters = {true};
    binding.pointer_pointee_type_spellings = {"int4"};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&binding, 1U}));
    EXPECT_NE(text.find("api::FUN_140001abc(reinterpret_cast<int4*>(raw))"), std::string::npos) << text;
    EXPECT_NE(text.find("other::FUN_140001abc(raw)"), std::string::npos) << text;
    EXPECT_NE(text.find("api::FUN_140001abc(input)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RepairsAlreadyCastedDirectCallArguments) {
    std::string text = "void f(int8 raw, undefined4* p) {\n"
                       "  consume(static_cast<undefined4*>(static_cast<void*>(p)), "
                       "static_cast<undefined8>(raw));\n"
                       "  consume(static_cast<int4*>(static_cast<void*>(p)), "
                       "reinterpret_cast<undefined8*>(raw));\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall binding;
    binding.call_name = "consume";
    binding.exact_direct_call = true;
    binding.parameter_type_spellings = {"int4*", "undefined8*"};
    binding.pointer_parameters = {true, true};
    binding.typed_object_pointer_parameters = {true, true};
    binding.pointer_pointee_type_spellings = {"int4", "undefined8"};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&binding, 1U}));
    EXPECT_NE(text.find("reinterpret_cast<int4*>(static_cast<undefined4*>"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<undefined8*>(static_cast<undefined8>(raw))"), std::string::npos) << text;
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&binding, 1U})) << text;
    EXPECT_EQ(source::SourceTextRewriter::complete_named_cast_result_type("static_cast<undefined8>(raw)"),
              "undefined8");
    EXPECT_TRUE(source::SourceTextRewriter::complete_named_cast_result_type("static_cast<int4*>(p) + 1").empty());
}

TEST(SourceMaterializationTextRewrite, AdaptsExactDirectPointerArithmeticArguments) {
    std::string text = "void f() {\n"
                       "  undefined8* pointers[4];\n"
                       "  consume(pointers + 2);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall binding;
    binding.call_name = "consume";
    binding.exact_direct_call = true;
    binding.parameter_type_spellings = {"undefined8*"};
    binding.pointer_parameters = {true};
    binding.typed_object_pointer_parameters = {true};
    binding.pointer_pointee_type_spellings = {"undefined8"};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, std::span<const core::SourceMaterializationImportedFunctionCall>{&binding, 1U}));
    EXPECT_NE(text.find("consume(reinterpret_cast<undefined8*>(pointers + 2))"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsExplicitPointerArgumentsAndPointerResults) {
    std::string text = "void f(void_t* opaque) {\n"
                       "  undefined1** result;\n"
                       "  result = api::get((undefined1**)0x1234);\n"
                       "  api::callback(opaque);\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall get;
    get.call_name = "api::get";
    get.exact_direct_call = true;
    get.pointer_return = true;
    get.return_pointer_type = "void_t**";
    get.parameter_type_spellings = {"void_t**"};
    get.pointer_parameters = {true};
    get.typed_object_pointer_parameters = {true};
    get.pointer_pointee_type_spellings = {"void_t*"};
    core::SourceMaterializationImportedFunctionCall callback;
    callback.call_name = "api::callback";
    callback.exact_direct_call = true;
    callback.parameter_type_spellings = {"code*"};
    callback.pointer_parameters = {true};
    callback.typed_object_pointer_parameters = {false};
    const std::array bindings{get, callback};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, bindings));
    EXPECT_NE(text.find("reinterpret_cast<decltype(result)>(api::get(reinterpret_cast<void_t**>((undefined1**)0x1234)))"), std::string::npos) << text;
    EXPECT_NE(text.find("api::callback(reinterpret_cast<code*>(opaque))"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ResolvesRawCallResultAgainstActualEmittedDeclaration) {
    std::string text = "void f() {\n"
                       "  undefined8* frame;\n  undefined1** locale;\n  Object* object;\n"
                       "  frame = create_frame();\n"
                       "  locale = api::update_locale();\n"
                       "  object = typed_object();\n"
                       "  frame = unbound();\n"
                       "}";
    core::SourceMaterializationImportedFunctionCall frame;
    frame.call_name = "create_frame";
    frame.exact_direct_call = true;
    frame.pointer_return = true;
    frame.return_pointer_type = "undefined8*";
    frame.return_type_id = "type.frame.pointer";
    auto locale = frame;
    locale.call_name = "api::update_locale";
    locale.pointer_return = false;
    locale.return_pointer_type.clear();
    locale.return_type_id = "type.undefined8";
    auto object = frame;
    object.call_name = "typed_object";
    object.return_pointer_type = "Object*";
    const std::array bindings{frame, locale, object};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, bindings));
    EXPECT_NE(text.find("frame = ::re::address_result_cast<decltype(frame)>(create_frame());"),
              std::string::npos) << text;
    EXPECT_NE(text.find("locale = ::re::address_result_cast<decltype(locale)>(api::update_locale());"),
              std::string::npos) << text;
    EXPECT_NE(text.find("object = typed_object();"), std::string::npos) << text;
    EXPECT_NE(text.find("frame = unbound();"), std::string::npos) << text;
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_imported_function_calls(text, bindings)) << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsNativePointerLoadsAndAddressLabelCaseAtCalls) {
    std::string text = "void f(int8 base, void_t* callback) {\n"
                       "  acrt::consume(*(undefined1***)(base + 0x120));\n"
                       "  FUN_14000889c(callback);\n}";
    core::SourceMaterializationImportedFunctionCall load;
    load.call_name = "acrt::consume";
    load.exact_direct_call = true;
    load.parameter_type_spellings = {"void_t**"};
    load.pointer_parameters = {true};
    load.typed_object_pointer_parameters = {true};
    load.pointer_pointee_type_spellings = {"void_t*"};
    auto code = load;
    code.call_name = "FUN_14000889C";
    code.parameter_type_spellings = {"code*"};
    code.typed_object_pointer_parameters = {false};
    code.pointer_pointee_type_spellings = {""};
    const std::array bindings{load, code};
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, bindings));
    EXPECT_NE(text.find("acrt::consume(reinterpret_cast<void_t**>(*(undefined1***)(base + 0x120)))"), std::string::npos) << text;
    EXPECT_NE(text.find("FUN_14000889c(reinterpret_cast<code*>(callback))"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RepairsAddressValuedAssignmentsWithoutChangingStorage) {
    std::string text = "void f(void_t* raw, undefined1** input) {\n"
                       "  uint8 address;\n  undefined8 array[4];\n  int4* typed;\n  void_t** slot;\n"
                       "  address = array;\n  typed = raw;\n  slot = input;\n  raw = typed;\n}";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text));
    EXPECT_NE(text.find("address = reinterpret_cast<::std::uintptr_t>(array)"), std::string::npos) << text;
    EXPECT_NE(text.find("typed = static_cast<decltype(typed)>(raw)"), std::string::npos) << text;
    EXPECT_NE(text.find("slot = reinterpret_cast<decltype(slot)>(input)"), std::string::npos) << text;
    EXPECT_NE(text.find("raw = typed;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, PreservesPointerArithmeticAndCommaAssignmentAddressBits) {
    std::string text = "void f(uint4* p, uint4* q, int8 offset) {\n"
                       "  uint8 bits;\n"
                       "  bits = p + offset;\n"
                       "  bits = p - q;\n"
                       "  if ((bits = p, bits != 0)) {}\n"
                       "  bits = &qualified::global;\n"
                       "}";
    const auto pointer = [](std::string_view name) { return name == "&qualified::global"; };
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, {}, {}, pointer));
    EXPECT_NE(text.find("bits = reinterpret_cast<::std::uintptr_t>(p + offset);"), std::string::npos) << text;
    EXPECT_NE(text.find("bits = p - q;"), std::string::npos) << text;
    EXPECT_NE(text.find("bits = reinterpret_cast<::std::uintptr_t>(p), bits"), std::string::npos) << text;
    EXPECT_NE(text.find("bits = reinterpret_cast<::std::uintptr_t>(&qualified::global);"), std::string::npos) << text;
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_imported_function_calls(text, {}, {}, pointer)) << text;
}

TEST(SourceMaterializationTextRewrite, PreservesPointerBitsInTypedScalarStores) {
    std::string text = "void f(int8 base, uint4* input) {\n"
                       "  uint8 slots[2];\n"
                       "  uint4 narrow[2];\n"
                       "  *(uint8*)(base + 8) = input;\n"
                       "  slots[1] = input;\n"
                       "  object.address = input;\n"
                       "  narrow[1] = input;\n"
                       "}";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, {}, {}, {}, {}, {}, [](auto name) { return name == "object.address"; }));
    EXPECT_NE(text.find("*(uint8*)(base + 8) = reinterpret_cast<::std::uintptr_t>(input)"), std::string::npos) << text;
    EXPECT_NE(text.find("slots[1] = reinterpret_cast<::std::uintptr_t>(input)"), std::string::npos) << text;
    EXPECT_NE(text.find("object.address = reinterpret_cast<::std::uintptr_t>(input)"), std::string::npos) << text;
    EXPECT_NE(text.find("narrow[1] = input;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, KeepsFormalPointerTypesWhenParametersAreReturned) {
    std::string text = "void_t* f(void_t* param_1, int8 base) {\n"
                       "  undefined8* p;\n"
                       "  p = param_1;\n"
                       "  *(undefined8* *)((int8)base + 0x58) = param_1;\n"
                       "  return param_1;\n}";
    const auto declarations = source::SourceTextRewriter::collect_simple_declared_variables(text, 4096U);
    EXPECT_EQ(std::ranges::find(declarations, "param_1", &source::DeclaredVariable::name), declarations.end());
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, {}, {}, {}, {}, {}, {}, "void_t*"));
    EXPECT_NE(text.find("p = static_cast<decltype(p)>(param_1);"), std::string::npos) << text;
    EXPECT_NE(text.find("static_cast<::std::remove_reference_t<decltype(*(undefined8* *)((int8)base + 0x58))>>(param_1)"),
              std::string::npos) << text;
    EXPECT_NE(text.find("return param_1;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RepairsPointerValuedStoresAndReturnsAndTypedGlobalAddresses) {
    std::string text = "void_t** f(void_t* raw, undefined1** other, int8 base) {\n"
                       "  undefined8 array[4];\n"
                       "  game::address = array;\n"
                       "  *(undefined8**)(base + 8) = raw;\n"
                       "  return other;\n}";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, {}, {}, {}, {}, {}, [](auto name) { return name == "game::address"; }, "void_t**"));
    EXPECT_NE(text.find("game::address = reinterpret_cast<::std::uintptr_t>(array)"), std::string::npos) << text;
    EXPECT_NE(text.find("static_cast<::std::remove_reference_t<decltype(*(undefined8**)(base + 8))>>(raw)"), std::string::npos) << text;
    EXPECT_NE(text.find("return reinterpret_cast<void_t**>(other)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, KeepsStandardObjectToVoidPointerConversionImplicit) {
    std::string text = "void f() {\n"
                       "int8* object_address;\n"
                       "void_t* erased_address;\n"
                       "KERNEL32_DLL::UseTyped(erased_address);\n"
                       "KERNEL32_DLL::UseOpaque(object_address);\n"
                       "KERNEL32_DLL::UseOpaque(erased_address);\n"
                       "}";
    std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"UseOpaque", "KERNEL32_DLL::UseOpaque", "KERNEL32.DLL", "libs/kernel32.h",
         {"void_t*"}, {false}, {true}},
        {"UseTyped", "KERNEL32_DLL::UseTyped", "KERNEL32.DLL", "libs/kernel32.h",
         {"runtime_function*"}, {true}, {true}}};
    imports[0].pointer_pointee_type_spellings = {"void_t"};
    imports[0].void_pointer_parameters = {true};
    imports[1].pointer_pointee_type_spellings = {"runtime_function"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(
        text, imports));
    EXPECT_NE(text.find("UseOpaque(object_address)"), std::string::npos) << text;
    EXPECT_NE(text.find("UseOpaque(erased_address)"), std::string::npos) << text;
    EXPECT_NE(text.find("UseTyped(static_cast<runtime_function*>(erased_address))"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RestoresOnlyExplicitlyErasedPointersAtVerifiedImportCalls) {
    std::string text =
        "void f() { store((void_t *)&value, count, (void*)context); "
        "Library::store((type.pdb.primitive.void_pointer)&native_value, count, context); "
        "::Library::store(static_cast<void*>(value), count, context); "
        "Library::store(value, count, context); Other::store((void*)value, count, context); "
        "Library::store((void*)value != nullptr, count, context); "
        "Library::store((const void*)value, count, context); "
        "Library::store((void*)value, make<int, int>(), context); }";
    const std::vector<core::SourceMaterializationImportedFunctionCall> imports{
        {"store", "Library::store", "LIBRARY.DLL", "libs/library.h",
         {"::api::OutputPointer", "int4", "void*"}, {true, false, false}}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
    EXPECT_NE(text.find("Library::store(static_cast<::api::OutputPointer>((void_t *)&value), count, (void*)context)"),
              std::string::npos) << text;
    EXPECT_NE(text.find("Library::store(static_cast<::api::OutputPointer>"
                        "((type.pdb.primitive.void_pointer)&native_value), count, context)"),
              std::string::npos) << text;
    EXPECT_NE(text.find("::Library::store(static_cast<::api::OutputPointer>(static_cast<void*>(value)), count, context)"),
              std::string::npos) << text;
    for (const auto unchanged : {"Library::store(value, count, context)",
                                 "Other::store((void*)value, count, context)",
                                 "Library::store((void*)value != nullptr, count, context)",
                                 "Library::store((const void*)value, count, context)",
                                 "Library::store((void*)value, make<int, int>(), context)"})
        EXPECT_NE(text.find(unchanged), std::string::npos) << text;
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_imported_function_calls(text, imports));
}

TEST(SourceMaterializationTextRewrite, AddsHiddenReturnParameterFromRecoveredAbiMetadata) {
    std::string declaration =
        "result_type __cdecl build_result(input_type* param_1, int4 param_2)";

    EXPECT_TRUE(source::SourceTextRewriter::add_hidden_return_pointer_parameter(
        declaration, "build_result", true));
    EXPECT_EQ(declaration,
              "result_type* __cdecl build_result(result_type* __return_storage_ptr__, input_type* param_1, "
              "int4 param_2)");
}

TEST(SourceMaterializationTextRewrite, DoesNotInferHiddenReturnFromBodySpellingWithoutAbiMetadata) {
    std::string declaration = "result_type __cdecl build_result(input_type* param_1)";

    EXPECT_FALSE(source::SourceTextRewriter::add_hidden_return_pointer_parameter(
        declaration, "build_result", false));
    EXPECT_EQ(declaration, "result_type __cdecl build_result(input_type* param_1)");
}

TEST(SourceMaterializationTextRewrite, KeepsPointerReturnTypeWhenAddingMissingHiddenParameter) {
    std::string declaration = "result_type* __cdecl build_result(input_type* param_1)";

    EXPECT_TRUE(source::SourceTextRewriter::add_hidden_return_pointer_parameter(
        declaration, "build_result", true));
    EXPECT_EQ(declaration,
              "result_type* __cdecl build_result(result_type* __return_storage_ptr__, input_type* param_1)");
}

TEST(SourceMaterializationTextRewrite, DoesNotMistakeTypeSpellingForAnExistingHiddenParameter) {
    std::string declaration = "result_type __cdecl build_result(rethidden_type* param_1)";

    EXPECT_TRUE(source::SourceTextRewriter::add_hidden_return_pointer_parameter(
        declaration, "build_result", true));
    EXPECT_EQ(declaration,
              "result_type* __cdecl build_result(result_type* __return_storage_ptr__, rethidden_type* param_1)");
}

TEST(SourceMaterializationTextRewrite, KeepsAnAlreadyExplicitHiddenReturnParameterUnchanged) {
    std::string declaration =
        "result_type* __cdecl build_result(result_type* __return_storage_ptr__, input_type* param_1)";
    EXPECT_FALSE(source::SourceTextRewriter::add_hidden_return_pointer_parameter(
        declaration, "build_result", true));
    EXPECT_EQ(declaration,
              "result_type* __cdecl build_result(result_type* __return_storage_ptr__, input_type* param_1)");
}

TEST(SourceMaterializationTextRewrite, NormalizesLegacyHiddenReturnParameterName) {
    std::string declaration =
        "result_type* __cdecl build_result(result_type* rethidden, input_type* param_1)";

    EXPECT_TRUE(source::SourceTextRewriter::add_hidden_return_pointer_parameter(
        declaration, "build_result", true));
    EXPECT_EQ(declaration,
              "result_type* __cdecl build_result(result_type* __return_storage_ptr__, input_type* param_1)");
}

TEST(SourceMaterializationTextRewrite, RewritesWiderSubpiecesAsBoundedOffsetReads) {
    std::string text =
        "void f() { auto first = record.first._0_8_; auto field = record.child._18_2_; "
        "auto array_value = values[2]._1_4_; // ignored._0_8_\n"
        "const char* note = \"text._18_2_\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_subpiece_accesses(text, 4096U));
    EXPECT_NE(text.find("re::subpiece<0U, 8U>(record.first)"), std::string::npos) << text;
    EXPECT_NE(text.find("re::subpiece<18U, 2U>(record.child)"), std::string::npos) << text;
    EXPECT_NE(text.find("re::subpiece<1U, 4U>(values[2])"), std::string::npos) << text;
    EXPECT_NE(text.find("// ignored._0_8_"), std::string::npos) << text;
    EXPECT_NE(text.find("\"text._18_2_\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, UsesScalarCastForIntegralMaterializedSubpieceProxies) {
    std::string text =
        "void f() { auto low = reinterpret_cast<uint8>(record._0_4_); "
        "auto pointer = reinterpret_cast<void_t*>(record._0_4_); "
        "auto wide = reinterpret_cast<uint8>(record._0_16_); "
        "// reinterpret_cast<uint8>(ignored._0_4_)\n"
        "const char* note = \"reinterpret_cast<uint8>(ignored._0_4_)\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_subpiece_accesses(text, 4096U));
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_invalid_integral_reinterpret_casts(text, 4096U));
    EXPECT_NE(text.find("static_cast<uint8>(re::subpiece<0U, 4U>(record))"), std::string::npos)
        << text;
    EXPECT_NE(text.find("reinterpret_cast<void_t*>(re::subpiece<0U, 4U>(record))"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("reinterpret_cast<uint8>(re::subpiece<0U, 16U>(record))"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("// reinterpret_cast<uint8>(ignored._0_4_)"), std::string::npos) << text;
    EXPECT_NE(text.find("\"reinterpret_cast<uint8>(ignored._0_4_)\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, WidensAnExplicitIntegerWithStaticCast) {
    std::string text = "void f() { consume(reinterpret_cast<uint8>((uint4)word)); "
                       "consume(reinterpret_cast<uint8>((uint4*)word)); "
                       "consume(reinterpret_cast<uint8>((uint4)count + pointer)); "
                       "consume(reinterpret_cast<uint8>((other::uint4)pointer)); "
                       "consume(custom_reinterpret_cast<uint8>((uint4)word)); }";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_invalid_integral_reinterpret_casts(text, 4096U));
    EXPECT_NE(text.find("static_cast<uint8>((uint4)word)"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<uint8>((uint4*)word)"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<uint8>((uint4)count + pointer)"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<uint8>((other::uint4)pointer)"), std::string::npos) << text;
    EXPECT_NE(text.find("custom_reinterpret_cast<uint8>((uint4)word)"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RewritesSixteenByteVectorLanesAsSubpieceViews) {
    std::string text =
        "void f() { vector._16_16_ = lane; vector._0_16_ = lane; auto low_lane = vector._0_16_; "
        "// ignored._16_16_\n const char* note = \"text._0_16_\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_subpiece_accesses(text, 4096U));
    EXPECT_NE(text.find("re::subpiece<16U, 16U>(vector) = lane"), std::string::npos) << text;
    EXPECT_NE(text.find("re::subpiece<0U, 16U>(vector) = lane"), std::string::npos) << text;
    EXPECT_NE(text.find("re::subpiece<0U, 16U>(vector)"), std::string::npos) << text;
    EXPECT_NE(text.find("// ignored._16_16_"), std::string::npos) << text;
    EXPECT_NE(text.find("\"text._0_16_\""), std::string::npos) << text;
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

/// Lowers missing raw-byte members reached through an indexed structure array using the selected element's address.
TEST(SourceMaterializationTextRewrite, RewritesRawOffsetMembersThroughArrayElementAccess) {
    std::string text = "void f(Handle* items, uint4 index) { items[index].field_0x3d &= 0xfb; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_offset_members(text, 4096U));
    EXPECT_NE(text.find("(*((::std::uint8_t*)(&( items[index])) + 61U)) &= 0xfb"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RestoresNestedMembersFromByteBackedAggregateFields) {
    std::string text =
        "void f(Ptd* param_1) { (param_1->_setloc_data)._cachein[0] = L'C'; "
        "auto raw = param_1->_setloc_data; } // param_1->_setloc_data._ignored\n"
        "const char* note = \"param_1->_setloc_data._ignored\";";
    const std::array members{source::OmittedAggregateMemberAccess{
        .root_name = "param_1", .member_name = "_setloc_data", .aggregate_type = "QualifiedLocaleData",
        .root_is_pointer = true}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_omitted_aggregate_member_accesses(text, members, 4096U));
    EXPECT_NE(text.find("(*static_cast<QualifiedLocaleData*>(static_cast<void*>(&param_1->_setloc_data)))"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("auto raw = param_1->_setloc_data"), std::string::npos) << text;
    EXPECT_NE(text.find("// param_1->_setloc_data._ignored"), std::string::npos) << text;
    EXPECT_NE(text.find("\"param_1->_setloc_data._ignored\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RestoresAddressTypeForByteBackedAggregateField) {
    std::string text = "void f(CatchableType* param_4) { AdjustPointer(object, &param_4->thisDisplacement); }";
    const std::array members{source::OmittedAggregateMemberAccess{
        .root_name = "param_4", .member_name = "thisDisplacement", .aggregate_type = "PMD",
        .root_is_pointer = true}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_omitted_aggregate_member_accesses(text, members, 4096U));
    EXPECT_NE(text.find("AdjustPointer(object, static_cast<PMD*>(static_cast<void*>(&param_4->thisDisplacement)))"),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, RecoversTypedPointerLocalsForAggregateAccessRepairs) {
    const std::string text =
        "void f() {\n"
        "  IMAGE::SECTION_HEADER* pIVar1;\n"
        "  uint4 index;\n"
        "  pIVar1 = (IMAGE::SECTION_HEADER*)(base + index);\n"
        "}";
    const auto declarations = SourceTextRewriter::collect_simple_declared_variables(text, 4096U);
    const auto local = std::ranges::find_if(declarations, [](const auto& item) {
        return item.name == "pIVar1";
    });
    ASSERT_NE(local, declarations.end());
    EXPECT_EQ(local->type_spelling, "IMAGE::SECTION_HEADER*");
}

TEST(SourceMaterializationTextRewrite, CollectsCStyleCastTypesOnlyFromCode) {
    const std::string text =
        "void f(int8 value) { target((winnt_h::LARGE::INTEGER)value); "
        "auto pointer = (IMAGE::SECTION_HEADER*)(base + 4); "
        "// (comment::Type)value\n const char* note = \"(literal::Type)value\"; }";
    const auto spellings = SourceTextRewriter::collect_simple_c_style_cast_type_spellings(text, 4096U);
    EXPECT_EQ(spellings, (std::vector<std::string>{"winnt_h::LARGE::INTEGER", "IMAGE::SECTION_HEADER*"}));
}

/// Keeps a Ghidra fallback spelling when the selected imported type declares that member.
TEST(SourceMaterializationTextRewrite, PreservesDeclaredRawOffsetMemberNames) {
    std::string text = "void f(Ped_* param_1) { param_1->field_0x18 = 3; param_1->field_0x20 = 4; }";
    constexpr std::array<std::string_view, 1> declared_members{"field_0x18"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_offset_members(text, 4096U, declared_members));
    EXPECT_NE(text.find("param_1->field_0x18 = 3"), std::string::npos) << text;
    EXPECT_NE(text.find("(*((::std::uint8_t*)(param_1) + 32U)) = 4"), std::string::npos) << text;
}

/// Rewrites a stale synthetic offset member to the current source name when a rename preserved its layout offset.
TEST(SourceMaterializationTextRewrite, ResolvesRenamedRawOffsetMembersBeforeByteFallback) {
    std::string text = "void f(Ped_* param_1) { param_1->field_0x18 = 3; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_raw_offset_members(
        text, 4096U, {}, [](std::string_view receiver, std::string_view member, bool pointer) {
            return receiver == "param_1" && member == "field_0x18" && pointer ? std::string{"index"} : std::string{};
        }));
    EXPECT_NE(text.find("param_1->index = 3"), std::string::npos) << text;
    EXPECT_EQ(text.find("std::uint8_t"), std::string::npos) << text;
}

/// Makes fixed vector-byte locals assignable while leaving comments, literals, and multidimensional buffers intact.
TEST(SourceMaterializationTextRewrite, WrapsFixedUndefinedByteArraysForVectorAssignments) {
    std::string text =
        "void f() { undefined1 auVar1 [32]; uint8_t bytes[8]; undefined1 (*vector_ptr) [16]; "
        "undefined1 (*array_ptr)[32] = (undefined1 (*)[32])&auVar1; uint8_t (*byte_ptr)[8]; "
        "undefined1 matrix[4][2]; *(undefined8 *)auVar1; *(undefined8 *)*array_ptr; "
        "auto cookie_bits = reinterpret_cast<uint8>(auVar1); "
        "*(uint4 *)*byte_ptr; "
        "auVar1 = vmovntdq_avx(auVar1); // undefined1 ignored[16];\n"
        "const char* note = \"undefined1 text[16];\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_fixed_undefined1_arrays(text, 4096U));
    EXPECT_NE(text.find("re::array<undefined1, 32U> auVar1"), std::string::npos) << text;
    EXPECT_NE(text.find("re::array<uint8_t, 8U> bytes"), std::string::npos) << text;
    EXPECT_NE(text.find("re::array<undefined1, 16U>* vector_ptr"), std::string::npos) << text;
    EXPECT_NE(text.find("re::array<undefined1, 32U>* array_ptr"), std::string::npos) << text;
    EXPECT_NE(text.find("(re::array<undefined1, 32U>*) auVar1.data()"), std::string::npos) << text;
    EXPECT_NE(text.find("*(undefined8 *) auVar1.data()"), std::string::npos) << text;
    EXPECT_NE(text.find("*(undefined8 *) (*array_ptr).data()"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<uint8>(auVar1.data())"), std::string::npos) << text;
    EXPECT_NE(text.find("*(uint4 *) (*byte_ptr).data()"), std::string::npos) << text;
    EXPECT_NE(text.find("undefined1 matrix[4][2]"), std::string::npos) << text;
    EXPECT_NE(text.find("// undefined1 ignored[16];"), std::string::npos) << text;
    EXPECT_NE(text.find("\"undefined1 text[16];\""), std::string::npos) << text;
}

/// Normalizes decompiler byte-array pointer spellings into valid C++ pointer-to-wrapper declarations.
TEST(SourceMaterializationTextRewrite, WrapsReversedFixedUndefinedByteArrayPointerDeclarations) {
    std::string text =
        "void f() { undefined1[32]* pauVar3; undefined1 [4] * pauVar4; "
        "undefined1 matrix[4][2]; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_fixed_undefined1_arrays(text, 4096U));
    EXPECT_NE(text.find("re::array<undefined1, 32U>* pauVar3;"), std::string::npos) << text;
    EXPECT_NE(text.find("re::array<undefined1, 4U>* pauVar4;"), std::string::npos) << text;
    EXPECT_NE(text.find("undefined1 matrix[4][2]"), std::string::npos) << text;
}

/// Normalizes reversed array-pointer type spellings used in C-style casts before C++ parses the expression.
TEST(SourceMaterializationTextRewrite, RewritesReversedFixedUndefinedByteArrayPointerCasts) {
    std::string text =
        "void f() { undefined1 bytes[32]; consume((undefined1[32]*) bytes); }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_fixed_undefined1_arrays(text, 4096U));
    EXPECT_NE(text.find("consume((re::array<undefined1, 32U>*) bytes.data())"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, NormalizesReversedArrayPointersInsideCallbackTypeIds) {
    std::string text =
        "void f(void* target) { "
        "auto callback = reinterpret_cast<int4 (*)(uint4,undefined1[32]*,::undefined1[16]**,uint8)>(target); "
        "auto last = reinterpret_cast<int4 (*)(uint4,undefined1[32]*)>(target); "
        "/* undefined1[32]* */ }";
    ASSERT_TRUE(source::SourceTextRewriter::rewrite_fixed_undefined1_arrays(text, 4096U));
    EXPECT_NE(text.find("int4 (*)(uint4,re::array<undefined1, 32U>*,::re::array<undefined1, 16U>**,uint8)"),
              std::string::npos) << text;
    EXPECT_NE(text.find("int4 (*)(uint4,re::array<undefined1, 32U>*)"), std::string::npos) << text;
    EXPECT_NE(text.find("/* undefined1[32]* */"), std::string::npos) << text;
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_fixed_undefined1_arrays(text, 4096U));
}

TEST(SourceMaterializationTextRewrite, PreservesIndirectionInReversedPointerToArrayTypes) {
    std::string text = "void f(void* raw) { undefined1[16]** slot; "
                       "slot = (undefined1[16]* *)raw; consume((void*)slot); }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_fixed_undefined1_arrays(text, 4096U));
    EXPECT_EQ(text, "void f(void* raw) { re::array<undefined1, 16U>** slot; "
                    "slot = (re::array<undefined1, 16U>**)raw; consume((void*)slot); }");
}

/// Moves a non-lvalue integer reinterpret cast onto the pointer value being stored.
TEST(SourceMaterializationTextRewrite, MovesIntegerReinterpretCastFromAssignmentTargetToValue) {
    std::string text =
        "void f(undefined8 slots[2], void_t* value, int index) { "
        "reinterpret_cast<undefined8>(slots[index]) = value; "
        "// reinterpret_cast<undefined8>(ignored) = value;\n"
        "const char* note = \"reinterpret_cast<undefined8>(ignored) = value;\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_integer_casted_assignment_targets(text, 4096U));
    EXPECT_NE(text.find("slots[index] = reinterpret_cast<undefined8>( value);"), std::string::npos) << text;
    EXPECT_NE(text.find("// reinterpret_cast<undefined8>(ignored) = value;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"reinterpret_cast<undefined8>(ignored) = value;\""), std::string::npos) << text;
}

/// Emits one native underlying-type cast when an enum class is used as an array subscript.
TEST(SourceMaterializationTextRewrite, CastsDeclaredEnumVariablesUsedAsArrayIndices) {
    std::string text =
        "void f(array_index index, array_index other) { auto a = table[index]; auto b = table[other + 1]; "
        "// table[index]\nconst char* note = \"table[index]\"; }";
    const std::array<std::string, 1> enum_variables{"index"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_enum_class_array_indices(text, enum_variables, 4096U));
    EXPECT_NE(text.find("table[static_cast<::std::underlying_type_t<decltype(index)>>(index)]"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("table[other + 1]"), std::string::npos) << text;
    EXPECT_NE(text.find("// table[index]"), std::string::npos) << text;
    EXPECT_NE(text.find("\"table[index]\""), std::string::npos) << text;
}

/// Recovers enum-class locals synthesized by decompilation even when the persisted variable map omits them.
TEST(SourceMaterializationTextRewrite, FindsEnumClassTemporaryDeclarationsForArrayIndexRepair) {
    std::string text =
        "void f() {\n"
        "  _anon_391CF84C::module_id _Var7;\n"
        "  int4 ordinary_index;\n"
        "  auto first = table[_Var7];\n"
        "  auto second = table[ordinary_index];\n"
        "  // _anon_391CF84C::module_id ignored;\n"
        "  const char* note = \"_anon_391CF84C::module_id ignored;\";\n"
        "}\n";
    const auto enum_variables = source::SourceTextRewriter::collect_declared_variables_of_type(
        text, [](std::string_view type) { return type == "_anon_391CF84C::module_id"; }, 4096U);

    ASSERT_EQ(enum_variables, (std::vector<std::string>{"_Var7"}));
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_enum_class_array_indices(text, enum_variables, 4096U));
    EXPECT_NE(text.find("table[static_cast<::std::underlying_type_t<decltype(_Var7)>>(_Var7)]"), std::string::npos)
        << text;
    EXPECT_NE(text.find("table[ordinary_index]"), std::string::npos) << text;
    EXPECT_NE(text.find("// _anon_391CF84C::module_id ignored;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"_anon_391CF84C::module_id ignored;\""), std::string::npos) << text;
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
        {"WriteFile", "KERNEL32_DLL::WriteFile", "KERNEL32.DLL", "libs/kernel32.h",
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

TEST(SourceMaterializationTextRewrite, QualifiesTheWholeResolvedGlobalReference) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void update() {\n"
                     "  use(parts::table, data::parts::table, ::data::parts::table);\n"
                     "  use(table, other::table, item.table, item->table);\n"
                     "  use(::parts::table, wrongparts::table, table::key);\n"
                     "  // parts::table\n"
                     "  use(\"parts::table\");\n"
                     "}\n";
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                             "table", "data::parts::table", {}});

    const auto rewritten = materializer.rewrite_function_source(std::move(request));
    ASSERT_TRUE(rewritten.has_value());
    EXPECT_EQ(rewritten->source,
              "void update() {\n"
              "  use(data::parts::table, data::parts::table, ::data::parts::table);\n"
              "  use(data::parts::table, other::table, item.table, item->table);\n"
              "  use(::parts::table, wrongparts::table, table::key);\n"
              "  // parts::table\n"
              "  use(\"parts::table\");\n"
              "}\n");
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

TEST(SourceMaterializationTextRewrite, AppliesLargeOrderedIdentifierEditRunsWithinRewriteBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source.reserve(200000U);
    for (std::size_t index{}; index < 20000U; ++index)
        request.source += "alpha beta gamma delta;\n";
    request.source += "// alpha beta gamma delta\nconst char* note = \"alpha beta gamma delta\";\n";
    request.maximum_rewrite_work_bytes = 4U * 1024U * 1024U;
    request.edits = {
        {core::SourceMaterializationFunctionTextEditKind::identifier, "alpha", "beta", {}},
        {core::SourceMaterializationFunctionTextEditKind::identifier, "beta", "gamma", {}},
        {core::SourceMaterializationFunctionTextEditKind::identifier, "gamma", "delta", {}},
        {core::SourceMaterializationFunctionTextEditKind::identifier, "delta", "renamed", {}},
    };

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("// alpha beta gamma delta"), std::string::npos);
    EXPECT_NE(rewritten->source.find("\"alpha beta gamma delta\""), std::string::npos);
    EXPECT_EQ(rewritten->source.find("alpha beta gamma delta;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("renamed renamed renamed renamed;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, AppliesManyLocalTypeOverridesWithinRewriteBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() {\nint alpha;\nint beta;\nint gamma;\nint delta;\n";
    for (std::size_t index{}; index < 15000U; ++index)
        request.source += "// padding remains unchanged\n";
    request.source += "}\n";
    request.maximum_rewrite_work_bytes = 4U * 1024U * 1024U;
    request.edits = {
        {core::SourceMaterializationFunctionTextEditKind::local_declaration, "alpha", "long alpha", "f"},
        {core::SourceMaterializationFunctionTextEditKind::local_declaration, "beta", "long beta", "f"},
        {core::SourceMaterializationFunctionTextEditKind::local_declaration, "gamma", "long gamma", "f"},
        {core::SourceMaterializationFunctionTextEditKind::local_declaration, "delta", "long delta", "f"},
    };

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("long alpha;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("long beta;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("long gamma;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("long delta;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, AppliesManyResolvedGlobalNamesWithinRewriteBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() {\n";
    for (std::size_t index{}; index < 150U; ++index) {
        const auto suffix = std::format("{:03}", index);
        const auto name = "global_" + suffix;
        const core::SourceMaterializationFunctionTextEdit edit{
            core::SourceMaterializationFunctionTextEditKind::global_reference, name, "globals::" + name, {}};
        // Each markup occurrence can produce an identical resolved-global edit. Keep the batch deliberately
        // duplicate-heavy so the test reflects the shape of large materialized functions.
        request.edits.push_back(edit);
        request.edits.push_back(edit);
        request.source += "    " + name + ";\n";
    }
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference, "shared_global",
                             "globals::first_owner", {}});
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference, "shared_global",
                             "globals::second_owner", {}});
    request.source += "    shared_global;\n";
    for (std::size_t index{}; index < 16000U; ++index)
        request.source += "    // bounded rewrite padding\n";
    request.source += "    // global_000 remains in this comment\n";
    request.source += "    const char* text = \"global_001 remains in this literal\";\n";
    request.source += "    object.global_002;\n";
    request.source += "    other::global_003;\n";
    request.source += "}\n";
    request.maximum_rewrite_work_bytes = 32U * 1024U * 1024U;

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("globals::global_000;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("globals::first_owner;"), std::string::npos);
    EXPECT_EQ(rewritten->source.find("globals::second_owner;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("// global_000 remains in this comment"), std::string::npos);
    EXPECT_NE(rewritten->source.find("\"global_001 remains in this literal\""), std::string::npos);
    EXPECT_NE(rewritten->source.find("object.global_002;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("other::global_003;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, AppliesLargeOrderedGlobalRenameChainsWithinRewriteBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() { old_first; ";
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                             "old_first", "old_second", {}});
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                             "old_second", "globals::final_value", {}});
    for (std::size_t index{}; index < 32766U; ++index) {
        const auto suffix = std::format("{:05}", index);
        const auto name = "global_" + suffix;
        request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                 name, "globals::" + name, {}});
        if (index < 3581U)
            request.source += name + "; ";
    }
    request.source += std::string(60154U - request.source.size(), ' ');
    request.maximum_rewrite_work_bytes = 512U * 1024U * 1024U;
    ASSERT_FALSE(source::SourceTextRewriter::can_batch_global_references(request.edits));
    const auto batch_plan = source::SourceTextRewriter::plan_global_reference_batches(request.edits);
    ASSERT_TRUE(batch_plan.has_value());
    ASSERT_EQ(batch_plan->size(), 2U);
    EXPECT_EQ((*batch_plan)[0].begin, 0U);
    EXPECT_EQ((*batch_plan)[0].count, 1U);
    EXPECT_EQ((*batch_plan)[1].begin, 1U);
    EXPECT_EQ((*batch_plan)[1].count, 32767U);

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("globals::final_value;"), std::string::npos);
    EXPECT_EQ(rewritten->source.find("old_first;"), std::string::npos);
    EXPECT_EQ(rewritten->source.find("old_second;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("globals::global_00000;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("globals::global_03580;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, AppliesLongResolvedGlobalRenameCascadeWithinRewriteBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() { global_0000; ";
    constexpr std::size_t rename_count = 3000U;
    for (std::size_t index{}; index < rename_count; ++index) {
        const auto current = std::format("global_{:04}", index);
        const auto next = index + 1U == rename_count ? std::string{"final_global"}
                                                     : std::format("global_{:04}", index + 1U);
        request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                 current, next, {}});
    }
    request.source += std::string(60154U - request.source.size(), ' ');

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("final_global;"), std::string::npos) << rewritten->source;
    EXPECT_EQ(rewritten->source.find("global_0000;"), std::string::npos) << rewritten->source;
}

TEST(SourceMaterializationTextRewrite, BatchesGlobalRenameRunsAroundUnsupportedGlobalSpellings) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() { global_0000; special::item[0]; ";
    constexpr std::size_t rename_count = 3000U;
    for (std::size_t index{}; index < rename_count; ++index) {
        const auto current = std::format("global_{:04}", index);
        const auto next = index + 1U == rename_count ? std::string{"final_global"}
                                                     : std::format("global_{:04}", index + 1U);
        request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                 current, next, {}});
        if (index == 1499U)
            request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                     "special::item[0]", "renamed::item[0]", {}});
    }
    request.source += std::string(60154U - request.source.size(), ' ');

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("final_global;"), std::string::npos) << rewritten->source;
    EXPECT_NE(rewritten->source.find("renamed::item[0];"), std::string::npos) << rewritten->source;
}

TEST(SourceMaterializationTextRewrite, SkipsEmptyGlobalReferenceTargetsBeforeChargingSourceWork) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() { global_0000; }";
    request.source += std::string(40U * 1024U - request.source.size(), ' ');
    request.maximum_rewrite_work_bytes = 256U * 1024U;
    for (std::size_t index{}; index < 3000U; ++index)
        request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                 {}, std::format("globals::unused_{:04}", index), {}});
    request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                             "global_0000", "final_global", {}});

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("final_global;"), std::string::npos) << rewritten->source;
}

TEST(SourceMaterializationTextRewrite, OrderedGlobalPassMatchesSequentialQualifiedReferenceSemantics) {
    const source::SourceMaterializationService materializer;
    const std::string original =
        "void f() { a; b; a::value; ::a::value; other::value; obj.value; obj->value; "
        "shared; outer::a::value; } // a::value\n"
        "const char* text = \"shared a::value\";\n";
    const std::vector<core::SourceMaterializationFunctionTextEdit> edits{
        {core::SourceMaterializationFunctionTextEditKind::global_reference, "a", "b", {}},
        {core::SourceMaterializationFunctionTextEditKind::global_reference, "b", "c", {}},
        {core::SourceMaterializationFunctionTextEditKind::global_reference, "value", "scope::renamed", {}},
        {core::SourceMaterializationFunctionTextEditKind::global_reference, "a::value", "root::first", {}},
        {core::SourceMaterializationFunctionTextEditKind::global_reference, "root::first", "root::final", {}},
        {core::SourceMaterializationFunctionTextEditKind::global_reference, "shared", "first_owner", {}},
        {core::SourceMaterializationFunctionTextEditKind::global_reference, "shared", "second_owner", {}},
    };
    auto sequential = original;
    for (const auto& edit : edits) {
        auto rewritten = source::SourceTextRewriter::replace_identifier_bounded(
            std::move(sequential), edit.target, edit.replacement, 4096U, true);
        ASSERT_TRUE(rewritten.has_value());
        sequential = std::move(*rewritten);
    }

    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = original;
    request.edits = edits;
    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_EQ(rewritten->source, sequential);
}

TEST(SourceMaterializationTextRewrite, BatchesSimpleGlobalsAroundQualifiedGlobalEdits) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() {\n";
    for (std::size_t index{}; index < 220U; ++index) {
        const auto suffix = std::format("{:03}", index);
        const auto name = "global_" + suffix;
        request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                 name, "globals::" + name, {}});
        if (index == 110U)
            request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                     "engine::legacy_global", "engine::current_global", {}});
        request.source += "    " + name + ";\n";
    }
    request.source += "    engine::legacy_global;\n";
    request.source += std::string(60154U - request.source.size(), ' ');
    request.maximum_rewrite_work_bytes = 32U * 1024U * 1024U;

    const auto batch_plan = source::SourceTextRewriter::plan_global_reference_batches(request.edits);
    ASSERT_TRUE(batch_plan.has_value());
    ASSERT_EQ(batch_plan->size(), 3U);
    EXPECT_EQ((*batch_plan)[0].count, 111U);
    EXPECT_EQ((*batch_plan)[1].count, 1U);
    EXPECT_EQ((*batch_plan)[2].count, 109U);

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("globals::global_000;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("globals::global_219;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("engine::current_global;"), std::string::npos);
    EXPECT_EQ(rewritten->source.find("engine::legacy_global;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, BatchesManyQualifiedGlobalReferencesWithinRewriteBudget) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() {\n";
    for (std::size_t index{}; index < 300U; ++index) {
        const auto suffix = std::format("{:04}", index);
        const auto name = "global_" + suffix;
        const auto target = "source_namespace::" + name;
        request.edits.push_back({core::SourceMaterializationFunctionTextEditKind::global_reference,
                                 target, "globals::" + name, {}});
        request.source += "    " + target + ";\n";
    }
    request.source += std::string(60000U - request.source.size(), ' ');
    request.source += "\n    // source_namespace::global_0000 remains in a comment\n"
                      "    const char* text = \"source_namespace::global_0001\";\n"
                      "    object.source_namespace::global_0002;\n"
                      "}\n";
    request.maximum_rewrite_work_bytes = 2U * 1024U * 1024U;

    const auto batch_plan = source::SourceTextRewriter::plan_global_reference_batches(request.edits);
    ASSERT_TRUE(batch_plan.has_value());
    ASSERT_EQ(batch_plan->size(), 1U);
    EXPECT_EQ(batch_plan->front().count, request.edits.size());
    EXPECT_TRUE(source::SourceTextRewriter::can_batch_global_references(request.edits));

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("globals::global_0000;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("globals::global_0299;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("// source_namespace::global_0000 remains in a comment"), std::string::npos);
    EXPECT_NE(rewritten->source.find("\"source_namespace::global_0001\""), std::string::npos);
    EXPECT_NE(rewritten->source.find("object.source_namespace::global_0002;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, PreservesQualifiedGlobalRenameCascadesAndBoundaries) {
    using Edit = core::SourceMaterializationFunctionTextEdit;
    using Kind = core::SourceMaterializationFunctionTextEditKind;
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() { old_scope::symbol; new_scope::symbol; independent::value; "
                     "::engine::rooted; outer::engine::symbol; object.engine::member; "
                     "engine::symbol::field; // old_scope::symbol\n"
                     "const char* text = \"old_scope::symbol\"; }";
    request.edits = {
        {Kind::global_reference, "old_scope::symbol", "new_scope::symbol", {}},
        {Kind::global_reference, "new_scope::symbol", "final_scope::symbol", {}},
        {Kind::global_reference, "independent::value", "globals::value", {}},
        {Kind::global_reference, "engine::rooted", "globals::rooted", {}},
        {Kind::global_reference, "engine::symbol", "globals::symbol", {}},
    };

    const auto plan = source::SourceTextRewriter::plan_global_reference_batches(request.edits);
    ASSERT_TRUE(plan.has_value());
    ASSERT_EQ(plan->size(), 2U);
    EXPECT_EQ((*plan)[0].count, 1U); // The first rename introduces the second target.
    EXPECT_EQ((*plan)[1].count, 4U);
    EXPECT_TRUE(source::SourceTextRewriter::can_batch_global_references(
        std::span<const Edit>{request.edits}.subspan((*plan)[1].begin, (*plan)[1].count)));

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("final_scope::symbol; final_scope::symbol;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("globals::value;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("::globals::rooted;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("outer::engine::symbol;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("object.engine::member;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("engine::symbol::field;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("// old_scope::symbol"), std::string::npos);
    EXPECT_NE(rewritten->source.find("\"old_scope::symbol\""), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, KeepsOverlappingQualifiedGlobalEditsOrdered) {
    using Edit = core::SourceMaterializationFunctionTextEdit;
    using Kind = core::SourceMaterializationFunctionTextEditKind;
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = "void f() { a::b; b::c; independent::value; }";
    request.edits = {
        {Kind::global_reference, "a::b", "first::replacement", {}},
        {Kind::global_reference, "b::c", "second::replacement", {}},
        {Kind::global_reference, "independent::value", "globals::value", {}},
    };

    EXPECT_FALSE(source::SourceTextRewriter::can_batch_global_references(request.edits));
    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_TRUE(rewritten.has_value()) << (rewritten ? "" : rewritten.error().message);
    EXPECT_NE(rewritten->source.find("first::replacement;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("second::replacement;"), std::string::npos);
    EXPECT_NE(rewritten->source.find("globals::value;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, KeepsQualifiedAndSimpleGlobalRenameDependenciesOrdered) {
    using Edit = core::SourceMaterializationFunctionTextEdit;
    using Kind = core::SourceMaterializationFunctionTextEditKind;
    const std::vector<Edit> edits{
        {Kind::global_reference, "simple_name", "engine::qualified_name", {}},
        {Kind::global_reference, "engine::qualified_name", "engine::renamed_name", {}},
        {Kind::global_reference, "independent_name", "engine::independent_name", {}},
    };

    const auto plan = source::SourceTextRewriter::plan_global_reference_batches(edits);

    ASSERT_TRUE(plan.has_value());
    ASSERT_EQ(plan->size(), 3U);
    EXPECT_EQ((*plan)[0].begin, 0U);
    EXPECT_EQ((*plan)[0].count, 1U);
    EXPECT_EQ((*plan)[1].begin, 1U);
    EXPECT_EQ((*plan)[1].count, 1U);
    EXPECT_EQ((*plan)[2].begin, 2U);
    EXPECT_EQ((*plan)[2].count, 1U);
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

TEST(SourceMaterializationTextRewrite, ReportsTheRewriteStageWhenWorkBudgetIsExceeded) {
    const source::SourceMaterializationService materializer;
    core::SourceMaterializationFunctionTextRewriteRequest request;
    request.source = std::string(1024U, 'x');
    request.maximum_rewrite_work_bytes = 1024U;
    request.edits.push_back(
        {core::SourceMaterializationFunctionTextEditKind::identifier, "old_name", "new_name", {}});

    const auto rewritten = materializer.rewrite_function_source(std::move(request));

    ASSERT_FALSE(rewritten.has_value());
    EXPECT_NE(rewritten.error().message.find("stage=single identifier edit"), std::string::npos);
    EXPECT_NE(rewritten.error().message.find("edit=0/1"), std::string::npos);
    EXPECT_NE(rewritten.error().message.find("source_bytes=1024"), std::string::npos);
    EXPECT_NE(rewritten.error().message.find("work_budget_bytes=1024"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, ContinuesPastMsvcScopedGlobalNames) {
    const auto rewritten = source::SourceTextRewriter::replace_identifier(
        "void f() { *(void**)this = engine::Asset::`vftable'; return this; }", "this", "this_");

    EXPECT_NE(rewritten.find("*(void**)this_ = engine::Asset::`vftable';"), std::string::npos);
    EXPECT_NE(rewritten.find("return this_;"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, RewritesResolvedGlobalNamespaceAfterSanitization) {
    std::string source = "void f() { auto* table = std::exception::vftable; }";
    const auto rewritten = source::SourceTextRewriter::replace_identifier_bounded(
        std::move(source), "std::exception::vftable", "std_::exception::vftable", 4096U, true);

    ASSERT_TRUE(rewritten.has_value());
    EXPECT_NE(rewritten->find("std_::exception::vftable"), std::string::npos);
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

TEST(SourceMaterializationTextRewrite, CollapsesRepeatedNamespaceQualificationOnSplitLines) {
    core::FunctionSnapshot callee;
    callee.name = "operator_lambda";
    callee.namespace_name = "crt::seh::guarded_call_void";
    std::string text =
        "void caller() { crt::seh::guarded_call_void::\n"
        "  crt::seh::guarded_call_void::operator_lambda(); }";

    source::SourceTextRewriter::qualify_namespaced_calls(text, text.find('{') + 1U, callee);

    EXPECT_NE(text.find("crt::seh::guarded_call_void::operator_lambda()"), std::string::npos) << text;
    EXPECT_EQ(text.find("crt::seh::guarded_call_void::\n  crt::seh::"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RetargetsRecoveredLambdaOperatorAddressToItsGeneratedNamespace) {
    core::FunctionSnapshot callee;
    callee.name = "operator()";
    callee.namespace_name = "<lambda_6e4b09c48022b2350581041d5f6b0c4c>";
    const auto source_name = source::SourceTextRewriter::qualified_function_name(callee);
    std::string text =
        "void caller() { (*reinterpret_cast<void (__cdecl *)(...)>(&::common_exit::__l2::" + source_name +
        "))(closure); }";
    const auto body_start = text.find('{') + 1U;

    source::SourceTextRewriter::qualify_namespaced_calls(text, body_start, callee, source_name);

    EXPECT_NE(text.find("&::" + source_name), std::string::npos) << text;
    EXPECT_EQ(text.find("common_exit::__l2::" + source_name), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RetargetsPersistedSanitizedLambdaOperatorNames) {
    for (const auto& [operator_name, owner_namespace, lambda_namespace] :
         std::array{std::tuple{"operator__", "common_exit::__l2", "_lambda_6e4b09c48022b2350581041d5f6b0c4c"},
                    std::tuple{"operator_", "_execute_onexit_table::__l2",
                               "_lambda_f03950bc5685219e0bcd2087efbe011e"}}) {
        core::FunctionSnapshot callee;
        callee.name = operator_name;
        callee.namespace_name = lambda_namespace;
        const auto source_name = source::SourceTextRewriter::qualified_function_name(callee);
        std::string text = "void caller() { (*reinterpret_cast<void (__cdecl *)(...)>(&::" +
                           std::string{owner_namespace} + "::" + source_name + "))(closure); }";
        const auto body_start = text.find('{') + 1U;

        source::SourceTextRewriter::qualify_namespaced_calls(text, body_start, callee, source_name);

        EXPECT_NE(text.find("&::" + source_name), std::string::npos) << text;
        EXPECT_EQ(text.find(std::string{owner_namespace} + "::" + source_name), std::string::npos) << text;
    }
}

TEST(SourceMaterializationTextRewrite, RetargetsLambdaOperatorAddressesWithoutResolvedCalleeMetadata) {
    std::string text =
        "void caller() { (*reinterpret_cast<void (__cdecl *)(...)>(&::common_exit::__l2::"
        "_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__))(closure); "
        "::common_exit::__l2::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(closure); "
        "// &::owner::_lambda_fake::operator_;\nconst char* note = \"&::owner::_lambda_fake::operator_\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_lambda_operator_address_qualifiers(text, text.find('{') + 1U));
    EXPECT_NE(text.find("reinterpret_cast<void (__cdecl *)(...)>(&::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__)"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__(closure)"), std::string::npos)
        << text;
    EXPECT_EQ(text.find("common_exit::__l2::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("// &::owner::_lambda_fake::operator_;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"&::owner::_lambda_fake::operator_\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RetargetsAbsoluteLambdaNamesWithoutDuplicatingGlobalScope) {
    core::FunctionSnapshot callee;
    callee.name = "operator__";
    callee.namespace_name = "_lambda_6e4b09c48022b2350581041d5f6b0c4c";
    std::string text =
        "void caller() { (*reinterpret_cast<void (__cdecl *)(...)>(&common_exit::__l2::"
        "_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__))(closure); }";
    const auto body_start = text.find('{') + 1U;

    source::SourceTextRewriter::qualify_namespaced_calls(
        text, body_start, callee, "::common_exit::__l2::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__");
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_lambda_operator_address_qualifiers(text, body_start)) << text;

    EXPECT_NE(text.find("reinterpret_cast<void (__cdecl *)(...)>(&::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__)"),
              std::string::npos)
        << text;
    EXPECT_EQ(text.find("::::"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RetargetsLambdaAddressesAfterRepeatedGlobalQualifiers) {
    std::string text =
        "void caller() { (*reinterpret_cast<void (__cdecl *)(...)>(&::::common_exit::__l2::"
        "_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__))(closure); }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_lambda_operator_address_qualifiers(text, text.find('{') + 1U))
        << text;
    EXPECT_NE(text.find("reinterpret_cast<void (__cdecl *)(...)>(&::_lambda_6e4b09c48022b2350581041d5f6b0c4c::operator__)"),
              std::string::npos)
        << text;
    EXPECT_EQ(text.find("::::"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RetargetsLambdaDirectCallsAfterRepeatedGlobalQualifiers) {
    std::string text =
        "void caller() { ::::common_exit::__l2::_lambda_6e4b09bc_::operator__(closure); }";

    EXPECT_TRUE(SourceTextRewriter::rewrite_lambda_operator_address_qualifiers(text, text.find('{') + 1U)) << text;
    EXPECT_TRUE(SourceTextRewriter::rewrite_lambda_type_scope_qualifiers(text, 4096U)) << text;
    EXPECT_NE(text.find("::_lambda_6e4b09bc::operator__(closure)"), std::string::npos) << text;
    EXPECT_EQ(text.find("::::"), std::string::npos) << text;
    EXPECT_EQ(text.find("common_exit::__l2"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, RewritesLambdaTypeNamesWhenUsedAsMaterializedNamespaceScopes) {
    std::string text =
        "common_flush_all::__l2::_lambda_ab61a845afdef5b7c387490eaf3616ee_::unnamed::__l4::"
        "_lambda_c5860995281e5c4ce005b3de8f5874ee_* value; "
        "// _lambda_6e4b09c48022b2350581041d5f6b0c4c_::operator__();\n"
        "const char* note = \"_lambda_6e4b09c48022b2350581041d5f6b0c4c_::operator__()\";";

    EXPECT_TRUE(SourceTextRewriter::rewrite_lambda_type_scope_qualifiers(text, 4096U)) << text;
    EXPECT_NE(text.find("::_lambda_c5860995281e5c4ce005b3de8f5874ee_"), std::string::npos) << text;
    EXPECT_NE(text.find("common_flush_all::__l2::_lambda_ab61a845afdef5b7c387490eaf3616ee::unnamed::__l4"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("// _lambda_6e4b09c48022b2350581041d5f6b0c4c_::operator__();"), std::string::npos)
        << text;
    EXPECT_NE(text.find("\"_lambda_6e4b09c48022b2350581041d5f6b0c4c_::operator__()\""), std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsStringLiteralAssignmentsToMutableBytePointersOnly) {
    std::string text =
        "void caller() { uint1* bytes; int1* chars; const char* read_only; wchar_t* wide; "
        "bytes = \"\"; chars = \"text\"; read_only = \"const\"; wide = L\"wide\"; "
        "// bytes = \"comment\";\nconst char* note = \"bytes = \\\"literal\\\";\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_character_string_literal_pointer_assignments(
        text, text.find('{') + 1U));
    EXPECT_NE(text.find("bytes = reinterpret_cast<uint1*>(const_cast<char*>(\"\"))"), std::string::npos) << text;
    EXPECT_NE(text.find("chars = reinterpret_cast<int1*>(const_cast<char*>(\"text\"))"), std::string::npos) << text;
    EXPECT_NE(text.find("read_only = \"const\""), std::string::npos) << text;
    EXPECT_NE(text.find("wide = const_cast<wchar_t*>(L\"wide\")"), std::string::npos) << text;
    EXPECT_NE(text.find("// bytes = \"comment\";"), std::string::npos) << text;
    EXPECT_NE(text.find("\"bytes = \\\"literal\\\";\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AddsNoexceptOnlyToTheRecoveredMsizeBaseDefinition) {
    std::string text = "uint8 __cdecl _msize_base(void_t* block)\n{ return 0; }\n"
                       "void caller() { _msize_base(nullptr); }\n"
                       "const char* note = \"__cdecl _msize_base(void_t*)\";\n";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_host_msize_base_exception_spec(text));
    EXPECT_NE(text.find("_msize_base(void_t* block) noexcept\n{"), std::string::npos) << text;
    EXPECT_NE(text.find("_msize_base(nullptr);"), std::string::npos) << text;
    EXPECT_NE(text.find("\"__cdecl _msize_base(void_t*)\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ValueInitializesOnlyZeroCastsToKnownAggregateTypes) {
    const std::vector<std::string> aggregate_types{"__crt_stdio_stream_data::__crt_stdio_stream_data_u_0"};
    std::string text =
        "void f() { field = (__crt_stdio_stream_data::__crt_stdio_stream_data_u_0)0x0; "
        "other = (integer_union)1; // field = (union_type)0;\n"
        "const char* note = \"field = (union_type)0;\"; }";

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_zero_integer_casts_to_aggregate_types(text, aggregate_types));
    EXPECT_NE(text.find("field = __crt_stdio_stream_data::__crt_stdio_stream_data_u_0{};"), std::string::npos)
        << text;
    EXPECT_NE(text.find("other = (integer_union)1;"), std::string::npos) << text;
    EXPECT_NE(text.find("// field = (union_type)0;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"field = (union_type)0;\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ValueInitializesOnlyDirectZeroAssignmentsToKnownAggregateGlobals) {
    std::string text = R"(void f() { internal_state = 0; ns::other_state = 0x00UL; object.internal_state = 0;
                         unlisted_state = 0; internal_state = 1; internal_state == 0;
                         const char* note = "internal_state = 0;"; })";
    const std::vector<std::string> aggregate_globals{"internal_state", "ns::other_state"};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_zero_assignments_to_aggregate_globals(text, aggregate_globals));
    EXPECT_NE(text.find("internal_state = {};"), std::string::npos) << text;
    EXPECT_NE(text.find("ns::other_state = {};"), std::string::npos) << text;
    EXPECT_NE(text.find("object.internal_state = 0;"), std::string::npos) << text;
    EXPECT_NE(text.find("unlisted_state = 0;"), std::string::npos) << text;
    EXPECT_NE(text.find("internal_state = 1;"), std::string::npos) << text;
    EXPECT_NE(text.find("internal_state == 0;"), std::string::npos) << text;
    EXPECT_NE(text.find("\"internal_state = 0;\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, TypesPointerStoresFromPointerArrayGlobals) {
    std::string text = "void ctor() { *(undefined1 **)this_ = __7Ped_engine_6B; "
                       "*(void_t* **)other_ = &__7Ped_engine_6B; }";
    const std::vector<std::pair<std::string, std::string>> globals{{"__7Ped_engine_6B", "::__7Ped_engine_6B"}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_pointer_array_global_assignment_targets(text, globals, 4096U));
    EXPECT_NE(text.find("*(decltype(&::__7Ped_engine_6B[0])*)this_ = __7Ped_engine_6B;"), std::string::npos)
        << text;
    EXPECT_NE(text.find("*(decltype(&::__7Ped_engine_6B[0])*)other_ = __7Ped_engine_6B;"), std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsStringGlobalAddressReferencesToConstStorage) {
    std::string text = "void f() { auto p = static_cast<void *>(&s__); auto q = s__; }";
    const std::vector<std::pair<std::string, std::string>> globals{{"s__", "::s__"}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_string_global_references(text, globals, 4096U));
    EXPECT_NE(text.find("static_cast<void *>(const_cast<char (*)[sizeof(::s__)]>(&::s__))"), std::string::npos)
        << text;
    EXPECT_NE(text.find("auto q = const_cast<char*>(::s__);"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, SelectsTheSingleFunctionPointerFieldThroughAWrapperPointer) {
    std::string text = "void set() { *pcVar8 = callback; *other = callback; }";
    const std::vector<std::pair<std::string, std::string>> locals{{"pcVar8", "_value"}};

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_single_field_pointer_aggregate_assignments(
        text, locals, 4096U));
    EXPECT_NE(text.find("pcVar8->_value[0] = callback;"), std::string::npos) << text;
    EXPECT_NE(text.find("*other = callback;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, InfersFunctionPointerWrapperSlotFromExistingArrayAccess) {
    std::string text = "void set() { auto current = pcVar8->_value[0]; *pcVar8 = callback; }";
    const std::vector<std::pair<std::string, std::string>> locals;

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_single_field_pointer_aggregate_assignments(
        text, locals, 4096U));
    EXPECT_NE(text.find("auto current = pcVar8->_value[0];"), std::string::npos) << text;
    EXPECT_NE(text.find("pcVar8->_value[0] = callback;"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, AdaptsStringLiteralsForMutableCharacterPointerParametersOnly) {
    core::FunctionSnapshot callee;
    callee.name = "try_get_function_slow";
    core::FunctionSignature signature;
    signature.parameters = {
        core::FunctionParameter{.name = "id", .type = core::DataTypeId{"type.enum"}, .ordinal = 0U},
        core::FunctionParameter{.name = "name", .type = core::DataTypeId{"type.int1.pointer"}, .ordinal = 1U},
        core::FunctionParameter{.name = "first", .type = core::DataTypeId{"type.module.pointer"}, .ordinal = 2U},
        core::FunctionParameter{.name = "second", .type = core::DataTypeId{"type.module.pointer"}, .ordinal = 3U},
        core::FunctionParameter{.name = "read_only", .type = core::DataTypeId{"type.const_char.pointer"},
                                .ordinal = 4U},
        core::FunctionParameter{.name = "wide", .type = core::DataTypeId{"type.wchar.pointer"}, .ordinal = 5U},
    };
    callee.signature = std::move(signature);
    const std::vector<std::string> parameter_types{"", "int1*", "", "module_id*", "const char*", "wchar_t*"};
    std::string text =
        "void caller() { try_get_function_slow(id, \"module\", first, \"module-id\", \"read-only\", L\"wide\"); "
        "other_call(\"unchanged\"); /* try_get_function_slow(id, \"comment\", first); */ }";
    const auto body_start = text.find('{') + 1U;

    EXPECT_TRUE(source::SourceTextRewriter::rewrite_character_string_literal_arguments(
        text, body_start, callee, "try_get_function_slow", parameter_types));
    EXPECT_NE(text.find("reinterpret_cast<int1*>(const_cast<char*>(\"module\"))"), std::string::npos) << text;
    EXPECT_NE(text.find("reinterpret_cast<module_id*>(const_cast<char*>(\"module-id\"))"), std::string::npos)
        << text;
    EXPECT_NE(text.find(", \"read-only\", const_cast<wchar_t*>(L\"wide\"))"), std::string::npos) << text;
    EXPECT_NE(text.find("const_cast<wchar_t*>(L\"wide\")"), std::string::npos) << text;
    EXPECT_NE(text.find("other_call(\"unchanged\")"), std::string::npos) << text;
    EXPECT_NE(text.find("/* try_get_function_slow(id, \"comment\", first); */"), std::string::npos) << text;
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
        text, body_start, callee, "FUN_14000132C", false, "int4", "__cdecl"));
    EXPECT_NE(text.find("(*reinterpret_cast<int4 (__cdecl *)(...)>(::re::unverified_call_target(&FUN_14000132c)))();"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("(*reinterpret_cast<int4 (__cdecl *)(...)>(::re::unverified_call_target(&FUN_14000132c)))(param_1);"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("FUN_14000132c(param_1, param_2);"), std::string::npos) << text;
    EXPECT_NE(text.find("object.FUN_14000132c();"), std::string::npos) << text;
    EXPECT_NE(text.find("// FUN_14000132c();"), std::string::npos) << text;
    EXPECT_NE(text.find("\"FUN_14000132c()\""), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, PreservesObservedIntegerCallResultEvenWithMatchingArity) {
    core::FunctionSnapshot callee;
    callee.name = "target";
    callee.signature.emplace();
    callee.signature->return_type = core::DataTypeId{"type.void"};
    std::string text = "void f() {\n  void_t* ptr;\n  uint8 bits;\n"
                       "  ptr = target();\n  bits = target(1);\n"
                       "  ptr = static_cast<void_t*>(target());\n  target();\n}";
    const auto original = text;
    const auto body = text.find('{') + 1U;
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body, callee, "target", false, "void_t", "__cdecl", 8U));
    EXPECT_NE(text.find("ptr = ::re::register_result_cast<decltype(ptr)>((*reinterpret_cast<::std::uint64_t"), std::string::npos) << text;
    EXPECT_NE(text.find("bits = ::re::register_result_cast<decltype(bits)>((*reinterpret_cast<::std::uint64_t"), std::string::npos) << text;
    EXPECT_NE(text.find("static_cast<void_t*>(::re::register_result_cast<void_t*>("), std::string::npos) << text;
    EXPECT_NE(text.find("\n  target();"), std::string::npos);
    auto no_evidence = original;
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        no_evidence, body, callee, "target", false, "void_t", "__cdecl"));
    EXPECT_NE(no_evidence.find("ptr = target();"), std::string::npos);
    EXPECT_EQ(no_evidence.find("register_result_cast"), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, PreservesExplicitPointerUseOfWeakVoidCallWithoutRegisterEvidence) {
    core::FunctionSnapshot callee;
    callee.name = "target";
    callee.signature.emplace();
    callee.signature->return_type = core::DataTypeId{"type.void"};
    std::string text = "void f() {\n  void_t* ptr;\n"
                       "  ptr = (void_t*)target();\n"
                       "  ptr = (api::Handle)target();\n"
                       "  if (ptr) target();\n"
                       "  target();\n}";
    const auto body = text.find('{') + 1U;
    const auto pointer_type = [](std::string_view type) { return type.ends_with('*') || type == "api::Handle"; };
    auto authoritative = text;
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body, callee, "target", false, "void_t", "", 0U, pointer_type));
    EXPECT_NE(text.find("(void_t*)(*reinterpret_cast<::std::uintptr_t (*)(...)>"), std::string::npos) << text;
    EXPECT_NE(text.find("(api::Handle)(*reinterpret_cast<::std::uintptr_t (*)(...)>"), std::string::npos) << text;
    EXPECT_NE(text.find("if (ptr) target();"), std::string::npos) << text;
    EXPECT_NE(text.find("\n  target();"), std::string::npos) << text;
    callee.signature->source = "user";
    EXPECT_FALSE(source::SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        authoritative, body, callee, "target", false, "void_t", "", 0U, pointer_type));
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

TEST(SourceMaterializationTextRewrite, CountsCallingConventionReceiverWhenThiscallFlagIsMissing) {
    core::FunctionSnapshot callee;
    callee.name = "operator__";
    callee.namespace_name = "_lambda_6e4b09bc";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.calling_convention.name = "__thiscall";
    // Imports can retain __thiscall while leaving the separate thisCall bit unset. The declaration renderer still
    // adds a synthetic receiver, so direct-call arity matching must count that argument too.
    callee.signature = std::move(signature);
    std::string text = "void caller() { _lambda_6e4b09bc::operator__(closure); }";
    const auto body_start = text.find('{') + 1U;

    EXPECT_FALSE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body_start, callee, "operator__"));
    EXPECT_NE(text.find("_lambda_6e4b09bc::operator__(closure)"), std::string::npos) << text;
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

    EXPECT_TRUE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body_start, callee, "operator_lambda", false, "void", "__cdecl"));
    EXPECT_NE(text.find("reinterpret_cast<void (__cdecl *)(...)>(::re::unverified_call_target(&guarded::\n operator_lambda)"),
              std::string::npos)
        << text;
    EXPECT_EQ(text.find("recode_call::invoke"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, DoesNotGuessArityOfTemplateArgumentsOrMatchDifferentCalls) {
    core::FunctionSnapshot callee;
    callee.name = "emit";
    callee.namespace_name = "api";
    core::FunctionSignature signature;
    signature.parameters.push_back(core::FunctionParameter{.name = "value", .type = core::DataTypeId{"type.int4"}});
    callee.signature = std::move(signature);
    const std::string original =
        "void caller() { api::emit(make<int, int>()); Emit(1, 2); other::emit(1, 2); other::\n emit(1, 2); }";
    auto text = original;
    EXPECT_FALSE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, text.find('{') + 1U, callee, "emit", false, "void", "__cdecl"));
    EXPECT_EQ(text, original);
}

/// Ensures a named cast is one call argument even when its type contains commas and nested angle brackets.
TEST(SourceMaterializationTextRewrite, CountsNamedCastsWithoutChangingArgumentExpressions) {
    core::FunctionSnapshot callee;
    callee.name = "consume";
    callee.signature.emplace();
    callee.signature->parameters.push_back(core::FunctionParameter{.name = "value", .type = core::DataTypeId{"type.int4"}});
    std::string text =
        "void caller() { consume(reinterpret_cast<Wrapper<Pair<int4, int8>>*>(data), next(1, 2)); "
        "consume(static_cast<int4>(value)); consume(make<Pair<int4, int8>>(), next(1, 2)); }";
    EXPECT_TRUE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, text.find('{') + 1U, callee, "consume", false, "void", "__cdecl"));
    EXPECT_NE(text.find("unverified_call_target(&consume)))(reinterpret_cast<Wrapper<Pair<int4, int8>>*>(data), next(1, 2));"),
              std::string::npos) << text;
    EXPECT_NE(text.find("consume(static_cast<int4>(value));"), std::string::npos) << text;
    EXPECT_NE(text.find("consume(make<Pair<int4, int8>>(), next(1, 2));"), std::string::npos) << text;
}

/// Converts an exact native byte slice into a pointer only for the proven pointer-width field assignment.
TEST(SourceMaterializationTextRewrite, ConvertsOnlyPointerWidthSubpieceAssignedToPointerField) {
    std::string text = "value.address = re::subpiece<8U, 8U>(data);\n"
                       "value.code = re::subpiece<8U, 8U>(data);\n"
                       "value.address = re::subpiece<0U, 4U>(data);\n"
                       "value.address = re::subpiece<8U, 8U>(data) + delta;\n"
                       "value.address = compatible_pointer;\n";
    EXPECT_TRUE(source::SourceTextRewriter::rewrite_typed_member_assignments(
        text, 4096U, {}, [](std::string_view receiver, std::string_view member, bool through_pointer,
                            std::size_t width) -> std::string {
            return receiver == "value" && member == "address" && !through_pointer && width == 8U ? "void*" : "";
        }));
    EXPECT_EQ(text, "value.address = reinterpret_cast<void*>(static_cast<uint8>(re::subpiece<8U, 8U>(data)));\n"
                    "value.code = re::subpiece<8U, 8U>(data);\n"
                    "value.address = re::subpiece<0U, 4U>(data);\n"
                    "value.address = re::subpiece<8U, 8U>(data) + delta;\n"
                    "value.address = compatible_pointer;\n");
}

TEST(SourceMaterializationTextRewrite, KeepsFullReturnTemplateAndFindsExactDeclarator) {
    std::string text = "inline std::pair<int, int> api::build(int build_count)";
    ASSERT_TRUE(SourceTextRewriter::add_hidden_return_pointer_parameter(text, "build", true));
    EXPECT_EQ(text, "inline std::pair<int, int>* api::build(std::pair<int, int>* __return_storage_ptr__, int build_count)");

    std::string empty = "Box build(void)";
    ASSERT_TRUE(SourceTextRewriter::add_hidden_return_pointer_parameter(empty, "build", true));
    EXPECT_EQ(empty, "Box* build(Box* __return_storage_ptr__)");
}

TEST(SourceMaterializationTextRewrite, DistinguishesNestedByteWritesFromDeclaredMembers) {
    std::string text = "void f() { outer.words[2]._1_1_ = 5; other._1_1_ = 6; }";
    ASSERT_TRUE(SourceTextRewriter::rewrite_raw_subpiece_accesses(
        text, 4096U, [](auto root, auto member, bool pointer) {
            return root == "other" && member == "_1_1_" && !pointer;
        }));
    EXPECT_NE(text.find("re::subpiece<1U, 1U>(outer.words[2]) = 5;"), std::string::npos) << text;
    EXPECT_NE(text.find("other._1_1_ = 6;"), std::string::npos) << text;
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

TEST(SourceMaterializationTextRewrite, KeepsAggregateReturnStorageAsTheFirstOrdinaryCallArgument) {
    core::FunctionSnapshot callee;
    callee.name = "write_text_ansi_nolock";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.write_result"};
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.int4"}, .ordinal = 0U},
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{"type.char_ptr"}, .ordinal = 1U},
        core::FunctionParameter{.name = "param_3", .type = core::DataTypeId{"type.uint4"}, .ordinal = 2U},
    };
    callee.signature = std::move(signature);
    std::string text =
        "void caller() { write_result* result; write_result storage; "
        "result = write_text_ansi_nolock(&storage, fd, buffer, count); }";
    const auto body_start = text.find('{') + 1U;

    EXPECT_FALSE(SourceTextRewriter::rewrite_mismatched_direct_call_arities(
        text, body_start, callee, "write_text_ansi_nolock", true, "write_result", "__cdecl"));
    EXPECT_NE(text.find("write_text_ansi_nolock(&storage, fd, buffer, count)"), std::string::npos) << text;
    EXPECT_EQ(text.find("reinterpret_cast<"), std::string::npos) << text;
    EXPECT_EQ(text.find("recode_call::invoke"), std::string::npos) << text;
}

TEST(SourceMaterializationTextRewrite, ReconstructsPointerWrappedAggregateAtDirectCallBoundary) {
    core::FunctionSnapshot callee;
    callee.name = "__acrt_stdio_free_stream";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.parameters = {
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{"type.stream_wrapper"}, .ordinal = 0U},
    };
    callee.signature = std::move(signature);
    std::string text =
        "void caller() {\n"
        "  __acrt_stdio_free_stream(static_cast<__crt_stdio_stream_data_ *>(param_1));\n"
        "  // __acrt_stdio_free_stream(static_cast<__crt_stdio_stream_data_ *>(param_1));\n"
        "  const char* text = \"__acrt_stdio_free_stream(static_cast<__crt_stdio_stream_data_ *>(param_1))\";\n"
        "}";
    const auto body_start = text.find('{') + 1U;
    const std::array arguments{
        core::contracts::SourceMaterializationAggregatePointerArgument{
            .parameter_index = 0U,
            .aggregate_type_spelling = "__crt_stdio_stream_",
            .member_pointer_type_spelling = "__crt_stdio_stream_data_*",
        },
    };

    EXPECT_TRUE(SourceTextRewriter::rewrite_direct_call_aggregate_pointer_arguments(
        text, body_start, callee, "__acrt_stdio_free_stream", arguments));
    EXPECT_NE(text.find("__acrt_stdio_free_stream(__crt_stdio_stream_{static_cast<__crt_stdio_stream_data_ *>(param_1)})"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("// __acrt_stdio_free_stream(static_cast<__crt_stdio_stream_data_ *>(param_1));"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("\"__acrt_stdio_free_stream(static_cast<__crt_stdio_stream_data_ *>(param_1))\""),
              std::string::npos)
        << text;
}

TEST(SourceMaterializationTextRewrite, ReconstructsAggregateForQualifiedCalleeAndRootedPointerType) {
    core::FunctionSnapshot callee;
    callee.name = "native_consume";
    callee.signature.emplace().parameters = {
        core::FunctionParameter{.name = "value", .type = core::DataTypeId{"type.wrapper"}},
    };
    const std::array arguments{core::contracts::SourceMaterializationAggregatePointerArgument{
        .parameter_index = 0U,
        .aggregate_type_spelling = "::moved::Wrapper",
        .member_pointer_type_spelling = "::moved::Data*",
    }};
    std::string source = "void caller() { moved::consume(static_cast<moved::Data*>(raw)); "
                         "moved::consume(static_cast<moved::Wrapper>(factory<moved::Data*>())); }";
    EXPECT_TRUE(SourceTextRewriter::rewrite_direct_call_aggregate_pointer_arguments(
        source, source.find('{') + 1U, callee, "moved::consume", arguments));
    EXPECT_NE(source.find("moved::consume(::moved::Wrapper{static_cast<moved::Data*>(raw)})"), std::string::npos);
    EXPECT_NE(source.find("moved::consume(static_cast<moved::Wrapper>(factory<moved::Data*>()))"),
              std::string::npos);
}

TEST(SourceMaterializationTextRewrite, ConstructsUnionOnlyForProvenScalarCast) {
    std::string source = "void caller(long long offset) { "
                         "consume((imported::Number)offset); "
                         "consume((imported::Number)offset.member); "
                         "consume((imported::Other)offset); "
                         "consume(imported::Number) offset; "
                         "const char* comment = \"consume((imported::Number)offset)\"; }";
    EXPECT_TRUE(SourceTextRewriter::rewrite_integral_union_casts(
        source, source.find('{') + 1U, 4096U, [](std::string_view type, std::string_view operand) {
            return type == "imported::Number" && operand == "offset" ? "whole" : "";
        }));
    EXPECT_NE(source.find("consume(imported::Number{.whole = offset});"), std::string::npos);
    EXPECT_NE(source.find("consume((imported::Number)offset.member);"), std::string::npos);
    EXPECT_NE(source.find("consume((imported::Other)offset);"), std::string::npos);
    EXPECT_NE(source.find("consume(imported::Number) offset;"), std::string::npos);
    EXPECT_NE(source.find("\"consume((imported::Number)offset)\""), std::string::npos);
}

TEST(SourceMaterializationTextRewrite, ConstructsUnionCastInLaterCallArgument) {
    std::string source = "void caller(handle file, long long offset) { SetPosition(file,(winnt::Integer)offset); }";
    EXPECT_TRUE(SourceTextRewriter::rewrite_integral_union_casts(
        source, source.find('{') + 1U, 4096U, [](std::string_view type, std::string_view operand) {
            return type == "winnt::Integer" && operand == "offset" ? "QuadPart" : "";
        }));
    EXPECT_NE(source.find("SetPosition(file,winnt::Integer{.QuadPart = offset})"), std::string::npos);
}

/// Adds a native receiver conversion only to a direct call that passes the current `this_` expression.
TEST(SourceMaterializationTextRewrite, CastsOnlyDirectObjectCallReceiverExpression) {
    core::FunctionSnapshot callee;
    callee.name = "_Asset";
    callee.namespace_name = "engine::Asset";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"type.void"};
    signature.this_call = true;
    signature.parameters = {
        core::FunctionParameter{.name = "this", .type = core::DataTypeId{"type.asset_ptr"}, .ordinal = 0U},
    };
    callee.signature = std::move(signature);
    std::string text =
        "void caller() {\n"
        "  engine::Asset::_Asset(this_);\n"
        "  object._Asset(this_);\n"
        "  // engine::Asset::_Asset(this_);\n"
        "  const char* label = \"engine::Asset::_Asset(this_)\";\n"
        "  engine::Asset::_Asset(other_);\n"
        "}";
    const auto body_start = text.find('{') + 1U;

    EXPECT_TRUE(SourceTextRewriter::rewrite_direct_call_receiver_pointer_cast(
        text, body_start, callee, "engine::Asset::_Asset", "this_", "engine::Asset_ *"));
    EXPECT_NE(text.find("engine::Asset::_Asset(static_cast<engine::Asset_ *>(static_cast<void*>(this_)))"),
              std::string::npos)
        << text;
    EXPECT_NE(text.find("object._Asset(this_)"), std::string::npos) << text;
    EXPECT_NE(text.find("// engine::Asset::_Asset(this_);"), std::string::npos) << text;
    EXPECT_NE(text.find("\"engine::Asset::_Asset(this_)\""), std::string::npos) << text;
    EXPECT_NE(text.find("engine::Asset::_Asset(other_)"), std::string::npos) << text;
}

} // namespace recode::services::source_materialization::tests
