// Module purpose: Checks C and display rendering for recursive, namespaced, aggregate, and nested PDB-backed type
// graphs. It isolates type graph projection from generated-source filesystem behavior and runtime-patch
// materialization.
module;

#include <gtest/gtest.h>

export module recode.services.source_materialization.tests.type_rendering;

import recode.core;
import recode.services.source_materialization;
import std;

namespace recode::services::source_materialization::tests {
namespace source = recode::services::source_materialization;

namespace {

[[nodiscard]] core::GeneratedSourceFile type_source_file(std::string id, std::string relative_path,
                                                         std::initializer_list<std::string> type_ids,
                                                         std::uint64_t revision = 0U) {
    core::GeneratedSourceFile file;
    file.id = std::move(id);
    file.relative_path = std::move(relative_path);
    file.kind = core::GeneratedSourceFileKind::header;
    file.revision = revision;
    for (const auto& type_id : type_ids)
        file.members.push_back({core::GeneratedSourceEntityKind::data_type, type_id,
                                core::GeneratedSourceEntityRole::declaration});
    return file;
}

TEST(SourceMaterializationTypeRendering, ExtractsNamedBaseFromNativePointerSpelling) {
    EXPECT_EQ(source::TypeRendering::native_pointer_pointee_name(" const struct ::api::Record ** "), "api::Record");
    EXPECT_EQ(source::TypeRendering::native_pointer_pointee_name("Record*"), "Record");
    EXPECT_FALSE(source::TypeRendering::native_pointer_pointee_name("type.record.pointer"));
    EXPECT_FALSE(source::TypeRendering::native_pointer_pointee_name("Record (*)[4]"));
    EXPECT_FALSE(source::TypeRendering::native_pointer_pointee_name("api::::Record*"));
}

TEST(SourceMaterializationTypeRendering, PreservesUnmodeledNativePointerTypeSpellings) {
    const auto resolve = [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; };

    // Native ABI spellings such as `undefined8*` can be retained as signature identities when the type catalog
    // does not contain a first-class pointer descriptor. They still carry more information than the byte fallback.
    EXPECT_EQ(source::TypeRendering::source_spelling("undefined8*", resolve), "undefined8*");
    EXPECT_EQ(source::TypeRendering::source_declaration("undefined8*", "value", resolve), "undefined8 *value");
    EXPECT_EQ(source::TypeRendering::source_spelling("engine::Opaque**", resolve), "engine::Opaque**");
    EXPECT_EQ(source::TypeRendering::source_declaration("engine::Opaque**", "value", resolve),
              "engine::Opaque **value");

    // Stable unresolved catalog identities remain distinguishable from source-language type spellings.
    EXPECT_EQ(source::TypeRendering::source_spelling("type.missing", resolve), "::re::unknown_bytes<1U>");
}

TEST(SourceMaterializationTypeRendering, PreservesRecoveredPointerToArrayDeclarators) {
    const auto resolve = [](std::string_view) -> std::optional<core::DataTypeDescriptor> { return std::nullopt; };

    EXPECT_EQ(source::TypeRendering::source_spelling("undefined1(*)[32]", resolve), "undefined1 (*)[32]");
    EXPECT_EQ(source::TypeRendering::source_declaration("undefined1(*)[32]", "block", resolve),
              "undefined1 (*block)[32]");
    EXPECT_EQ(source::TypeRendering::source_declaration("example::Value*(*)[8]", "make(int4 size)", resolve),
              "example::Value* (*make(int4 size))[8]");
    EXPECT_EQ(source::TypeRendering::source_spelling("type.missing(*)[8]", resolve), "::re::unknown_bytes<1U>");
    EXPECT_EQ(source::TypeRendering::source_spelling("undefined1(*)[1048577]", resolve),
              "::re::unknown_bytes<1U>");
}

/// Ensures parameters and abstract cast targets use the same source representation for recovered pointer types.
TEST(SourceMaterializationTypeRendering, SharesFixedByteArrayPointerSpellingAcrossFunctionBoundaries) {
    core::DataTypeDescriptor byte;
    byte.id = "type.undefined1";
    byte.name = "undefined1";
    byte.kind = core::DataTypeKind::unsigned_integer;
    byte.size = 1U;
    core::DataTypeDescriptor array;
    array.id = "test.array";
    array.kind = core::DataTypeKind::array;
    array.element_type = byte.id;
    array.element_count = 32U;
    core::DataTypeDescriptor pointer;
    pointer.id = "test.pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = array.id;
    core::DataTypeDescriptor opaque_pointer;
    opaque_pointer.id = "test.opaque_pointer";
    opaque_pointer.kind = core::DataTypeKind::pointer;
    opaque_pointer.element_type = "ghidra.type.0";
    const auto resolve = [&](std::string_view id) -> const core::DataTypeDescriptor* {
        for (const auto* candidate : {&byte, &array, &pointer, &opaque_pointer})
            if (candidate->id == id)
                return candidate;
        return nullptr;
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_declaration = [&](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };
    using Builder = source::GeneratedSourceTextBuilder;
    EXPECT_EQ(Builder::render_signature_type_declaration(pointer.id, "block", context, true),
              "::re::array<undefined1, 32U>* block");
    EXPECT_EQ(Builder::render_signature_type_declaration(pointer.id, {}, context, true),
              "::re::array<undefined1, 32U>*");
    EXPECT_EQ(Builder::render_signature_type_declaration(opaque_pointer.id, {}, context, true),
              "::re::unknown_bytes<1U> *");
    EXPECT_EQ(Builder::render_signature_type_declaration("undefined1(*)[32]", "select(int4 i)", context, true),
              "::re::array<undefined1, 32U>* select(int4 i)");
    EXPECT_EQ(Builder::render_signature_type_declaration("int4(*)[32]", "block", context, true),
              "int4 (*block)[32]");
    EXPECT_EQ(Builder::render_signature_type_declaration("undefined1(*)[32]", "block", context),
              "undefined1 (*block)[32]");

    core::FunctionSnapshot function;
    function.name = "select_block";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{"undefined1(*)[32]"};
    signature.parameters.push_back({.name = "block", .type = core::DataTypeId{pointer.id}});
    constexpr std::string_view native =
        "::undefined1 (*select_block(undefined1 (*block)[32]))[32]\n{ return block; }";
    const auto declaration = "::re::array<undefined1, 32U>* select_block(::re::array<undefined1, 32U>* block)";
    const auto header = Builder::render_function_header(function, native, signature, context);
    EXPECT_NE(header.find(std::string{declaration} + ";"), std::string::npos) << header;
    EXPECT_EQ(Builder::render_function_definition(function, native, signature, context),
              std::string{declaration} + " { return block; }");
}

/// Uses an untyped C++ pointer for GZF pointers whose pointee is absent or opaque, preserving named builtin aliases.
TEST(SourceMaterializationTypeRendering, RendersGzfOpaquePointersAsVoidPointers) {
    core::DataTypeDescriptor undefined;
    undefined.id = "ghidra.type.undefined";
    undefined.name = "undefined";
    undefined.kind = core::DataTypeKind::unknown;
    undefined.size = 1U;
    undefined.alignment = 1U;
    undefined.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor opaque_pointer;
    opaque_pointer.id = "ghidra.type.engine_callbacks";
    opaque_pointer.kind = core::DataTypeKind::pointer;
    opaque_pointer.element_type = undefined.id;
    opaque_pointer.size = 8U;
    opaque_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor wide_character;
    wide_character.id = "ghidra.type.wchar16";
    wide_character.name = "wchar16";
    wide_character.kind = core::DataTypeKind::typedef_type;
    wide_character.element_type = undefined.id;
    wide_character.size = 2U;
    wide_character.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor wide_character_pointer;
    wide_character_pointer.id = "ghidra.type.wchar16_pointer";
    wide_character_pointer.kind = core::DataTypeKind::pointer;
    wide_character_pointer.element_type = wide_character.id;
    wide_character_pointer.size = 8U;
    wide_character_pointer.source_archive = "ghidra.gzf";

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {undefined.id, undefined}, {opaque_pointer.id, opaque_pointer}, {wide_character.id, wide_character},
        {wide_character_pointer.id, wide_character_pointer},
    };
    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto found = types.find(id);
        return found == types.end() ? std::nullopt : std::optional<core::DataTypeDescriptor>{found->second};
    };

    EXPECT_EQ(source::TypeRendering::source_spelling(opaque_pointer.id, resolve, {}, {}, 8U), "void_t*");
    EXPECT_EQ(source::TypeRendering::source_declaration(opaque_pointer.id, "engine_callbacks", resolve, {}, {}, 8U),
              "void_t* engine_callbacks");
    EXPECT_EQ(source::TypeRendering::source_declaration(wide_character.id, "character", resolve),
              "::wchar16 character");
    EXPECT_EQ(source::TypeRendering::source_declaration(wide_character_pointer.id, "text", resolve, {}, {}, 8U),
              "::wchar16 *text");
}

TEST(SourceMaterializationTypeRendering, FindsPointerTypesInNativePrototypeWithoutReadingTheBody) {
    const auto names = source::GeneratedSourceTextBuilder::native_function_pointer_pointee_names(
        "#include \"types/builtins.h\"\nnamespace recovered {\n"
        "// <recode-function id=\"example\">\n"
        "api::Result* process(const api::Input * input, Other ** output)\n"
        "{ return (LocalOnly*)input; }\n}");
    EXPECT_EQ(names, (std::set<std::string>{"Other", "api::Input", "api::Result"}));
}

TEST(SourceMaterializationTypeRendering, RendersHeaderFromDefinitionAfterGeneratedStorageAndComments) {
    core::FunctionSnapshot function;
    function.name = "update";
    function.namespace_name = "example";
    const std::string_view native_source =
        "namespace example {\n// <recode-function id=\"test\">\n"
        "inline ::std::uintptr_t slot{};\ninline ::std::uintptr_t another_slot{};\n\n"
        "/* A diagnostic can include { braces } across\nmultiple lines. */\n"
        "int4* update(int4* value, int4 index)\n{ return value + index; }\n"
        "// </recode-function>\n}\n";
    const source::GeneratedSourceTextContext context{};

    const auto header = source::GeneratedSourceTextBuilder::render_function_header(
        function, native_source, std::nullopt, context);

    EXPECT_NE(header.find("int4* update(int4* value, int4 index);"), std::string::npos) << header;
    EXPECT_EQ(header.find("void update()"), std::string::npos) << header;
    EXPECT_EQ(header.find("uintptr_t"), std::string::npos) << header;
    EXPECT_EQ(source::GeneratedSourceTextBuilder::native_function_pointer_pointee_names(native_source),
              (std::set<std::string>{"int4"}));
}

TEST(SourceMaterializationTypeRendering, ExtractsNativeThiscallReceiverPointeeIncludingHiddenReturnStorage) {
    const auto ordinary = source::GeneratedSourceTextBuilder::native_thiscall_receiver_pointee_name(
        "void_t __thiscall api::Owner::run(api::Owner_* this_, api::Input* value) { return; }");
    ASSERT_TRUE(ordinary.has_value());
    EXPECT_EQ(*ordinary, "api::Owner_");

    const auto hidden_return = source::GeneratedSourceTextBuilder::native_thiscall_receiver_pointee_name(
        "api::Result* __thiscall api::Owner::create(api::Result* __return_storage_ptr__, "
        "api::Owner_* this, api::Input* value) { return __return_storage_ptr__; }");
    ASSERT_TRUE(hidden_return.has_value());
    EXPECT_EQ(*hidden_return, "api::Owner_");

    EXPECT_FALSE(source::GeneratedSourceTextBuilder::native_thiscall_receiver_pointee_name(
                     "void_t __cdecl api::Owner::run(api::Owner_* param_1) { return; }")
                     .has_value());
}

TEST(SourceMaterializationTypeRendering, RendersNativeCompilerTypeIdAndEllipsisWithoutMetadata) {
    core::FunctionSnapshot function;
    function.name = "forward";
    const source::GeneratedSourceTextContext context{};
    const auto header = source::GeneratedSourceTextBuilder::render_function_header(
        function, "void forward(type.pdb.primitive.void_pointer *out) { }", std::nullopt, context);
    EXPECT_NE(header.find("void forward(void_t* *out);"), std::string::npos) << header;
    const auto variadic = source::GeneratedSourceTextBuilder::render_function_definition(
        function, "void forward(void...) { }", std::nullopt, context);
    EXPECT_EQ(variadic, "void forward(...) { }");
    const auto no_type = [](std::string_view) -> const core::DataTypeDescriptor* { return nullptr; };
    EXPECT_EQ(source::TypeRendering::source_spelling("type.pdb.primitive.void_pointer", no_type), "void_t*");
    EXPECT_EQ(source::TypeRendering::source_declaration("type.pdb.primitive.void_pointer", "arg", no_type),
              "void_t* arg");
}

/// Verifies prototype recovery preserves nested pointer-to-array declarators and ignores their internal commas.
TEST(SourceMaterializationTypeRendering, ParsesNestedSourcePrototypeParameters) {
    const auto parsed = source::TypeRendering::parse_source_parameters(
        "int8 param_1, float4 param_2, undefined1 (*param_3) [16], uint64 param_4");

    ASSERT_TRUE(parsed.has_value());
    ASSERT_EQ(parsed->size(), 4U);
    EXPECT_EQ((*parsed)[0].name, "param_1");
    EXPECT_EQ((*parsed)[0].type_spelling, "int8");
    EXPECT_EQ((*parsed)[1].name, "param_2");
    EXPECT_EQ((*parsed)[1].type_spelling, "float4");
    EXPECT_EQ((*parsed)[2].name, "param_3");
    EXPECT_EQ((*parsed)[2].type_spelling, "undefined1 (*) [16]");
    EXPECT_EQ((*parsed)[3].name, "param_4");
    EXPECT_EQ((*parsed)[3].type_spelling, "uint64");
}

/// The hidden return ABI comes from native prototype metadata; source-body spelling must not decide the declaration.
TEST(SourceMaterializationTypeRendering, RendersNativeHiddenReturnAsFirstHeaderAndDefinitionParameter) {
    const core::AddressSpaceId ram{"ram"};
    core::FunctionSnapshot function;
    function.key = core::FunctionKey{core::EntityId{"hidden-return-header"}, core::Address{ram, 0x140006550U}};
    function.name = "GetRangeOfTrysToCheck";
    const std::string source_text =
        "return_type __cdecl GetRangeOfTrysToCheck(input_type* param_1) {\n"
        "  return rethidden;\n"
        "}\n";
    const source::GeneratedSourceTextContext context{};

    const auto header = source::GeneratedSourceTextBuilder::render_function_header(
        function, source_text, std::nullopt, context, true);
    const auto definition = source::GeneratedSourceTextBuilder::render_function_definition(
        function, source_text, std::nullopt, context, true);

    EXPECT_NE(header.find("return_type* __cdecl GetRangeOfTrysToCheck(return_type* __return_storage_ptr__, "
                         "input_type* param_1);"), std::string::npos)
        << header;
    EXPECT_NE(definition.find("return_type* __cdecl GetRangeOfTrysToCheck(return_type* __return_storage_ptr__, "
                             "input_type* param_1)"), std::string::npos)
        << definition;

    const std::string pointer_return_source =
        "return_type* __cdecl GetRangeOfTrysToCheck(input_type* param_1) {\n"
        "  return rethidden;\n"
        "}\n";
    const auto pointer_return_header = source::GeneratedSourceTextBuilder::render_function_header(
        function, pointer_return_source, std::nullopt, context, true);
    EXPECT_NE(pointer_return_header.find("return_type* __cdecl GetRangeOfTrysToCheck(return_type* "
                                         "__return_storage_ptr__, input_type* param_1);"),
              std::string::npos)
        << pointer_return_header;
}

/// Verifies empty and void declarations remain empty while malformed nesting is rejected.
TEST(SourceMaterializationTypeRendering, ParsesEmptyAndVoidSourceParameterListsAndRejectsMalformedNesting) {
    const auto empty = source::TypeRendering::parse_source_parameters("");
    ASSERT_TRUE(empty.has_value());
    EXPECT_TRUE(empty->empty());

    const auto void_parameter = source::TypeRendering::parse_source_parameters("void");
    ASSERT_TRUE(void_parameter.has_value());
    EXPECT_TRUE(void_parameter->empty());

    EXPECT_FALSE(source::TypeRendering::parse_source_parameters("int8 param_1, float4 (*param_2 [16]"));
}

/// Verifies pointer parameters remain named when C source attaches the name directly to `*` or `&`.
TEST(SourceMaterializationTypeRendering, ParsesParameterNamesAdjacentToPointerAndReferenceTokens) {
    const auto parsed = source::TypeRendering::parse_source_parameters("void_t*param_1, int4&param_2");

    ASSERT_TRUE(parsed.has_value());
    ASSERT_EQ(parsed->size(), 2U);
    EXPECT_EQ((*parsed)[0].name, "param_1");
    EXPECT_EQ((*parsed)[0].type_spelling, "void_t*");
    EXPECT_EQ((*parsed)[1].name, "param_2");
    EXPECT_EQ((*parsed)[1].type_spelling, "int4&");
}

/// Verifies canonical IDs emitted verbatim by native artifacts use one exact identity lookup, not a name lookup.
TEST(SourceMaterializationTypeRendering, ResolvesCanonicalTypeIdentityTokensFromSource) {
    constexpr std::string_view canonical_id = "type.pdb.primitive.void_pointer";
    std::size_t lookups{};
    const auto resolve_identity = [&lookups,
                                   canonical_id](std::string_view identity) -> std::optional<core::DataTypeId> {
        ++lookups;
        if (identity == canonical_id)
            return core::DataTypeId{std::string{identity}};
        return std::nullopt;
    };

    EXPECT_EQ(source::TypeRendering::canonical_type_identity_from_source(canonical_id, resolve_identity),
              core::DataTypeId{std::string{canonical_id}});
    EXPECT_FALSE(source::TypeRendering::canonical_type_identity_from_source("void_pointer", resolve_identity));
    EXPECT_FALSE(source::TypeRendering::canonical_type_identity_from_source("type.missing", resolve_identity));
    EXPECT_EQ(lookups, 2U) << "Ordinary type names should continue through the indexed name resolver";

    const auto alias = source::TypeRendering::project_source_type_alias(canonical_id);
    ASSERT_TRUE(alias.has_value());
    EXPECT_EQ(alias->name_space, "winnt.h");
    EXPECT_EQ(alias->name, "PVOID");
    EXPECT_FALSE(source::TypeRendering::project_source_type_alias("type.pdb.primitive.unknown").has_value());
}

/// Verifies native C primitive aliases map to stable project types used by recovered prototypes.
TEST(SourceMaterializationTypeRendering, ResolvesNativePrimitiveAliasesForRecoveredPrototypes) {
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("void"), core::DataTypeId{"type.void"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("void_t"), core::DataTypeId{"type.void"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("char"), core::DataTypeId{"type.int1"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("signed char"), core::DataTypeId{"type.int1"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("unsigned char"),
              core::DataTypeId{"type.uint1"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("int1"), core::DataTypeId{"type.int1"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("int2"), core::DataTypeId{"type.int2"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("int4"), core::DataTypeId{"type.int4"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("int8"), core::DataTypeId{"type.int8"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("uint1"), core::DataTypeId{"type.uint1"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("uint2"), core::DataTypeId{"type.uint2"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("uint4"), core::DataTypeId{"type.uint4"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("uint8"), core::DataTypeId{"type.uint8"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("uint32_t"),
              core::DataTypeId{"type.uint32"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("uint64_t"),
              core::DataTypeId{"type.uint64"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("float4"),
              core::DataTypeId{"type.float4"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("float8"),
              core::DataTypeId{"type.float8"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("undefined"),
              core::DataTypeId{"type.undefined"});
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("undefined8"),
              core::DataTypeId{"type.undefined8"});
    EXPECT_FALSE(source::TypeRendering::builtin_type_identity_from_source("void_t*"));
    EXPECT_FALSE(source::TypeRendering::builtin_type_identity_from_source("int16"));

    const auto void_pointer_alias = source::TypeRendering::project_source_type_alias("void_t*");
    ASSERT_TRUE(void_pointer_alias);
    EXPECT_EQ(void_pointer_alias->name_space, "winnt.h");
    EXPECT_EQ(void_pointer_alias->name, "PVOID");
}

/// Verifies pure type rendering preserves pointer/array binding and frontend kind aliases with cyclic-safe lookup.
TEST(SourceMaterializationTypeRendering, RendersResolvedAndRecursiveTypeGraphs) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    types.emplace(
        "u32", core::DataTypeDescriptor{.id = "u32", .name = "uint32_t", .kind = core::DataTypeKind::unsigned_integer});
    types.emplace("array", core::DataTypeDescriptor{.id = "array",
                                                    .name = "Values",
                                                    .kind = core::DataTypeKind::array,
                                                    .element_type = "u32",
                                                    .element_count = 4U});
    types.emplace("pointer", core::DataTypeDescriptor{.id = "pointer",
                                                      .name = "ValuePointer",
                                                      .kind = core::DataTypeKind::pointer,
                                                      .element_type = "u32"});
    types.emplace("pointer_to_array", core::DataTypeDescriptor{.id = "pointer_to_array",
                                                               .name = "ArrayPointer",
                                                               .kind = core::DataTypeKind::pointer,
                                                               .element_type = "array"});
    types.emplace("array_of_pointer", core::DataTypeDescriptor{.id = "array_of_pointer",
                                                               .name = "PointerArray",
                                                               .kind = core::DataTypeKind::array,
                                                               .element_type = "pointer",
                                                               .element_count = 4U});
    types.emplace("recursive", core::DataTypeDescriptor{.id = "recursive",
                                                        .name = "RecursiveNode",
                                                        .kind = core::DataTypeKind::pointer,
                                                        .element_type = "recursive"});

    /// Supplies descriptor copies to demonstrate the renderer does not retain query-owned references.
    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto iterator = types.find(id);
        return iterator == types.end() ? std::nullopt : std::optional{iterator->second};
    };

    EXPECT_EQ(source::TypeRendering::source_declaration("array", "values", resolve), "uint32_t values[4]");
    EXPECT_EQ(source::TypeRendering::source_declaration("pointer_to_array", "pointer", resolve),
              "uint32_t (*pointer)[4]");
    EXPECT_EQ(source::TypeRendering::source_declaration("array_of_pointer", "pointers", resolve),
              "uint32_t *pointers[4]");
    EXPECT_EQ(source::TypeRendering::display_name("recursive", resolve), "::RecursiveNode*");
    EXPECT_EQ(source::TypeRendering::display_name("missing", resolve), "missing");
    EXPECT_EQ(source::TypeRendering::wire_kind(core::DataTypeKind::structure), "struct");
    EXPECT_EQ(source::TypeRendering::parse_wire_kind("structure"), core::DataTypeKind::structure);
    EXPECT_EQ(source::TypeRendering::wire_kind(core::DataTypeKind::union_type), "union");
    EXPECT_EQ(source::TypeRendering::parse_wire_kind("union"), core::DataTypeKind::union_type);
    EXPECT_EQ(source::TypeRendering::parse_wire_kind("unsupported"), std::nullopt);
    EXPECT_EQ(source::TypeRendering::find_identifier("Player player Player2", "player"), 7U);
    EXPECT_EQ(source::TypeRendering::find_identifier("Player2", "Player"), std::nullopt);
}

/// Verifies an imported union remains a named C++ union instead of becoming a structure overlay heuristic.
TEST(SourceMaterializationTypeRendering, RendersImportedUnionAsAUnionDeclaration) {
    core::DataTypeDescriptor uint4;
    uint4.id = "type.union-render-uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;

    core::DataTypeDescriptor int4 = uint4;
    int4.id = "type.union-render-int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.signed_value = true;

    core::DataTypeDescriptor imported_union;
    imported_union.id = "ghidra.type.union-render-value";
    imported_union.name = "ValueUnion";
    imported_union.kind = core::DataTypeKind::union_type;
    imported_union.size = 4U;
    imported_union.alignment = 4U;
    imported_union.source_archive = "ghidra.gzf";
    imported_union.fields = {
        {"field.unsigned", "unsigned_view", uint4.id, 0U, 4U, 0U, 0U, 0U, {}},
        {"field.signed", "signed_view", int4.id, 0U, 4U, 0U, 0U, 1U, {}},
    };

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    for (const auto& type : {uint4, int4, imported_union})
        types.emplace(type.id, type);
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };
    const std::array declarations{uint4, int4, imported_union};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/ValueUnion.h", context);

    EXPECT_NE(header.find("union ValueUnion;"), std::string::npos) << header;
    EXPECT_NE(header.find("union alignas(4) ValueUnion {"), std::string::npos) << header;
    EXPECT_NE(header.find("uint4 unsigned_view; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("int4 signed_view; // offset 0"), std::string::npos) << header;
    EXPECT_EQ(header.find("struct ValueUnion"), std::string::npos) << header;
}

/// Verifies pointers to aggregate typedefs use a forward-declarable aggregate spelling before the alias appears.
TEST(SourceMaterializationTypeRendering, UsesForwardDeclaredAggregateForPointersToTypedefs) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    types.emplace("aggregate", core::DataTypeDescriptor{.id = "aggregate",
                                                        .name = "tagVARIANT",
                                                        .namespace_name = "oaidl_h",
                                                        .kind = core::DataTypeKind::structure});
    types.emplace("variant_alias", core::DataTypeDescriptor{.id = "variant_alias",
                                                            .name = "VARIANT",
                                                            .namespace_name = "oaidl_h",
                                                            .kind = core::DataTypeKind::typedef_type,
                                                            .element_type = "aggregate"});
    types.emplace("variant_pointer", core::DataTypeDescriptor{.id = "variant_pointer",
                                                               .name = "PVARIANT",
                                                               .namespace_name = "oaidl_h",
                                                               .kind = core::DataTypeKind::pointer,
                                                               .element_type = "variant_alias"});
    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto type = types.find(id);
        return type == types.end() ? std::nullopt : std::optional{type->second};
    };

    EXPECT_EQ(source::TypeRendering::source_spelling("variant_pointer", resolve), "::oaidl_h::tagVARIANT*");
    EXPECT_EQ(source::TypeRendering::source_declaration("variant_pointer", "pvarVal", resolve),
              "::oaidl_h::tagVARIANT *pvarVal");
}

/// Verifies imported type paths are rooted so nested namespaces cannot capture a same-named prefix.
TEST(SourceMaterializationTypeRendering, RootsQualifiedNamesAgainstEnclosingNamespaceLookup) {
    const core::DataTypeDescriptor directory_union{
        .id = "ghidra.type.directory.entry.union",
        .name = "DIRECTORY_ENTRY_DirectoryUnion",
        .namespace_name = "IMAGE::RESOURCE",
        .kind = core::DataTypeKind::structure,
        .source_archive = "ghidra.gzf",
    };
    const auto resolve = [&directory_union](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        return id == directory_union.id ? std::optional{directory_union} : std::nullopt;
    };

    EXPECT_EQ(source::TypeRendering::qualified_name(directory_union),
              "::IMAGE::RESOURCE::DIRECTORY_ENTRY_DirectoryUnion");
    EXPECT_EQ(source::TypeRendering::source_spelling(directory_union.id, resolve),
              "::IMAGE::RESOURCE::DIRECTORY_ENTRY_DirectoryUnion");
}

/// Verifies global named types are rooted when their names can be captured by an enclosing namespace.
TEST(SourceMaterializationTypeRendering, RootsGlobalTypeNamesAgainstEnclosingNamespaceLookup) {
    const core::DataTypeDescriptor global_enum{
        .id = "ghidra.type.global.begin_thread_init_policy",
        .name = "begin_thread_init_policy",
        .kind = core::DataTypeKind::enumeration,
        .source_archive = "ghidra.gzf",
    };
    const core::DataTypeDescriptor float_type{
        .id = "ghidra.type.global.float",
        .name = "float",
        .kind = core::DataTypeKind::floating_point,
        .source_archive = "ghidra.gzf",
    };
    const auto resolve = [&global_enum, &float_type](std::string_view id)
        -> std::optional<core::DataTypeDescriptor> {
        if (id == global_enum.id)
            return global_enum;
        if (id == float_type.id)
            return float_type;
        return std::nullopt;
    };

    EXPECT_EQ(source::TypeRendering::qualified_name(global_enum), "::begin_thread_init_policy");
    EXPECT_EQ(source::TypeRendering::source_spelling(global_enum.id, resolve), "::begin_thread_init_policy");
    EXPECT_EQ(source::TypeRendering::qualified_name(float_type), "float");
}

/// Verifies imported function-pointer returns keep the target's complete sanitized namespace path.
TEST(SourceMaterializationTypeRendering, PreservesNestedGzfNamespaceForPointerReturnTypes) {
    constexpr std::string_view target_namespace =
        "ClassDataTypes::std::_Func_impl_std::_Callable_fun_void____ptr64____cdecl_const_rage::"
        "fwGrassInstanceListDef____ptr64_0_std::allocator_std::_Func_class_void____ptr64_rage::"
        "fwGrassInstanceListDef____ptr64_std::_Nil_std::_Nil_std::_Nil_std::_Nil_std::_Nil_std::_Nil___void____ptr64_rage::"
        "fwGrassInstanceListDef____ptr64_std::_Nil_std::_Nil_std::_Nil_std::_Nil_std::_Nil_std::_Nil";
    core::DataTypeDescriptor target{.id = "ghidra.type.72057594037932304",
                                    .name = "_Func_impl_std__Callable_fun_void____ptr64____cdecl_const_rage_fwGrassInstanceListDef____ptr64_0_std_allocator_std__Func_class_void____ptr64_rage_fwGrassInstanceListDef____ptr64_std__Nil_std__Nil_std__Nil_std__Nil_std__Nil_std__Nil___void____ptr64_rage_fwGrassInstanceListDef____ptr64_std__Nil_std__Nil_std__Nil_std__Nil_std__Nil_std__Nil",
                                    .namespace_name = std::string{target_namespace},
                                    .kind = core::DataTypeKind::structure,
                                    .size = 8U,
                                    .alignment = 8U,
                                    .source_archive = "ghidra.gzf"};
    core::DataTypeDescriptor target_pointer{.id = "ghidra.type.288230376151719566",
                                            .name = "ghidra_type_288230376151719566",
                                            .namespace_name = std::string{target_namespace},
                                            .kind = core::DataTypeKind::pointer,
                                            .element_type = target.id,
                                            .source_archive = "ghidra.gzf"};
    core::DataTypeDescriptor this_pointer{.id = "ghidra.type.288230376151711753",
                                          .name = "ghidra_type_288230376151711753",
                                          .kind = core::DataTypeKind::pointer,
                                          .element_type = "type.void",
                                          .source_archive = "ghidra.gzf"};
    core::DataTypeDescriptor void_type{.id = "type.void",
                                       .name = "void",
                                       .kind = core::DataTypeKind::void_type,
                                       .source_archive = "ghidra.gzf"};
    constexpr std::string_view owner_namespace =
        "ClassDataTypes::std::_Func_impl_std::_Callable_fun_void____cdecl_const_rage::"
        "strLocalIndex_rage::rmcDrawable____ptr64_0_std::allocator_std::_Func_class_void_rage::"
        "strLocalIndex_rage::rmcDrawable____ptr64_std::_Nil_std::_Nil_std::_Nil_std::_Nil_std::_Nil___void_rage::"
        "strLocalIndex_rage::rmcDrawable____ptr64_std::_Nil_std::_Nil_std::_Nil_std::_Nil_std::_Nil";
    core::DataTypeDescriptor function;
    function.id = "ghidra.type.432345564227571954";
    function.name = "vfunction7";
    function.namespace_name = owner_namespace;
    function.kind = core::DataTypeKind::function_definition;
    function.source_archive = "ghidra.gzf";
    function.function_signature = core::DataTypeFunctionSignature{
        .return_type = target_pointer.id,
        .parameters = {core::DataTypeParameter{
            .id = "ghidra.parameter.504403158265501191", .name = "this", .type_id = this_pointer.id}},
        .calling_convention = "__thiscall"};

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {target.id, target}, {target_pointer.id, target_pointer}, {this_pointer.id, this_pointer},
        {void_type.id, void_type}, {function.id, function}};
    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto found = types.find(id);
        return found == types.end() ? std::nullopt : std::optional{found->second};
    };

    std::vector<core::DataTypeDescriptor> source_name_input;
    source_name_input.reserve(types.size());
    for (const auto& [id, descriptor] : types) {
        static_cast<void>(id);
        source_name_input.push_back(descriptor);
    }
    const auto source_names = source::TypeRendering::index_source_type_names(source_name_input);
    const source::TypeRendering::SourceNamespaceNameRenderer render_namespace =
        [](std::string_view name_space) { return source::TypeRendering::source_namespace_name(name_space); };
    const source::TypeRendering::SourceTypeNameRenderer render_type_name = [&source_names](const auto& type) {
        const auto found = source_names.find(type.id);
        return found == source_names.end() ? source::TypeRendering::source_name(type) : found->second;
    };

    EXPECT_EQ(source::TypeRendering::source_spelling(target_pointer.id, resolve, render_namespace, render_type_name),
              "::" + std::string{target_namespace} + "::" + target.name + "*");
    EXPECT_EQ(source::TypeRendering::source_declaration(function.id, "*", resolve, render_namespace,
                                                        render_type_name),
              "::" + std::string{target_namespace} + "::" + target.name +
                  "* (__thiscall *)(void_t *this_)");

    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const auto source_type_spelling = [&resolve, &render_namespace, &render_type_name](std::string_view id) {
        return source::TypeRendering::source_spelling(id, resolve, render_namespace, render_type_name);
    };
    const auto source_type_declaration = [&resolve, &render_namespace, &render_type_name](std::string_view id,
                                                                                          std::string declarator) {
        return source::TypeRendering::source_declaration(id, std::move(declarator), resolve, render_namespace,
                                                         render_type_name);
    };
    EXPECT_EQ(source_type_declaration(function.id, "*"),
              "::" + std::string{target_namespace} + "::" + target.name +
                  "* (__thiscall *)(void_t *this_)");
    const source::GeneratedSourceTextContext context{
        .source_namespace_name = render_namespace,
        .source_type_name = render_type_name,
        .find_type = find_type,
        .source_type_spelling = source_type_spelling,
        .source_type_declaration = source_type_declaration};
    std::vector<core::DataTypeDescriptor> declarations;
    declarations.reserve(types.size());
    for (const auto& [id, descriptor] : types) {
        static_cast<void>(id);
        declarations.push_back(descriptor);
    }
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/nested_fixture.h", context);
    EXPECT_NE(header.find("using vfunction7 = ::" + std::string{target_namespace} + "::" + target.name +
                          "* __thiscall (void_t *);"),
              std::string::npos)
        << header;
    EXPECT_EQ(header.find("ClassDataTypes::std::_Func_impl_::std::_Callable"), std::string::npos) << header;
}

/// Verifies GZF function aliases with function-pointer parameters and returns use legal abstract declarators.
TEST(SourceMaterializationTypeRendering, OmitsNamesInNestedFunctionTypeAliases) {
    core::DataTypeDescriptor integer{
        .id = "type.int4", .name = "int4", .kind = core::DataTypeKind::signed_integer, .size = 4U};
    core::DataTypeDescriptor inner_function;
    inner_function.id = "ghidra.type.inner-function";
    inner_function.name = "inner_function";
    inner_function.kind = core::DataTypeKind::function_definition;
    inner_function.source_archive = "ghidra.gzf";
    inner_function.function_signature =
        core::DataTypeFunctionSignature{.return_type = integer.id,
                                        .parameters = {core::DataTypeParameter{
                                            .id = "inner.parameter", .name = "inner_parameter", .type_id = integer.id}},
                                        .calling_convention = "cdecl"};
    core::DataTypeDescriptor inner_pointer;
    inner_pointer.id = "ghidra.type.inner-function-pointer";
    inner_pointer.name = "inner_function_pointer";
    inner_pointer.kind = core::DataTypeKind::pointer;
    inner_pointer.element_type = inner_function.id;
    inner_pointer.source_archive = "ghidra.gzf";
    core::DataTypeDescriptor outer_function;
    outer_function.id = "ghidra.type.outer-function";
    outer_function.name = "outer_function";
    outer_function.kind = core::DataTypeKind::function_definition;
    outer_function.source_archive = "ghidra.gzf";
    outer_function.function_signature = core::DataTypeFunctionSignature{
        .return_type = inner_pointer.id,
        .parameters = {core::DataTypeParameter{
            .id = "outer.parameter", .name = "outer_parameter", .type_id = inner_pointer.id}},
        .calling_convention = "cdecl"};
    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{integer.id, integer},
                                                                             {inner_function.id, inner_function},
                                                                             {inner_pointer.id, inner_pointer},
                                                                             {outer_function.id, outer_function}};
    const auto resolve = [&types](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        const auto found = types.find(id);
        return found == types.end() ? std::nullopt : std::optional{found->second};
    };

    const auto inner = source::TypeRendering::source_declaration(inner_function.id, {}, resolve);
    const auto outer = source::TypeRendering::source_declaration(outer_function.id, {}, resolve);
    const auto outer_pointer = source::TypeRendering::source_declaration(outer_function.id, "*", resolve);
    const auto inner_name = source::TypeRendering::source_name(inner_function);
    EXPECT_EQ(inner, "int4 __cdecl (int4)");
    EXPECT_EQ(outer, "int4 (__cdecl *(__cdecl )( int4 (__cdecl *)(int4)))(int4)");
    EXPECT_EQ(outer_pointer, "int4 (__cdecl *(__cdecl *)( int4 (__cdecl *outer_parameter)(int4)))(int4)");
    EXPECT_EQ(outer_pointer.find(inner_name), std::string::npos) << outer_pointer;
    EXPECT_EQ(outer.find("inner_parameter"), std::string::npos);
    EXPECT_EQ(outer.find("outer_parameter"), std::string::npos);
    EXPECT_EQ(outer_pointer.find("inner_parameter"), std::string::npos) << outer_pointer;
}

/// Verifies emitted C++ names are unique after generated catalogs merge namespaces and host names are reserved.
TEST(SourceMaterializationTypeRendering, ResolvesEmittedTypeNameCollisionsAndSanitizesHostReservedTypeNames) {
    core::DataTypeDescriptor first;
    first.id = "type.duplicate.a";
    first.name = "DuplicateType";
    first.kind = core::DataTypeKind::structure;
    core::DataTypeDescriptor second = first;
    second.id = "type.duplicate.b";
    core::DataTypeDescriptor natural_suffix = first;
    natural_suffix.id = "type.duplicate.natural-suffix";
    natural_suffix.name = "DuplicateType_";
    core::DataTypeDescriptor guid;
    guid.id = "type.host.guid";
    guid.name = "GUID";
    guid.kind = core::DataTypeKind::structure;
    const auto host_typedef = [](std::string id, std::string name) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = core::DataTypeKind::typedef_type;
        return type;
    };
    const auto ldiv = host_typedef("type.host.ldiv", "ldiv_t");
    const auto lldiv = host_typedef("type.host.lldiv", "lldiv_t");
    const auto search_compare =
        host_typedef("type.host.search-compare", "_CoreCrtNonSecureSearchSortCompareFunction");
    const auto invalid_parameter_handler = host_typedef("type.host.invalid-parameter-handler",
                                                        "_invalid_parameter_handler");
    const auto host_aggregate = [](std::string id, std::string name) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.kind = core::DataTypeKind::structure;
        return type;
    };
    const auto jump_buffer = host_aggregate("type.host.jump-buffer", "_JUMP_BUFFER");
    const auto setjmp_float = host_aggregate("type.host.setjmp-float", "_SETJMP_FLOAT128");
    const auto io_buffer = host_aggregate("type.host.io-buffer", "_iobuf");
    const auto time = host_aggregate("type.host.tm", "tm");
    const auto file = host_typedef("type.host.file", "FILE");
    const auto setjmp_float_typedef = host_typedef("type.host.setjmp-float-typedef", "SETJMP_FLOAT128");
    const auto jump_type = host_typedef("type.host.jump-type", "_JBTYPE");
    const auto m128 = host_aggregate("type.host.m128i", "__m128i");
    const auto m256 = host_aggregate("type.host.m256i", "__m256i");

    const std::array types{second, natural_suffix, guid, first, ldiv, lldiv, search_compare,
                           invalid_parameter_handler, jump_buffer, setjmp_float, io_buffer, time, file,
                           setjmp_float_typedef, jump_type, m128, m256};
    const auto names = source::TypeRendering::index_source_type_names(types);
    EXPECT_FALSE(names.contains(first.id));
    ASSERT_TRUE(names.contains(second.id));
    EXPECT_EQ(names.at(second.id), "DuplicateType_2");
    EXPECT_FALSE(names.contains(natural_suffix.id));
    ASSERT_TRUE(names.contains(guid.id));
    EXPECT_EQ(names.at(guid.id), "GUID_");
    ASSERT_TRUE(names.contains(ldiv.id));
    EXPECT_EQ(names.at(ldiv.id), "ldiv_t_");
    ASSERT_TRUE(names.contains(lldiv.id));
    EXPECT_EQ(names.at(lldiv.id), "lldiv_t_");
    ASSERT_TRUE(names.contains(search_compare.id));
    EXPECT_EQ(names.at(search_compare.id), "_CoreCrtNonSecureSearchSortCompareFunction_");
    ASSERT_TRUE(names.contains(invalid_parameter_handler.id));
    EXPECT_EQ(names.at(invalid_parameter_handler.id), "_invalid_parameter_handler_");
    EXPECT_EQ(names.at(jump_buffer.id), "_JUMP_BUFFER_");
    EXPECT_EQ(names.at(setjmp_float.id), "_SETJMP_FLOAT128_");
    EXPECT_EQ(names.at(io_buffer.id), "_iobuf_");
    EXPECT_EQ(names.at(time.id), "tm_");
    EXPECT_EQ(names.at(file.id), "FILE_");
    EXPECT_EQ(names.at(setjmp_float_typedef.id), "SETJMP_FLOAT128_");
    EXPECT_EQ(names.at(jump_type.id), "_JBTYPE_");
    EXPECT_EQ(names.at(m128.id), "__m128i_");
    EXPECT_EQ(names.at(m256.id), "__m256i_");
}

/// Keeps a project's natural suffix reserved when assigning a source alias for a duplicate emitted type name.
TEST(SourceMaterializationTypeRendering, SkipsNaturalNamesWhenResolvingEmittedTypeCollisions) {
    core::DataTypeDescriptor first;
    first.id = "ghidra.type.100";
    first.name = "DuplicateClientId";
    first.kind = core::DataTypeKind::structure;
    core::DataTypeDescriptor duplicate = first;
    duplicate.id = "ghidra.type.200";
    core::DataTypeDescriptor natural_suffix = first;
    natural_suffix.id = "ghidra.type.300";
    natural_suffix.name = "DuplicateClientId_";

    const std::array types{duplicate, natural_suffix, first};
    const auto names = source::TypeRendering::index_source_type_names(types);
    ASSERT_TRUE(names.contains(duplicate.id));
    EXPECT_EQ(names.at(duplicate.id), "DuplicateClientId_2");
    EXPECT_FALSE(names.contains(first.id));
    EXPECT_FALSE(names.contains(natural_suffix.id));
}

/// Verifies duplicate project primitive spellings are preserved for creation-time name normalization.
TEST(SourceMaterializationTypeRendering, PreservesCanonicalPrimitiveNamesForImportedDuplicateTypes) {
    core::DataTypeDescriptor imported;
    imported.id = "ghidra.type.100";
    imported.name = "int4";
    imported.kind = core::DataTypeKind::signed_integer;
    imported.size = 4U;
    core::DataTypeDescriptor builtin = imported;
    builtin.id = "type.int4";

    const std::array types{imported, builtin};
    const auto names = source::TypeRendering::index_source_type_names(types);
    EXPECT_FALSE(names.contains(builtin.id));
    EXPECT_FALSE(names.contains(imported.id));
}

/// Verifies fallback collision checks query the emitted GZF scalar alias rather than its archive display name.
TEST(SourceMaterializationTypeRendering, DetectsGzfScalarCollisionsByEmittedSourceName) {
    core::DataTypeDescriptor builtin;
    builtin.id = "type.int4";
    builtin.name = "int4";
    builtin.kind = core::DataTypeKind::signed_integer;
    builtin.size = 4U;

    core::DataTypeDescriptor imported;
    imported.id = "ghidra.type.115";
    imported.name = "int";
    imported.kind = core::DataTypeKind::signed_integer;
    imported.size = 4U;
    imported.source_archive = "ghidra.gzf";

    EXPECT_EQ(source::TypeRendering::source_name(imported), "int4");
    const auto resolve_owner_id = [&builtin](std::string_view name_space,
                                             std::string_view source_name) -> std::optional<std::string> {
        EXPECT_TRUE(name_space.empty());
        if (source_name == builtin.name)
            return builtin.id;
        return std::nullopt;
    };
    EXPECT_TRUE(source::TypeRendering::has_duplicate_source_name(imported, resolve_owner_id));
    EXPECT_FALSE(source::TypeRendering::has_duplicate_source_name(builtin, resolve_owner_id));
}

/// Keeps MSVC's intrinsic integer keywords out of generated alias declarations and maps native spellings to builtins.
TEST(SourceMaterializationTypeRendering, RendersMsvcIntrinsicIntegerAliasesWithSafeNames) {
    core::DataTypeDescriptor int8;
    int8.id = "type.int8";
    int8.name = "int8";
    int8.kind = core::DataTypeKind::signed_integer;
    int8.size = 8U;
    int8.alignment = 8U;
    int8.signed_value = true;

    core::DataTypeDescriptor imported;
    imported.id = "ghidra.type.msvc.int64";
    imported.name = "__int64";
    imported.kind = core::DataTypeKind::typedef_type;
    imported.element_type = int8.id;
    imported.source_archive = "ghidra.gzf";

    const std::array types{int8, imported};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling = [&find_type](std::string_view id) {
            return source::TypeRendering::source_spelling(id, find_type);
        },
        .source_type_declaration = [&find_type](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
        },
    };

    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/msvc.h", context);

    EXPECT_EQ(source::TypeRendering::source_name(imported), "recode_int64");
    EXPECT_NE(header.find("using recode_int64 = int8;"), std::string::npos) << header;
    EXPECT_EQ(header.find("using __int64 ="), std::string::npos) << header;
    ASSERT_TRUE(source::TypeRendering::builtin_type_identity_from_source("__int64").has_value());
    EXPECT_EQ(source::TypeRendering::builtin_type_identity_from_source("__int64")->value(), "type.int8");
}

TEST(SourceMaterializationTypeRendering, DeclaresNativeUnknownWidthsAndUnambiguousArrayIndexing) {
    const std::array<core::DataTypeDescriptor, 0> types{};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/builtins.h", {});

    EXPECT_NE(header.find("using unkbyte1 = ::std::uint8_t;"), std::string::npos);
    EXPECT_NE(header.find("using unkbyte8 = ::std::uint64_t;"), std::string::npos);
    for (const auto width : {3U, 5U, 6U, 7U}) {
        const auto extent = std::to_string(width);
        EXPECT_NE(header.find("using unkbyte" + extent + " = ::re::unknown_bytes<" + extent + "U>;"),
                  std::string::npos);
    }
    EXPECT_NE(header.find("::std::uint8_t bytes[Width];"), std::string::npos);
    EXPECT_NE(header.find("unknown_bytes(const Value& value) noexcept"), std::string::npos);
    EXPECT_NE(header.find("address_result_cast(Value value) noexcept"), std::string::npos);
    EXPECT_NE(header.find("requires { static_cast<Target>(value); }"), std::string::npos);
    EXPECT_NE(header.find("constexpr operator ::std::uint64_t() const noexcept"), std::string::npos);
    EXPECT_NE(header.find("::std::memcpy(bytes, ::std::addressof(value), copy_size);"), std::string::npos);
    EXPECT_NE(header.find("requires (::std::is_integral_v<Index>)\n"
                          "    [[nodiscard]] constexpr Element& operator[](Index index)"), std::string::npos);
    EXPECT_NE(header.find("constexpr const Element& operator[](Index index) const"), std::string::npos);
}

/// Makes the unknown-byte storage type name visible before builtin aliases use it.
TEST(SourceMaterializationTypeRendering, DeclaresUnknownByteTemplateBeforeBuiltinAliases) {
    core::DataTypeDescriptor undefined;
    undefined.id = "type.undefined";
    undefined.name = "undefined";
    undefined.kind = core::DataTypeKind::unknown;
    undefined.size = 1U;
    undefined.alignment = 1U;

    const std::array types{undefined};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/builtins.h", {});
    const auto forward_declaration = header.find("template <::std::size_t Width>\nstruct unknown_bytes;");
    const auto alias = header.find("using undefined = ::re::unknown_bytes<1U>;");
    const auto definition = header.find("struct unknown_bytes {");

    ASSERT_NE(forward_declaration, std::string::npos) << header;
    ASSERT_NE(alias, std::string::npos) << header;
    ASSERT_NE(definition, std::string::npos) << header;
    EXPECT_LT(forward_declaration, alias) << header;
    EXPECT_LT(alias, definition) << header;
}

/// Keeps missing Ghidra floating-point primitive spellings available through the shared generated prelude.
TEST(SourceMaterializationTypeRendering, EmitsGhidraFloatingPointPrimitiveAliases) {
    const std::array<core::DataTypeDescriptor, 0> types{};
    const source::GeneratedSourceTextContext context{};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/builtins.h", context);

    EXPECT_NE(header.find("using float4 = float;"), std::string::npos) << header;
    EXPECT_NE(header.find("using float8 = double;"), std::string::npos) << header;
    EXPECT_NE(header.find("using ulong = unsigned long;"), std::string::npos) << header;
    EXPECT_EQ(header.find("using unsigned long ="), std::string::npos) << header;
    EXPECT_EQ(header.find("using long ="), std::string::npos) << header;
    EXPECT_NE(header.find("using wchar_t_ = wchar_t;"), std::string::npos) << header;
    EXPECT_NE(header.find("namespace re {"), std::string::npos) << header;
    EXPECT_EQ(header.find("imported_api"), std::string::npos) << header;
    EXPECT_EQ(header.find("LoadLibraryW"), std::string::npos) << header;
    EXPECT_EQ(header.find("GetProcAddress"), std::string::npos) << header;
    EXPECT_NE(header.find("class subpiece_reference"), std::string::npos) << header;
    EXPECT_NE(header.find("operator=(Result value) noexcept"), std::string::npos) << header;
    EXPECT_NE(header.find("Width <= 16U"), std::string::npos) << header;
    EXPECT_NE(header.find("::std::array<::std::uint8_t, Width>"), std::string::npos) << header;
    EXPECT_NE(header.find("subpiece(const Value& value) noexcept"), std::string::npos) << header;
    EXPECT_NE(header.find("constexpr ::std::uint16_t CONCAT11(High high, Low low) noexcept"),
              std::string::npos) << header;
    EXPECT_NE(header.find("constexpr ::std::uint64_t CONCAT44(High high, Low low) noexcept"),
              std::string::npos) << header;
    EXPECT_EQ(header.find("Reconstructs the 64-bit value formed from two 32-bit decompiler operands"),
              std::string::npos) << header;
    EXPECT_EQ(header.find("recode_materialized_subpiece"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_materialized_array"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_materialized_"), std::string::npos) << header;
    EXPECT_NE(header.find("constexpr ::std::uint64_t CONCAT71(High high, Low low) noexcept"), std::string::npos)
        << header;
    EXPECT_NE(header.find("constexpr ::std::uint64_t CONCAT44(Value value) noexcept"), std::string::npos) << header;
    EXPECT_EQ(header.find("function_pointer_traits"), std::string::npos) << header;
    EXPECT_EQ(header.find("invoke_return_storage"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_call::invoke"), std::string::npos) << header;
    EXPECT_NE(header.find("using unkint7 = ::std::uint64_t;"), std::string::npos) << header;
    EXPECT_NE(header.find("constexpr ::std::uint8_t SUB41(Value value, Offset offset) noexcept"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("requires (::std::is_enum_v<Left> && ::std::is_enum_v<Right>)"), std::string::npos)
        << header;
    EXPECT_NE(header.find("return static_cast<LeftValue>(left) - static_cast<RightValue>(right);"),
              std::string::npos)
        << header;
}

/// Emits compile-only stubs from the active SLA names and keeps semantic square root support architecture-neutral.
TEST(SourceMaterializationTypeRendering, EmitsDynamicSleighUserOperationStubsAndSquareRoot) {
    const std::array<core::DataTypeDescriptor, 0> types{};
    const source::GeneratedSourceTextContext context{
        .builtin_user_operation_names = {"LOCK", "UNLOCK", "vmovntdq_avx", "LOCK", "invalid-op"},
    };

    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/builtins.h", context);

    EXPECT_NE(header.find("inline auto sqrt(Value value) noexcept"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("namespace userop_detail {"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_materialized_"), std::string::npos) << header;
    EXPECT_NE(header.find("operator=(const Element (&source)[SourceExtent]) noexcept"), std::string::npos)
        << header;
    EXPECT_NE(header.find("constexpr operator Pointer() noexcept { return reinterpret_cast<Pointer>(values); }"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("constexpr operator Value() const noexcept"), std::string::npos) << header;
    EXPECT_EQ(header.find("explicit constexpr operator Value() const noexcept"), std::string::npos) << header;
    EXPECT_NE(header.find("inline auto LOCK(Arguments&&... arguments) noexcept"), std::string::npos) << header;
    EXPECT_NE(header.find("inline auto UNLOCK(Arguments&&... arguments) noexcept"), std::string::npos) << header;
    EXPECT_NE(header.find("inline auto vmovntdq_avx(Arguments&&... arguments) noexcept"), std::string::npos)
        << header;
    EXPECT_EQ(header.find("inline void LOCK()"), std::string::npos) << header;
    EXPECT_EQ(header.find("invalid-op"), std::string::npos) << header;
    EXPECT_EQ(header.find("inline auto LOCK(Arguments&&... arguments) noexcept"),
              header.rfind("inline auto LOCK(Arguments&&... arguments) noexcept"))
        << header;
}

/// Verifies canonical floating built-ins own their aliases without a second fallback declaration.
TEST(SourceMaterializationTypeRendering, UsesCanonicalFloatingBuiltinDeclarations) {
    core::DataTypeDescriptor float4;
    float4.id = "type.float4";
    float4.name = "float4";
    float4.kind = core::DataTypeKind::floating_point;
    float4.size = 4U;
    core::DataTypeDescriptor float8 = float4;
    float8.id = "type.float8";
    float8.name = "float8";
    float8.size = 8U;

    const std::array types{float4, float8};
    const source::GeneratedSourceTextContext context{};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/builtins.h", context);
    ASSERT_NE(header.find("using float4 = float;"), std::string::npos) << header;
    ASSERT_NE(header.find("using float8 = double;"), std::string::npos) << header;
    EXPECT_EQ(header.find("using float4 = float;"), header.rfind("using float4 = float;")) << header;
    EXPECT_EQ(header.find("using float8 = double;"), header.rfind("using float8 = double;")) << header;
}

/// Verifies readable imported identifiers stay intact while invalid names map to readable compilable spellings.
TEST(SourceMaterializationTypeRendering, PreservesReadableIdentifiersAndRendersInvalidOnesReadably) {
    const auto dollar_name = source::TypeRendering::source_identifier("$fun");
    const auto punctuation_name = source::TypeRendering::source_identifier("??fdfda");
    EXPECT_EQ(dollar_name, "fun");
    EXPECT_EQ(punctuation_name, "_fdfda");
    EXPECT_EQ(source::TypeRendering::source_identifier("__query_new_handler$fin$0"), "__query_new_handlerfin0");
    EXPECT_EQ(source::TypeRendering::source_identifier("`quoted'"), "quoted");
    EXPECT_EQ(source::TypeRendering::source_identifier("operator()"), "operator_");
    EXPECT_EQ(source::TypeRendering::source_identifier("xxx<yy>"), "xxx_yy");
    EXPECT_EQ(source::TypeRendering::source_identifier("crt_seh_guarded_call<int>"), "crt_seh_guarded_call_int");
    EXPECT_EQ(source::TypeRendering::source_identifier("1st-option"), "n_1st_option");
    EXPECT_EQ(source::TypeRendering::source_identifier("_fclose_internal"), "_fclose_internal");
    EXPECT_EQ(source::TypeRendering::source_identifier("__crt_cached_ptd_host"), "__crt_cached_ptd_host");
    EXPECT_EQ(source::TypeRendering::source_identifier("uint2"), "uint2");
    EXPECT_EQ(dollar_name, source::TypeRendering::source_identifier("fun"));
    EXPECT_EQ(source::TypeRendering::source_namespace_name("engine::module"), "engine::module_");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("engine"), "engine");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("DName"), "DName");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("tagVARIANT"), "tagVARIANT");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("_CONTEXT"), "_CONTEXT");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("__crt_cached_ptd_host"),
              "crt_cached_ptd_host_ns");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("__FrameHandler3"), "FrameHandler3_ns");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("type_info"), "type_info_ns");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("fflush"), "fflush_ns");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("_wsetlocale"), "wsetlocale_ns");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("_putwch"), "putwch_ns");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("std::runtime"), "std_::runtime");
    EXPECT_EQ(source::TypeRendering::source_qualified_name("$global", "engine"), "engine::global");
    EXPECT_EQ(source::TypeRendering::source_identifier("recode_type_namespace_engine"), "recode_type_namespace_engine");
    EXPECT_EQ(source::TypeRendering::source_global_qualified_name("global", "engine", "symbol.global"),
              "engine::global");
    EXPECT_EQ(source::TypeRendering::source_qualified_function_name("$fun", "class"), "class_::fun");
    EXPECT_EQ(source::TypeRendering::source_qualified_function_name("function", ""), "function");
    EXPECT_EQ(source::TypeRendering::source_global_identifier("internal_state", "Symbols:5060"),
              "internal_state");
}

/// Verifies same-named globals from separate imported catalogs get distinct, stable C++ identifiers.
TEST(SourceMaterializationTypeRendering, DisambiguatesGlobalIdentifiersByStableIdentity) {
    const auto first = source::TypeRendering::source_global_disambiguated_identifier("ExceptionTemplate", "global.ram.0x140010DC8");
    const auto second = source::TypeRendering::source_global_disambiguated_identifier("ExceptionTemplate", "global.ram.0x140010DD0");
    EXPECT_NE(first, second);
    EXPECT_EQ(first, source::TypeRendering::source_global_disambiguated_identifier("ExceptionTemplate", "global.ram.0x140010DC8"));
    EXPECT_TRUE(first.starts_with("ExceptionTemplate__"));
}

/// Keeps a recovered image cookie separate from MSVC's compiler-known CRT security-cookie symbol.
TEST(SourceMaterializationTypeRendering, RenamesCompilerReservedSecurityCookieGlobal) {
    EXPECT_EQ(source::TypeRendering::source_global_identifier("__security_cookie", "global.security-cookie"),
              "recode_global___security_cookie");
    EXPECT_EQ(source::TypeRendering::source_global_qualified_name("__security_cookie", "",
                                                                  "global.security-cookie"),
              "recode_global___security_cookie");
}

/// Keeps linker identities tied to emitted type facts for GZF's unknown pointees and multidimensional arrays.
TEST(SourceMaterializationTypeRendering, ResolvesMsvcGlobalLinkageFromTypedDeclaratorFacts) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    core::DataTypeDescriptor byte;
    byte.id = "type.uint1";
    byte.name = "uint1";
    byte.kind = core::DataTypeKind::unsigned_integer;
    byte.size = 1U;
    types.emplace(byte.id, byte);

    core::DataTypeDescriptor inner_array;
    inner_array.id = "type.byte_table_row";
    inner_array.name = "byte_table_row";
    inner_array.kind = core::DataTypeKind::array;
    inner_array.size = 257U;
    inner_array.element_count = 257U;
    inner_array.element_type = byte.id;
    inner_array.source_archive = "ghidra.gzf";
    types.emplace(inner_array.id, inner_array);

    core::DataTypeDescriptor table;
    table.id = "type.byte_table";
    table.name = "byte_table";
    table.kind = core::DataTypeKind::array;
    table.size = 257U;
    table.element_count = 1U;
    table.element_type = inner_array.id;
    table.source_archive = "ghidra.gzf";
    types.emplace(table.id, table);

    core::DataTypeDescriptor callback_pointer;
    callback_pointer.id = "type.engine_callbacks";
    callback_pointer.name = "engine_callbacks";
    callback_pointer.kind = core::DataTypeKind::pointer;
    callback_pointer.size = 8U;
    callback_pointer.element_type = "ghidra.type.0";
    callback_pointer.source_archive = "ghidra.gzf";
    types.emplace(callback_pointer.id, callback_pointer);

    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling = [&find_type](std::string_view id) {
            return source::TypeRendering::source_spelling(id, find_type);
        },
        .source_type_declaration = [&find_type](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
        },
    };
    std::map<std::string, core::GeneratedGlobalSymbol> symbols;
    symbols.emplace("Symbols:935", core::GeneratedGlobalSymbol{
        .id = "Symbols:935", .name = "_mbctypes", .type_id = table.id, .space = "ram", .address = 0x1000U,
        .size = 257U});
    symbols.emplace("Symbols:282", core::GeneratedGlobalSymbol{
        .id = "Symbols:282", .name = "engine_callbacks", .type_id = callback_pointer.id, .space = "ram",
        .address = 0x2000U, .size = 8U});
    std::vector<core::SourceMaterializationGlobalLinkageRequest> linkage_requests;

    const auto generated = source::GeneratedSourceTextBuilder::render_global_file(
        symbols, context, {}, {}, {}, nullptr, {}, {}, false, {}, true, {}, &linkage_requests);

    EXPECT_NE(generated.find("uint1 _mbctypes[1][257]{};"), std::string::npos) << generated;
    EXPECT_NE(generated.find("void_t* engine_callbacks{};"), std::string::npos) << generated;
    ASSERT_EQ(linkage_requests.size(), 2U);
    const auto table_linkage = std::ranges::find(linkage_requests, "Symbols:935",
                                                  &core::SourceMaterializationGlobalLinkageRequest::global_id);
    ASSERT_NE(table_linkage, linkage_requests.end());
    EXPECT_EQ(table_linkage->emitted_base_type, "uint1");
    EXPECT_EQ(table_linkage->array_extents, (std::vector<std::uint64_t>{1U, 257U}));
    EXPECT_EQ(table_linkage->pointer_depth, 0U);

    const auto pointer_linkage = std::ranges::find(linkage_requests, "Symbols:282",
                                                    &core::SourceMaterializationGlobalLinkageRequest::global_id);
    ASSERT_NE(pointer_linkage, linkage_requests.end());
    EXPECT_EQ(pointer_linkage->emitted_base_type, "void_t");
    EXPECT_TRUE(pointer_linkage->array_extents.empty());
    EXPECT_EQ(pointer_linkage->pointer_depth, 1U);

    std::vector<core::DataTypeDescriptor> descriptors;
    for (const auto& [unused, descriptor] : types) {
        static_cast<void>(unused);
        descriptors.push_back(descriptor);
    }
    const auto table_name = source::SourceMaterializationService{}.resolve_global_linkage(*table_linkage, descriptors);
    ASSERT_TRUE(table_name) << table_name.error().message;
    EXPECT_EQ(table_name->link_name, "?_mbctypes@@3PAY0BAB@EA");
    const auto pointer_name = source::SourceMaterializationService{}.resolve_global_linkage(*pointer_linkage, descriptors);
    ASSERT_TRUE(pointer_name) << pointer_name.error().message;
    EXPECT_EQ(pointer_name->link_name, "?engine_callbacks@@3PEAXEA");

    const auto three_dimensional = source::SourceMaterializationService{}.resolve_global_linkage(
        core::SourceMaterializationGlobalLinkageRequest{.global_id = "global.rank3",
                                                        .qualified_name = "three_dimensional",
                                                        .emitted_base_type = "uint1",
                                                        .array_extents = {2U, 3U, 4U}},
        descriptors);
    ASSERT_TRUE(three_dimensional) << three_dimensional.error().message;
    EXPECT_EQ(three_dimensional->link_name, "?three_dimensional@@3PAY123EA");
}

/// Verifies project declarations keep canonical namespace paths instead of acquiring materialization suffixes.
TEST(SourceMaterializationTypeRendering, PreservesProjectNamespaceNamesWithoutDeclarationLookups) {
    EXPECT_EQ(source::TypeRendering::source_namespace_name("DName"), "DName");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("engine::Asset::detail"), "engine::Asset::detail");
    EXPECT_EQ(source::TypeRendering::source_namespace_name("engine::Entity"), "engine::Entity");
}

/// Verifies normalized type names and sanitized template namespaces render without project collision suffixes.
TEST(SourceMaterializationTypeRendering, PreservesSanitizedTemplateNamespaceAfterTypeCollisionNormalization) {
    core::DataTypeDescriptor cached_int;
    cached_int.id = "type.cached_int";
    cached_int.name = "cached_int_";
    cached_int.namespace_name = "__crt_cached_ptd_host";
    cached_int.kind = core::DataTypeKind::structure;
    cached_int.size = 1U;
    cached_int.alignment = 1U;

    core::DataTypeDescriptor guard;
    guard.id = "type.cached_guard";
    guard.name = "guard";
    guard.namespace_name = "__crt_cached_ptd_host::cached<int>";
    guard.kind = core::DataTypeKind::structure;
    guard.size = 1U;
    guard.alignment = 1U;

    const auto render_namespace = [](std::string_view name_space) {
        return source::TypeRendering::source_namespace_name(name_space);
    };
    const source::GeneratedSourceTextContext context{.source_namespace_name = render_namespace};
    const std::array declarations{cached_int, guard};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/__crt_cached_ptd_host.h", context);

    EXPECT_NE(header.find("namespace cached_int {"), std::string::npos) << header;
    EXPECT_NE(header.find("guard {"), std::string::npos) << header;
    EXPECT_EQ(header.find("namespace cached_int_1 {"), std::string::npos) << header;
}

/// Verifies type and global namespaces come from stored metadata rather than synthetic function wrappers.
TEST(SourceMaterializationTypeRendering, KeepsOnlyStoredNamespacesForTypesAndGlobals) {
    core::DataTypeDescriptor type;
    type.id = "type.library_record";
    type.name = "LibraryRecord";
    type.namespace_name = "winnt";
    type.kind = core::DataTypeKind::structure;
    type.size = 1U;
    type.alignment = 1U;

    const auto find_type = [&type](std::string_view id) -> const core::DataTypeDescriptor* {
        return id == type.id ? std::addressof(type) : nullptr;
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            },
    };
    const std::array types{type};
    const auto header =
        source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/winnt/LibraryRecord.h", context);
    std::map<std::string, source::GeneratedGlobalSymbol> globals;
    globals.emplace("Symbols:winnt", source::GeneratedGlobalSymbol{.id = "Symbols:winnt",
                                                                   .name = "library_state",
                                                                   .type_id = type.id,
                                                                   .space = "ram",
                                                                   .address = 0x1000U,
                                                                   .size = 1U,
                                                                   .namespace_name = "winnt"});
    const auto global_header = source::GeneratedSourceTextBuilder::render_global_file(globals, context);

    EXPECT_NE(header.find("namespace winnt {"), std::string::npos) << header;
    EXPECT_NE(header.find("struct LibraryRecord"), std::string::npos) << header;
    EXPECT_NE(global_header.find("namespace winnt {"), std::string::npos) << global_header;
    EXPECT_NE(global_header.find("inline ::winnt::LibraryRecord library_state{};"), std::string::npos) << global_header;
    EXPECT_EQ(header.find("recode_function_namespace_"), std::string::npos) << header;
    EXPECT_EQ(global_header.find("recode_function_namespace_"), std::string::npos) << global_header;
    EXPECT_EQ(source::TypeRendering::source_namespace_name(""), "");
}

/// Adjacent same-namespace declarations share one block; the automatic grouping option never overrides manual order.
TEST(SourceMaterializationTypeRendering, GroupsAdjacentTypeNamespacesAndPreservesManualMemberOrder) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    const auto add_type = [&](std::string id, std::string name, std::string name_space) {
        core::DataTypeDescriptor type;
        type.id = std::move(id);
        type.name = std::move(name);
        type.namespace_name = std::move(name_space);
        type.kind = core::DataTypeKind::structure;
        type.size = 1U;
        type.alignment = 1U;
        types.emplace(type.id, std::move(type));
    };
    add_type("type.engine_alpha", "Alpha", "engine");
    add_type("type.engine_beta", "Beta", "engine");
    add_type("type.render_other", "Other", "render");
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            },
    };
    const std::array automatic_types{types.at("type.render_other"), types.at("type.engine_beta"),
                                     types.at("type.engine_alpha")};
    core::GeneratedSourceFile layout;
    layout.id = "type-layout-adjacent";
    layout.relative_path = "types/engine.h";
    layout.kind = core::GeneratedSourceFileKind::header;
    layout.order_mode = core::GeneratedSourceOrderMode::automatic;
    for (const auto& type : automatic_types)
        layout.members.push_back(
            {core::GeneratedSourceEntityKind::data_type, type.id, core::GeneratedSourceEntityRole::declaration});

    const auto automatic =
        source::GeneratedSourceTextBuilder::render_type_declarations(automatic_types, layout.relative_path, context, &layout);
    const auto count_openings = [](std::string_view source_text, std::string_view opening) {
        std::size_t count{};
        std::size_t position{};
        while ((position = source_text.find(opening, position)) != std::string_view::npos) {
            ++count;
            position += opening.size();
        }
        return count;
    };
    EXPECT_EQ(count_openings(automatic, "namespace engine {"), 2U) << automatic;
    const auto definition_namespace = automatic.rfind("namespace engine {");
    ASSERT_NE(definition_namespace, std::string::npos) << automatic;
    EXPECT_LT(automatic.find("Alpha {", definition_namespace), automatic.find("Beta {", definition_namespace))
        << automatic;

    layout.order_mode = core::GeneratedSourceOrderMode::manual;
    layout.group_by_namespace = true; // Simulates a stale setting submitted by an older UI client.
    layout.members = {
        {core::GeneratedSourceEntityKind::data_type, "type.engine_beta", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, "type.render_other", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, "type.engine_alpha", core::GeneratedSourceEntityRole::declaration},
    };
    const auto manual =
        source::GeneratedSourceTextBuilder::render_type_declarations(automatic_types, layout.relative_path, context, &layout);
    const auto beta = manual.find("// <recode-type id=\"type.engine_beta\">");
    const auto other = manual.find("// <recode-type id=\"type.render_other\">");
    const auto alpha = manual.find("// <recode-type id=\"type.engine_alpha\">");
    ASSERT_NE(beta, std::string::npos) << manual;
    ASSERT_NE(other, std::string::npos) << manual;
    ASSERT_NE(alpha, std::string::npos) << manual;
    EXPECT_LT(beta, other) << manual;
    EXPECT_LT(other, alpha) << manual;
    EXPECT_EQ(count_openings(manual, "namespace engine {"), 3U) << manual;
}

/// A legacy binding is a manual same-file order even before a generic generated-source layout has been persisted.
TEST(SourceMaterializationTypeRendering, GenericHeaderMembershipKeepsOrderAcrossParameterRename) {
    core::DataTypeDescriptor zulu;
    zulu.id = "type.order.zulu";
    zulu.name = "Zulu";
    zulu.kind = core::DataTypeKind::structure;
    zulu.size = 1U;
    zulu.alignment = 1U;

    core::DataTypeDescriptor callback;
    callback.id = "type.order.callback";
    callback.name = "Callback";
    callback.kind = core::DataTypeKind::function_definition;
    callback.size = 8U;
    callback.alignment = 8U;
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = "type.void",
        .parameters = {core::DataTypeParameter{.id = "parameter.order.callback",
                                               .name = "param_0",
                                               .type_id = "type.uint32",
                                               .ordinal = 0U}},
    };

    core::DataTypeDescriptor alpha = zulu;
    alpha.id = "type.order.alpha";
    alpha.name = "Alpha";

    core::GeneratedSourceFile layout;
    layout.id = "source-file.order.manual";
    layout.relative_path = "types/order.h";
    layout.kind = core::GeneratedSourceFileKind::header;
    layout.order_mode = core::GeneratedSourceOrderMode::manual;
    layout.members = {
        {core::GeneratedSourceEntityKind::data_type, zulu.id, core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, callback.id, core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::data_type, alpha.id, core::GeneratedSourceEntityRole::declaration},
    };
    ASSERT_EQ(layout.order_mode, core::GeneratedSourceOrderMode::manual);
    ASSERT_EQ(layout.members.size(), 3U);
    EXPECT_EQ(layout.members[0].entity_id, zulu.id);
    EXPECT_EQ(layout.members[1].entity_id, callback.id);
    EXPECT_EQ(layout.members[2].entity_id, alpha.id);

    auto void_type = core::DataTypeDescriptor{};
    void_type.id = "type.void";
    void_type.name = "void";
    void_type.kind = core::DataTypeKind::void_type;
    auto uint32_type = core::DataTypeDescriptor{};
    uint32_type.id = "type.uint32";
    uint32_type.name = "uint32_t";
    uint32_type.kind = core::DataTypeKind::unsigned_integer;
    uint32_type.size = 4U;
    const std::map<std::string, core::DataTypeDescriptor, std::less<>> type_lookup{
        {zulu.id, zulu}, {callback.id, callback}, {alpha.id, alpha}, {void_type.id, void_type},
        {uint32_type.id, uint32_type}};
    const auto find_type = [&type_lookup](std::string_view type_id) -> const core::DataTypeDescriptor* {
        const auto found = type_lookup.find(type_id);
        return found == type_lookup.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling = [&find_type](std::string_view type_id) {
            return source::TypeRendering::source_spelling(type_id, find_type);
        },
        .source_type_declaration = [&find_type](std::string_view type_id, std::string declarator) {
            return source::TypeRendering::source_declaration(type_id, std::move(declarator), find_type);
        },
    };
    const auto render = [&](const core::DataTypeDescriptor& signature) {
        // Deliberately pass descriptors in a different order from the legacy binding.
        const std::array input_types{alpha, signature, zulu};
        return source::GeneratedSourceTextBuilder::render_type_declarations(
            input_types, "types/shared.h", context, &layout);
    };
    const auto before = render(callback);
    auto renamed_callback = callback;
    renamed_callback.function_signature->parameters.front().name = "lol";
    const auto after = render(renamed_callback);
    const auto marker_for = [](std::string_view type_id) {
        return std::string{"// <recode-type id=\""} + std::string{type_id} + "\">";
    };
    const auto assert_order = [&](std::string_view header) {
        const auto zulu_marker = header.find(marker_for(zulu.id));
        const auto callback_marker = header.find(marker_for(callback.id));
        const auto alpha_marker = header.find(marker_for(alpha.id));
        ASSERT_NE(zulu_marker, std::string_view::npos) << header;
        ASSERT_NE(callback_marker, std::string_view::npos) << header;
        ASSERT_NE(alpha_marker, std::string_view::npos) << header;
        EXPECT_LT(zulu_marker, callback_marker) << header;
        EXPECT_LT(callback_marker, alpha_marker) << header;
    };
    assert_order(before);
    assert_order(after);
    EXPECT_NE(before.find("param_0"), std::string::npos) << before;
    EXPECT_EQ(after.find("param_0"), std::string::npos) << after;
    EXPECT_NE(after.find("lol"), std::string::npos) << after;
}

/// Nested namespaces retain a shared outer scope across adjacent declarations in both emitted phases.
TEST(SourceMaterializationTypeRendering, SharesCommonPrefixesForAdjacentNestedNamespaces) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    for (const auto& [id, name] : std::array{
             std::pair{"type.engine_entity", "Entity"},
             std::pair{"type.engine_ped", "Ped"},
             std::pair{"type.engine_vehicle", "Vehicle"},
         }) {
        core::DataTypeDescriptor type;
        type.id = id;
        type.name = name;
        type.namespace_name = std::string{"engine::"} + name;
        type.kind = core::DataTypeKind::structure;
        type.size = 1U;
        type.alignment = 1U;
        types.emplace(type.id, std::move(type));
    }
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            },
    };
    const std::array nested_types{types.at("type.engine_entity"), types.at("type.engine_ped"),
                                  types.at("type.engine_vehicle")};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(nested_types, "types/engine.h", context);
    const auto count_openings = [](std::string_view source_text, std::string_view opening) {
        std::size_t count{};
        std::size_t position{};
        while ((position = source_text.find(opening, position)) != std::string_view::npos) {
            ++count;
            position += opening.size();
        }
        return count;
    };

    // One `engine` scope contains all three nested forward declarations and one contains all definitions.
    EXPECT_EQ(count_openings(header, "namespace engine {"), 2U) << header;
}

/// Verifies generated declarations use the imported type and global names without identity-derived suffixes.
TEST(SourceMaterializationTypeRendering, RendersImportedTypeAndGlobalNamesDirectly) {
    core::DataTypeDescriptor state_type;
    state_type.id = "type.mbstatt";
    state_type.name = "_Mbstatt";
    state_type.kind = core::DataTypeKind::structure;
    state_type.size = 1U;
    state_type.alignment = 1U;

    const auto find_type = [&state_type](std::string_view id) -> const core::DataTypeDescriptor* {
        return id == state_type.id ? std::addressof(state_type) : nullptr;
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            },
    };
    const std::array declarations{state_type};
    const auto type_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(declarations, "types/pdb/Mbstatt.h", context);
    std::map<std::string, source::GeneratedGlobalSymbol> globals;
    globals.emplace("Symbols:5060",
                    source::GeneratedGlobalSymbol{"Symbols:5060", "internal_state", state_type.id, "ram", 0x1000U, 1U});
    const auto global_header = source::GeneratedSourceTextBuilder::render_global_file(globals, context);

    EXPECT_NE(type_header.find("struct alignas(1) _Mbstatt {"), std::string::npos) << type_header;
    EXPECT_EQ(type_header.find("_Mbstatt_recode_type_"), std::string::npos) << type_header;
    EXPECT_NE(global_header.find("inline ::_Mbstatt internal_state{};"), std::string::npos) << global_header;
    EXPECT_EQ(global_header.find("recode_global_internal_state_"), std::string::npos) << global_header;
}

/// Verifies meaningful function-type names from GZF retain their imported namespace and spelling.
TEST(SourceMaterializationTypeRendering, PreservesNamedGzfFunctionTypeNamesAndNamespaces) {
    const core::DataTypeDescriptor callback{
        .id = "ghidra.type.callback",
        .name = "callback_t",
        .namespace_name = "engine::callbacks",
        .kind = core::DataTypeKind::function_definition,
        .source_archive = "ghidra.gzf",
    };

    EXPECT_EQ(source::TypeRendering::source_name(callback), "callback_t");
    EXPECT_EQ(source::TypeRendering::qualified_name(callback), "::engine::callbacks::callback_t");
}

/// Verifies Ghidra's reserved -1 datatype sentinel renders as void rather than an unsigned pseudo-type identity.
TEST(SourceMaterializationTypeRendering, RendersGhidraNullDatatypeSentinelAsVoid) {
    constexpr std::string_view null_datatype_id = "ghidra.type.18446744073709551615";
    const core::DataTypeDescriptor pointer{.id = "pointer_to_null",
                                           .name = "pointer_to_null",
                                           .kind = core::DataTypeKind::pointer,
                                           .element_type = std::string{null_datatype_id},
                                           .source_archive = "ghidra.gzf"};
    const auto resolve = [&pointer](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        if (id == pointer.id)
            return pointer;
        return std::nullopt;
    };

    EXPECT_TRUE(source::TypeRendering::is_ghidra_null_type_identity(null_datatype_id));
    EXPECT_EQ(source::TypeRendering::source_spelling(null_datatype_id, resolve), "void_t");
    EXPECT_EQ(source::TypeRendering::source_declaration(null_datatype_id, "value", resolve), "void_t value");
    EXPECT_EQ(source::TypeRendering::source_spelling(pointer.id, resolve), "void_t*");
    EXPECT_EQ(source::TypeRendering::source_declaration(pointer.id, "value", resolve), "void_t *value");
    EXPECT_EQ(source::TypeRendering::display_name(null_datatype_id, resolve), "void_t");
}

/// Verifies a batch spelling cache resolves shared GZF wrapper targets only once.
TEST(SourceMaterializationTypeRendering, MemoizesSharedSourceSpellingsWithinOneBatch) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    types.emplace("scalar", core::DataTypeDescriptor{.id = "scalar",
                                                     .name = "int4",
                                                     .kind = core::DataTypeKind::signed_integer,
                                                     .source_archive = "ghidra.gzf"});
    types.emplace("pointer", core::DataTypeDescriptor{.id = "pointer",
                                                      .name = "int4_pointer",
                                                      .kind = core::DataTypeKind::pointer,
                                                      .element_type = "scalar",
                                                      .source_archive = "ghidra.gzf"});
    types.emplace("array", core::DataTypeDescriptor{.id = "array",
                                                    .name = "int4_array",
                                                    .kind = core::DataTypeKind::array,
                                                    .element_type = "scalar",
                                                    .element_count = 8U,
                                                    .source_archive = "ghidra.gzf"});
    std::map<std::string, std::size_t, std::less<>> resolution_counts;
    const auto resolve = [&types, &resolution_counts](std::string_view id) -> std::optional<core::DataTypeDescriptor> {
        ++resolution_counts[std::string{id}];
        const auto found = types.find(id);
        return found == types.end() ? std::nullopt : std::optional{found->second};
    };
    std::map<std::string, std::string, std::less<>> spellings;

    EXPECT_EQ(source::TypeRendering::source_spelling("pointer", resolve, spellings), "int4*");
    const auto scalar_resolutions_after_pointer = resolution_counts.at("scalar");
    EXPECT_EQ(source::TypeRendering::source_spelling("array", resolve, spellings), "int4[8]");
    EXPECT_EQ(resolution_counts.at("scalar"), scalar_resolutions_after_pointer);
    EXPECT_EQ(scalar_resolutions_after_pointer, 1U);
    EXPECT_EQ(spellings.size(), 3U);
}

/// Verifies preserved GZF built-in spellings remain valid C types even when their archived descriptor kind is unknown.
TEST(SourceMaterializationTypeRendering, PreservesBuiltinFloatingAndWideCharacterTypeNames) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    core::DataTypeDescriptor float_type;
    float_type.id = "ghidra.type.float";
    float_type.name = "float";
    float_type.kind = core::DataTypeKind::unknown;
    float_type.size = 4U;
    float_type.source_archive = "ghidra.gzf";
    types.emplace(float_type.id, float_type);

    core::DataTypeDescriptor wide_character_type;
    wide_character_type.id = "ghidra.type.wchar";
    wide_character_type.name = "wchar_t_";
    wide_character_type.source_name = "wchar_t";
    wide_character_type.kind = core::DataTypeKind::unknown;
    wide_character_type.size = 2U;
    wide_character_type.source_archive = "ghidra.gzf";
    types.emplace(wide_character_type.id, wide_character_type);

    core::DataTypeDescriptor unicode_character_type;
    unicode_character_type.id = "native.type.char32";
    unicode_character_type.name = "char32_t";
    unicode_character_type.kind = core::DataTypeKind::typedef_type;
    unicode_character_type.size = 4U;
    types.emplace(unicode_character_type.id, unicode_character_type);

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };

    EXPECT_EQ(source::TypeRendering::source_name(float_type), "float");
    EXPECT_EQ(source::TypeRendering::source_name(wide_character_type), "wchar_t");
    EXPECT_EQ(source::TypeRendering::source_spelling(float_type.id, resolve), "float");
    EXPECT_EQ(source::TypeRendering::source_spelling(wide_character_type.id, resolve), "wchar_t");
    EXPECT_EQ(source::TypeRendering::source_name(unicode_character_type), "char32_t");
    EXPECT_EQ(source::TypeRendering::source_spelling(unicode_character_type.id, resolve), "char32_t");

    // Native analysis can classify compiler built-ins as typedef nodes, but their spelling still denotes a C++ keyword.
    float_type.kind = core::DataTypeKind::typedef_type;
    EXPECT_EQ(source::TypeRendering::source_name(float_type), "float");
}

/// Keeps arrays of pointers to intrinsic types typed even when GZF labels the pointee descriptor as unknown.
TEST(SourceMaterializationTypeRendering, KeepsArrayOfPointersToIntrinsicUnknownTypeTyped) {
    core::DataTypeDescriptor wide_character;
    wide_character.id = "ghidra.type.wchar";
    wide_character.name = "wchar_t_";
    wide_character.source_name = "wchar_t";
    wide_character.kind = core::DataTypeKind::unknown;
    wide_character.size = 2U;

    core::DataTypeDescriptor wide_character_pointer;
    wide_character_pointer.id = "ghidra.type.wchar.pointer";
    wide_character_pointer.name = "wchar_t_pointer";
    wide_character_pointer.kind = core::DataTypeKind::pointer;
    wide_character_pointer.size = 8U;
    wide_character_pointer.element_type = wide_character.id;

    core::DataTypeDescriptor pointer_array;
    pointer_array.id = "ghidra.type.wchar.pointer.array";
    pointer_array.name = "wchar_t_pointer_array";
    pointer_array.kind = core::DataTypeKind::array;
    pointer_array.size = 48U;
    pointer_array.element_type = wide_character_pointer.id;
    pointer_array.element_count = 6U;

    core::DataTypeDescriptor structure;
    structure.id = "ghidra.type.locale.data";
    structure.name = "locale_data";
    structure.kind = core::DataTypeKind::structure;
    structure.size = 48U;
    structure.alignment = 8U;
    structure.fields = {core::DataTypeField{.id = "field.locale_name",
                                            .name = "locale_name",
                                            .type_id = pointer_array.id,
                                            .offset = 0U,
                                            .length = 48U,
                                            .ordinal = 0U}};

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {wide_character.id, wide_character}, {wide_character_pointer.id, wide_character_pointer},
        {pointer_array.id, pointer_array}, {structure.id, structure}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {wide_character.id}),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const std::array declarations{wide_character, wide_character_pointer, pointer_array, structure};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/locale_data.h", context);
    EXPECT_NE(header.find("wchar_t *locale_name[6];"), std::string::npos) << header;
    EXPECT_EQ(header.find("std::uint8_t locale_name[48];"), std::string::npos) << header;
}

/// Verifies a migrated GZF callback retains its real function type, scalar ABI widths, and valid generated aliases.
TEST(SourceMaterializationTypeRendering, RendersGzfCallbackPointersAndWidthExplicitAbiTypes) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    core::DataTypeDescriptor int4;
    int4.id = "ghidra.type.int";
    int4.name = "int";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.source_archive = "ghidra.gzf";
    types.emplace(int4.id, int4);

    core::DataTypeDescriptor uint8;
    uint8.id = "ghidra.type.ulonglong";
    uint8.name = "ulonglong";
    uint8.kind = core::DataTypeKind::unsigned_integer;
    uint8.size = 8U;
    uint8.source_archive = "ghidra.gzf";
    types.emplace(uint8.id, uint8);

    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;
    void_type.source_archive = "ghidra.gzf";
    types.emplace(void_type.id, void_type);

    core::DataTypeDescriptor void_pointer;
    void_pointer.id = "ghidra.type.void-pointer";
    void_pointer.name = "void_pointer";
    void_pointer.kind = core::DataTypeKind::pointer;
    void_pointer.element_type = void_type.id;
    void_pointer.source_archive = "ghidra.gzf";
    types.emplace(void_pointer.id, void_pointer);

    core::DataTypeDescriptor ulong64;
    ulong64.id = "ghidra.type.ulong64";
    ulong64.name = "ulong64";
    ulong64.kind = core::DataTypeKind::typedef_type;
    ulong64.element_type = uint8.id;
    ulong64.source_archive = "ghidra.gzf";
    types.emplace(ulong64.id, ulong64);

    core::DataTypeDescriptor callback;
    callback.id = "ghidra.type.callback";
    callback.name = "_func___cdecl_int_void_ptr_void_ptr";
    callback.kind = core::DataTypeKind::function_definition;
    callback.source_archive = "ghidra.gzf";
    callback.function_signature = core::DataTypeFunctionSignature{
        int4.id,   {{"left", "left", void_pointer.id, 0U, {}, {}}, {"right", "right", void_pointer.id, 1U, {}, {}}},
        "__cdecl", false,
        false,     false,
        false,     {}};
    types.emplace(callback.id, callback);

    core::DataTypeDescriptor callback_alias;
    callback_alias.id = "ghidra.type.callback-alias";
    callback_alias.name = "CallbackAlias";
    callback_alias.kind = core::DataTypeKind::typedef_type;
    callback_alias.element_type = callback.id;
    callback_alias.source_archive = "ghidra.gzf";
    types.emplace(callback_alias.id, callback_alias);

    core::DataTypeDescriptor callback_pointer;
    callback_pointer.id = "ghidra.type.callback-pointer";
    callback_pointer.name = "callback_pointer";
    callback_pointer.kind = core::DataTypeKind::pointer;
    callback_pointer.element_type = callback.id;
    callback_pointer.source_archive = "ghidra.gzf";
    types.emplace(callback_pointer.id, callback_pointer);

    core::DataTypeDescriptor callback_pointer_alias;
    callback_pointer_alias.id = "ghidra.type.callback-pointer-alias";
    callback_pointer_alias.name = "CallbackPointerAlias";
    callback_pointer_alias.kind = core::DataTypeKind::typedef_type;
    callback_pointer_alias.element_type = callback_pointer.id;
    callback_pointer_alias.source_archive = "ghidra.gzf";
    types.emplace(callback_pointer_alias.id, callback_pointer_alias);

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const auto spelling = [&resolve](std::string_view id) {
        return source::TypeRendering::source_spelling(id, resolve);
    };
    const auto declaration = [&resolve](std::string_view id, std::string name) {
        return source::TypeRendering::source_declaration(id, std::move(name), resolve);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_spelling = spelling,
        .source_type_declaration = declaration,
    };

    EXPECT_EQ(spelling(int4.id), "int4");
    EXPECT_EQ(spelling(ulong64.id), "uint8");
    EXPECT_EQ(declaration(callback.id, "callback"), "int4 (__cdecl callback)(void_t *, void_t *)");
    EXPECT_EQ(spelling(callback_pointer.id), "::_func___cdecl_int_void_ptr_void_ptr*");
    EXPECT_EQ(declaration(callback_pointer.id, "param_4"), "int4 (__cdecl *param_4)(void_t *, void_t *)");

    core::FunctionSnapshot qsort;
    qsort.name = "qsort";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{void_type.id};
    signature.calling_convention = {"__cdecl", "windows"};
    signature.parameters = {
        {"param_1", core::DataTypeId{void_pointer.id}, {}, 0U, false},
        {"param_2", core::DataTypeId{ulong64.id}, {}, 1U, false},
        {"param_3", core::DataTypeId{ulong64.id}, {}, 2U, false},
        {"param_4", core::DataTypeId{callback_pointer.id}, {}, 3U, false},
    };
    qsort.signature = signature;
    const auto qsort_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        qsort, "void_t __cdecl qsort(void) { }", qsort.signature, context);
    EXPECT_EQ(qsort_declaration, "void_t __cdecl qsort(void_t* param_1, uint8 param_2, uint8 param_3, "
                                 "::_func___cdecl_int_void_ptr_void_ptr* param_4)");

    core::FunctionSnapshot callback_factory;
    callback_factory.name = "get_callback";
    core::FunctionSignature callback_factory_signature;
    callback_factory_signature.return_type = core::DataTypeId{callback_pointer.id};
    callback_factory_signature.calling_convention = {"__thiscall", "windows"};
    callback_factory_signature.this_call = true;
    const auto callback_factory_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        callback_factory, "::_func___cdecl_int_void_ptr_void_ptr* __thiscall get_callback(void) { }",
        callback_factory_signature, context);
    EXPECT_EQ(callback_factory_declaration,
              "::_func___cdecl_int_void_ptr_void_ptr* __thiscall get_callback(void_t* this_)");

    core::FunctionSnapshot recovered_method;
    recovered_method.name = "get_raw_ptd";
    core::FunctionSignature method_signature;
    method_signature.return_type = core::DataTypeId{void_type.id};
    method_signature.calling_convention = {"__thiscall", "windows"};
    method_signature.this_call = true;
    const auto method_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        recovered_method, "void_t __thiscall get_raw_ptd(void) { }", method_signature, context);
    EXPECT_EQ(method_declaration, "void_t __thiscall get_raw_ptd(void_t* this_)");

    auto convention_only_signature = method_signature;
    convention_only_signature.this_call = false;
    const auto convention_only_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        recovered_method, "void_t __thiscall get_raw_ptd(void) { }", convention_only_signature, context);
    EXPECT_EQ(convention_only_declaration, "void_t __thiscall get_raw_ptd(void_t* this_)");

    core::FunctionSnapshot recovered_abort;
    recovered_abort.name = "abort";
    core::FunctionSignature abort_signature;
    abort_signature.return_type = core::DataTypeId{void_type.id};
    abort_signature.calling_convention = {"__cdecl", "windows"};
    abort_signature.no_return = true;
    recovered_abort.signature = abort_signature;
    const auto abort_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        recovered_abort, "extern [[noreturn]] void_t __cdecl abort(void) { }", recovered_abort.signature, context);
    EXPECT_EQ(abort_declaration, "extern \"C\" [[noreturn]] void_t __cdecl abort(void)");
    const auto abort_definition = source::GeneratedSourceTextBuilder::render_function_definition(
        recovered_abort, "extern [[noreturn]] void_t __cdecl abort(void) { }", recovered_abort.signature, context);
    EXPECT_TRUE(abort_definition.starts_with("extern \"C\" [[noreturn]] void_t __cdecl abort(void) {"))
        << abort_definition;

    core::FunctionSnapshot get_callback;
    get_callback.name = "get_callback";
    core::FunctionSignature callback_return_signature;
    callback_return_signature.return_type = core::DataTypeId{callback_pointer.id};
    callback_return_signature.calling_convention = {"__cdecl", "windows"};
    callback_return_signature.parameters = {
        {"param_1", core::DataTypeId{ulong64.id}, {}, 0U, false},
    };
    get_callback.signature = callback_return_signature;
    const auto callback_return_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        get_callback, "int4 get_callback(void) { }", get_callback.signature, context);
    EXPECT_EQ(callback_return_declaration, "::_func___cdecl_int_void_ptr_void_ptr* __cdecl get_callback(uint8 param_1)");

    const std::array type_rows{int4, uint8, void_type, callback, callback_alias, callback_pointer_alias};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(type_rows, "types/ghidra.h", context);
    const auto type_marker_end = header.find("// </recode-type>");
    const auto declaration_guard_end = header.find("#endif // RECODE_TYPE_DECL_");
    ASSERT_NE(type_marker_end, std::string::npos) << header;
    ASSERT_NE(declaration_guard_end, std::string::npos) << header;
    EXPECT_LT(type_marker_end, declaration_guard_end) << header;
    EXPECT_NE(header.find("// </recode-type>\n\n#endif // RECODE_TYPE_DECL_"), std::string::npos) << header;
    EXPECT_NE(header.find("using int4 = ::std::int32_t;"), std::string::npos) << header;
    EXPECT_NE(header.find("using uint8 = ::std::uint64_t;"), std::string::npos) << header;
    EXPECT_NE(header.find("using " + source::TypeRendering::source_name(callback) +
                          " = int4 __cdecl (void_t *, void_t *)"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("using CallbackAlias = ::" + source::TypeRendering::source_name(callback) + ";"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("using CallbackPointerAlias = ::" + source::TypeRendering::source_name(callback) + "*;"),
              std::string::npos)
        << header;
    EXPECT_EQ(header.find("using float ="), std::string::npos) << header;
    EXPECT_EQ(header.find("namespace _func"), std::string::npos) << header;
    EXPECT_EQ(header.find("namespace !_anon_funcs_"), std::string::npos) << header;
}

/// Uses the recovered aggregate-pointer result as the omitted receiver for constructor-like thiscall signatures.
TEST(SourceMaterializationTypeRendering, TypesImplicitConstructorReceiverFromAggregatePointerReturn) {
    const core::DataTypeDescriptor locale_update{
        .id = "ghidra.type.locale-update",
        .name = "LocaleUpdate",
        .kind = core::DataTypeKind::structure,
        .size = 16U,
        .source_archive = "ghidra.gzf",
    };
    const core::DataTypeDescriptor locale_update_pointer{
        .id = "ghidra.type.locale-update-pointer",
        .name = "LocaleUpdate_pointer",
        .kind = core::DataTypeKind::pointer,
        .element_type = locale_update.id,
        .source_archive = "ghidra.gzf",
    };
    const core::DataTypeDescriptor int4{
        .id = "type.int4",
        .name = "int4",
        .kind = core::DataTypeKind::signed_integer,
        .size = 4U,
        .source_archive = "ghidra.gzf",
    };
    const std::unordered_map<std::string, core::DataTypeDescriptor> types{
        {locale_update.id, locale_update}, {locale_update_pointer.id, locale_update_pointer}, {int4.id, int4}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(std::string{id});
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const auto spelling = [&resolve](std::string_view id) {
        return source::TypeRendering::source_spelling(id, resolve);
    };
    const auto declaration = [&resolve](std::string_view id, std::string name) {
        return source::TypeRendering::source_declaration(id, std::move(name), resolve);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_spelling = spelling,
        .source_type_declaration = declaration,
    };

    core::FunctionSnapshot constructor;
    constructor.name = "LocaleUpdate";
    constructor.namespace_name = "LocaleUpdate";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{locale_update_pointer.id};
    signature.calling_convention = {"__thiscall", "windows"};
    signature.parameters = {{"param_1", core::DataTypeId{int4.id}, {}, 0U, false}};
    const auto constructor_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        constructor, "LocaleUpdate* __thiscall LocaleUpdate(int4 param_1) { }", signature, context);
    EXPECT_EQ(constructor_declaration,
              "::LocaleUpdate* __thiscall LocaleUpdate(::LocaleUpdate* this_, int4 param_1)");

    constructor.name = "update";
    const auto ordinary_method_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        constructor, "LocaleUpdate* __thiscall update(int4 param_1) { }", signature, context);
    EXPECT_EQ(ordinary_method_declaration,
              "::LocaleUpdate* __thiscall update(void_t* this_, int4 param_1)");
}

/// Retains Windows' nominal `unsigned long` spelling so imported CRT pointer signatures match the platform ABI.
TEST(SourceMaterializationTypeRendering, PreservesGzfUnsignedLongAsNativeUnsignedLong) {
    const core::DataTypeDescriptor ulong_type{.id = "ghidra.type.ulong",
                                               .name = "ulong",
                                               .kind = core::DataTypeKind::unsigned_integer,
                                               .size = 4U,
                                               .source_archive = "ghidra.gzf"};
    const core::DataTypeDescriptor ulong_pointer{.id = "ghidra.type.ulong-pointer",
                                                  .name = "ulong_pointer",
                                                  .kind = core::DataTypeKind::pointer,
                                                  .element_type = ulong_type.id,
                                                  .source_archive = "ghidra.gzf"};
    const auto resolve = [&ulong_type, &ulong_pointer](std::string_view id)
        -> std::optional<core::DataTypeDescriptor> {
        if (id == ulong_type.id)
            return ulong_type;
        if (id == ulong_pointer.id)
            return ulong_pointer;
        return std::nullopt;
    };

    EXPECT_EQ(source::TypeRendering::source_name(ulong_type), "unsigned long");
    EXPECT_EQ(source::TypeRendering::source_spelling(ulong_pointer.id, resolve), "unsigned long*");

    const source::GeneratedSourceTextContext context{};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        std::span{&ulong_type, 1U}, "types/ghidra/_global/part_000.h", context);
    EXPECT_EQ(header.find("using unsigned long ="), std::string::npos) << header;
    EXPECT_EQ(header.find("using long ="), std::string::npos) << header;
}

/// Verifies non-GZF callable aliases retain editable, named parameter declarations.
TEST(SourceMaterializationTypeRendering, RendersNamedParametersInNonGzfFunctionAliases) {
    core::DataTypeDescriptor integer;
    integer.id = "type.int32";
    integer.name = "int32_t";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;

    core::DataTypeDescriptor callback;
    callback.id = "type.callback";
    callback.name = "Callback";
    callback.kind = core::DataTypeKind::function_definition;
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = integer.id,
        .parameters = {core::DataTypeParameter{
            .id = "parameter.callback.value", .name = "value", .type_id = integer.id, .ordinal = 0U}},
        .calling_convention = "__cdecl",
    };

    const std::array types{integer, callback};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            },
    };

    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(types, "types/callback.h", context);
    EXPECT_NE(header.find("using Callback = int32_t(*) (int32_t value);"), std::string::npos) << header;
}

/// Verifies PDB namespaces render as valid C++ scopes and the generated function header includes its type declarations.
TEST(SourceMaterializationTypeRendering, RendersNamespacedPdbTypesAndIncludesTheirHeader) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    core::DataTypeDescriptor integer;
    integer.id = "type.int4";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;
    integer.signed_value = true;
    types.emplace(integer.id, integer);

    core::DataTypeDescriptor ped;
    ped.id = "type.pdb.named.engine-ped";
    ped.name = "Ped";
    ped.namespace_name = "engine";
    ped.kind = core::DataTypeKind::structure;
    ped.size = 32U;
    ped.alignment = 1U;
    ped.fields.push_back(core::DataTypeField{.id = ped.id + ".field.health",
                                             .name = "health",
                                             .type_id = integer.id,
                                             .offset = 24U,
                                             .length = 4U,
                                             .ordinal = 0U});
    types.emplace(ped.id, ped);

    core::DataTypeDescriptor ped_pointer;
    ped_pointer.id = "type.pdb.pointer.engine-ped";
    ped_pointer.name = "PedPointer";
    ped_pointer.kind = core::DataTypeKind::pointer;
    ped_pointer.size = 8U;
    ped_pointer.alignment = 8U;
    ped_pointer.element_type = ped.id;
    types.emplace(ped_pointer.id, ped_pointer);

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.pdb.engine-ped", "types/pdb/engine/Ped_engine-ped.h", {ped.id}, 0U),
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {integer.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };

    const std::array declarations{ped, ped_pointer};
    const auto type_header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/pdb/engine/Ped_engine-ped.h", context);
    EXPECT_NE(type_header.find("namespace engine {"), std::string::npos) << type_header;
    const auto ped_source_name = source::TypeRendering::source_name(ped);
    EXPECT_NE(type_header.find("struct alignas(1) " + ped_source_name + " {"), std::string::npos) << type_header;
    EXPECT_NE(type_header.find("int4 health;"), std::string::npos) << type_header;
    EXPECT_EQ(type_header.find("// <recode-type id=\"" + ped_pointer.id + "\">"), std::string::npos)
        << type_header;
    EXPECT_EQ(type_header.find("union {"), std::string::npos) << type_header;

    core::FunctionSnapshot function;
    function.name = "snapshot_damage";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{integer.id};
    signature.calling_convention = {"__cdecl", "windows"};
    signature.parameters.push_back(
        core::FunctionParameter{.name = "param_1", .type = core::DataTypeId{ped_pointer.id}, .ordinal = 0U});
    function.signature = signature;
    const std::string body{"int4 snapshot_damage(engine::" + ped_source_name +
                           "* param_1) { "
                           "return param_1->health; }"};
    const auto function_header =
        source::GeneratedSourceTextBuilder::render_function_header(function, body, function.signature, context);
    EXPECT_NE(function_header.find("#include \"types/pdb/engine/Ped_engine-ped.h\""), std::string::npos)
        << function_header;
    EXPECT_NE(function_header.find("engine::" + ped_source_name + "* param_1"), std::string::npos) << function_header;

    core::FunctionSnapshot imported_function;
    imported_function.name = "WriteFile";
    imported_function.namespace_name = "KERNEL32.DLL";
    imported_function.external = true;
    core::FunctionSignature imported_signature;
    imported_signature.return_type = core::DataTypeId{integer.id};
    imported_signature.calling_convention = {"__stdcall", "windows"};
    imported_signature.parameters.push_back(
        core::FunctionParameter{.name = "hFile", .type = core::DataTypeId{integer.id}, .ordinal = 0U});
    imported_function.signature = imported_signature;
    const auto imported_header = source::GeneratedSourceTextBuilder::render_function_header(
        imported_function, "int4 WriteFile(void) { return 0; }", imported_function.signature, context);
    EXPECT_EQ(imported_header.find("#include <stdexcept>"), std::string::npos) << imported_header;
    EXPECT_NE(imported_header.find("__declspec(dllimport) int4 __stdcall WriteFile(int4 hFile"), std::string::npos)
        << imported_header;
    EXPECT_EQ(imported_header.find("inline "), std::string::npos) << imported_header;
    EXPECT_EQ(imported_header.find("imported_api"), std::string::npos) << imported_header;
    EXPECT_EQ(imported_header.find("No implementation for imported API"), std::string::npos) << imported_header;
    EXPECT_EQ(imported_header.find("using KERNEL32_DLL::WriteFile;"), std::string::npos) << imported_header;

    core::FunctionSnapshot invalid_name_function;
    invalid_name_function.name = "$fun";
    invalid_name_function.namespace_name = "engine";
    core::FunctionSignature invalid_name_signature;
    invalid_name_signature.return_type = core::DataTypeId{integer.id};
    invalid_name_function.signature = invalid_name_signature;
    const auto invalid_name_header = source::GeneratedSourceTextBuilder::render_function_header(
        invalid_name_function, "int4 $fun(void) { return 0; }", invalid_name_function.signature, context);
    EXPECT_NE(invalid_name_header.find("namespace engine {"), std::string::npos) << invalid_name_header;
    EXPECT_NE(invalid_name_header.find("int4 fun(void);"), std::string::npos) << invalid_name_header;
    EXPECT_EQ(invalid_name_header.find("namespace recode_function_namespace_"), std::string::npos)
        << invalid_name_header;
    EXPECT_EQ(invalid_name_header.find("recode_encoded_"), std::string::npos) << invalid_name_header;
    EXPECT_EQ(invalid_name_header.find("int4 engine::$fun"), std::string::npos) << invalid_name_header;

    core::FunctionSnapshot scoped_function;
    scoped_function.name = "vfunction2";
    scoped_function.namespace_name = "std::error_category";
    const std::string wrapped_source{
        "namespace std {\nnamespace error_category {\n// <recode-function id=\"FUN_140001000\">\n"
        "undefined8 __thiscall vfunction2(void)\n{ return 0; }\n// </recode-function>\n}\n}\n"};
    const auto scoped_header = source::GeneratedSourceTextBuilder::render_function_header(
        scoped_function, wrapped_source, std::nullopt, context);
    EXPECT_NE(scoped_header.find(
                  "namespace std_ {\nnamespace error_category {\nundefined8 __thiscall vfunction2(void);"),
              std::string::npos)
        << scoped_header;
    EXPECT_EQ(scoped_header.find("namespace std;"), std::string::npos) << scoped_header;
}

/// Verifies a native qualified declaration supplies the read-only header prototype when no signature was analyzed.
TEST(SourceMaterializationTypeRendering, PreservesNativeQualifiedPrototypeWithoutAnalyzedSignature) {
    core::FunctionSnapshot function;
    function.name = "GetRangeOfTrysToCheck";
    function.namespace_name = "__FrameHandler3";
    const auto render_namespace = [](std::string_view name_space) {
        return name_space == "__FrameHandler3" ? std::string{"FrameHandler3_ns"}
                                                : source::TypeRendering::source_namespace_name(name_space);
    };
    const source::GeneratedSourceTextContext context{.source_namespace_name = render_namespace};
    const std::string unmarked_source{
        "#include \"functions/FUN_140006550/FUN_140006550.h\"\n"
        "namespace FrameHandler3_ns\n"
        "{\n"
        "std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator * __cdecl\n"
        "__FrameHandler3::GetRangeOfTrysToCheck\n"
        "  (std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator *rethidden,\n"
        "   __FrameHandler3::TryBlockMap* param_1,int param_2,\n"
        "   _xDISPATCHER_CONTEXT* param_3,_s_FuncInfo* param_4,int param_5)\n"
        "{ return rethidden; }\n"
        "}\n"};

    const auto header = source::GeneratedSourceTextBuilder::render_function_header(
        function, unmarked_source, std::nullopt, context);

    EXPECT_NE(header.find("std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator"),
              std::string::npos)
        << header;
    const auto function_name = header.find("GetRangeOfTrysToCheck");
    ASSERT_NE(function_name, std::string::npos) << header;
    EXPECT_NE(header.find('(', function_name), std::string::npos) << header;
    EXPECT_NE(header.find("param_1"), std::string::npos) << header;
    EXPECT_EQ(header.find("void GetRangeOfTrysToCheck();"), std::string::npos) << header;
    EXPECT_NE(header.find("namespace FrameHandler3_ns"), std::string::npos) << header;
    EXPECT_EQ(header.find("__FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos) << header;
    EXPECT_EQ(header.find("FrameHandler3_ns::GetRangeOfTrysToCheck"), std::string::npos) << header;
    EXPECT_NE(header.find("__cdecl GetRangeOfTrysToCheck"), std::string::npos) << header;

    const source::GeneratedSourceTextContext unchanged_namespace_context{
        .source_namespace_name = [](std::string_view name_space) { return std::string{name_space}; },
    };
    const auto unchanged_namespace_header = source::GeneratedSourceTextBuilder::render_function_header(
        function, unmarked_source, std::nullopt, unchanged_namespace_context);
    EXPECT_NE(unchanged_namespace_header.find("namespace __FrameHandler3"), std::string::npos)
        << unchanged_namespace_header;
    EXPECT_EQ(unchanged_namespace_header.find("__FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos)
        << unchanged_namespace_header;
    EXPECT_NE(unchanged_namespace_header.find("__cdecl GetRangeOfTrysToCheck"), std::string::npos)
        << unchanged_namespace_header;

    const auto definition = source::GeneratedSourceTextBuilder::render_function_definition(
        function, unmarked_source, std::nullopt, context);
    ASSERT_FALSE(definition.empty());
    EXPECT_EQ(definition.find("__FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos) << definition;
    EXPECT_EQ(definition.find("FrameHandler3_ns::GetRangeOfTrysToCheck"), std::string::npos)
        << definition;
    const auto original_namespace_close = unmarked_source.rfind('}');
    ASSERT_NE(original_namespace_close, std::string::npos) << unmarked_source;
    const auto original_function_close = unmarked_source.rfind('}', original_namespace_close - 1U);
    ASSERT_NE(original_function_close, std::string::npos) << unmarked_source;
    const auto original_function_open = unmarked_source.rfind('{', original_function_close);
    ASSERT_NE(original_function_open, std::string::npos) << unmarked_source;
    const auto rendered_namespace_close = definition.rfind('}');
    ASSERT_NE(rendered_namespace_close, std::string::npos) << definition;
    const auto rendered_function_close = definition.rfind('}', rendered_namespace_close - 1U);
    ASSERT_NE(rendered_function_close, std::string::npos) << definition;
    const auto rendered_function_open = definition.rfind('{', rendered_function_close);
    ASSERT_NE(rendered_function_open, std::string::npos) << definition;
    EXPECT_EQ(definition.substr(rendered_function_open, rendered_function_close - rendered_function_open + 1U),
              unmarked_source.substr(original_function_open, original_function_close - original_function_open + 1U));

    const std::string marked_source{
        "#include \"functions/FUN_140006550/FUN_140006550.h\"\n"
        "// <recode-function id=\"FUN_140006550\">\n"
        "namespace FrameHandler3_ns\n"
        "{\n"
        "std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator * __cdecl\n"
        "__FrameHandler3::GetRangeOfTrysToCheck\n"
        "  (std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator *rethidden,\n"
        "   __FrameHandler3::TryBlockMap* param_1,int param_2,\n"
        "   _xDISPATCHER_CONTEXT* param_3,_s_FuncInfo* param_4,int param_5)\n"
        "{ return rethidden; }\n"
        "}\n"};
    const auto marked_header = source::GeneratedSourceTextBuilder::render_function_header(
        function, marked_source, std::nullopt, context);
    EXPECT_NE(marked_header.find("param_1"), std::string::npos) << marked_header;
    EXPECT_EQ(marked_header.find("void GetRangeOfTrysToCheck();"), std::string::npos) << marked_header;
    EXPECT_EQ(marked_header.find("__FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos) << marked_header;

    const std::string materialized_source{
        "// Generated by ReCode C++23 source projection.\n"
        "#include \"functions/FUN_140006550/FUN_140006550.h\"\n"
        "namespace FrameHandler3_ns {\n"
        "// <recode-function id=\"FUN_140006550\">\n"
        "std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator * __cdecl\n"
        "__FrameHandler3::GetRangeOfTrysToCheck\n"
        "          (std::pair___FrameHandler3_TryBlockMap_iterator___FrameHandler3_TryBlockMap_iterator\n"
        "           *rethidden,__FrameHandler3::TryBlockMap* param_1,int param_2,\n"
        "          _xDISPATCHER_CONTEXT* param_3,_s_FuncInfo* param_4,int param_5)\n"
        "{ return rethidden; }\n"
        "} // namespace FrameHandler3_ns\n"};
    const auto materialized_body_start =
        source::GeneratedSourceTextBuilder::function_body_start(materialized_source);
    ASSERT_EQ(materialized_source.substr(materialized_body_start, 9U), "std::pair") << materialized_source;
    const auto materialized_declaration = source::GeneratedSourceTextBuilder::render_function_declaration(
        function, materialized_source, std::nullopt, context);
    ASSERT_FALSE(materialized_declaration.empty()) << materialized_source.substr(materialized_body_start);
    const auto materialized_header = source::GeneratedSourceTextBuilder::render_function_header(
        function, materialized_source, std::nullopt, context);
    EXPECT_NE(materialized_header.find("std::pair___FrameHandler3_TryBlockMap_iterator"), std::string::npos)
        << materialized_header;
    EXPECT_NE(materialized_header.find("__cdecl GetRangeOfTrysToCheck"), std::string::npos)
        << materialized_header;
    EXPECT_EQ(materialized_header.find("void GetRangeOfTrysToCheck();"), std::string::npos)
        << materialized_header;
    EXPECT_EQ(materialized_header.find("__FrameHandler3::GetRangeOfTrysToCheck"), std::string::npos)
        << materialized_header;
}

/// Checks that an unmarked standalone translation unit can regenerate its exact native prototype. Storage
/// initializers precede the definition, so mistaking either initializer for the body produces a false void stub.
TEST(SourceMaterializationTypeRendering, RecoversPrototypeAfterGeneratedStorageInitializers) {
    const core::FunctionSnapshot function{.name = "decode_bytes", .namespace_name = "sample"};
    const source::GeneratedSourceTextContext context{};
    const std::string definition{
        "#include \"types/builtins.h\"\n"
        "inline ::std::uintptr_t DAT_401000{};\n"
        "inline unsigned char* DAT_401008{}; // ReCode verified native pointer fallback\n"
        "inline constexpr unsigned char DAT_401010[]{0x12, 0xef}; // ReCode verified native byte storage\n"
        "\nnamespace sample {\n"
        "/* WARNING: native type inference was partial */\n"
        "uint4 __fastcall decode_bytes(uint4 index,\n"
        "                             uint4 limit)\n"
        "{ return index < limit ? DAT_401010[index] : 0; }\n"
        "} // namespace sample\n"};

    const auto header = source::GeneratedSourceTextBuilder::render_function_header(
        function, definition, std::nullopt, context);
    EXPECT_NE(header.find("uint4 __fastcall decode_bytes(uint4 index,"), std::string::npos) << header;
    EXPECT_NE(header.find("uint4 limit);"), std::string::npos) << header;
    EXPECT_EQ(header.find("void decode_bytes();"), std::string::npos) << header;
    EXPECT_EQ(header.find("DAT_401010"), std::string::npos) << header;
}

TEST(SourceMaterializationTypeRendering, KeepsHiddenReturnPrototypeConsistentWithGeneratedBodyName) {
    core::FunctionSnapshot function;
    function.name = "build_result";
    const source::GeneratedSourceTextContext context{};
    const std::string source_text{
        "result_type* __cdecl build_result(result_type* rethidden, input_type* param_1)\n"
        "{\n"
        "  __return_storage_ptr__->value = param_1->value;\n"
        "  return __return_storage_ptr__;\n"
        "}\n"};

    const auto header = source::GeneratedSourceTextBuilder::render_function_header(
        function, source_text, std::nullopt, context, true);
    const auto definition = source::GeneratedSourceTextBuilder::render_function_definition(
        function, source_text, std::nullopt, context, true);

    EXPECT_NE(header.find("build_result(result_type* __return_storage_ptr__, input_type* param_1);"),
              std::string::npos)
        << header;
    EXPECT_NE(definition.find("build_result(result_type* __return_storage_ptr__, input_type* param_1)"),
              std::string::npos)
        << definition;
    EXPECT_NE(definition.find("__return_storage_ptr__->value"), std::string::npos) << definition;
    EXPECT_NE(definition.find("return __return_storage_ptr__;"), std::string::npos) << definition;
}

/// Verifies member-like recovered functions are declared inside their collision-free emitted namespace.
TEST(SourceMaterializationTypeRendering, DeclaresMemberLikeFunctionsInsideTheirEmittedNamespace) {
    core::DataTypeDescriptor integer;
    integer.id = "type.int4";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;

    core::DataTypeDescriptor calculator;
    calculator.id = "type.calculator";
    calculator.name = "Calculator_";
    calculator.namespace_name = "demangle_fixture";
    calculator.kind = core::DataTypeKind::structure;
    calculator.size = 1U;
    calculator.alignment = 1U;

    core::DataTypeDescriptor calculator_pointer;
    calculator_pointer.id = "type.calculator.pointer";
    calculator_pointer.name = "CalculatorPointer";
    calculator_pointer.kind = core::DataTypeKind::pointer;
    calculator_pointer.size = 8U;
    calculator_pointer.alignment = 8U;
    calculator_pointer.element_type = calculator.id;

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {integer.id, integer}, {calculator.id, calculator}, {calculator_pointer.id, calculator_pointer}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const auto render_namespace = [](std::string_view name_space) {
        return source::TypeRendering::source_namespace_name(name_space);
    };
    const source::GeneratedSourceTextContext context{
        .source_namespace_name = render_namespace,
        .find_type = resolve,
        .source_type_spelling = [&resolve, &render_namespace](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve, render_namespace);
        },
        .source_type_declaration = [&resolve, &render_namespace](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve, render_namespace);
        },
    };

    core::FunctionSnapshot function;
    function.name = "demangle_fixture::Calculator::add";
    function.namespace_name = "demangle_fixture::Calculator";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{integer.id};
    signature.this_call = true;
    signature.calling_convention = {"__thiscall", "windows"};
    signature.parameters.push_back(core::FunctionParameter{
        .name = "this_", .type = core::DataTypeId{calculator_pointer.id}, .ordinal = 0U});
    signature.parameters.push_back(
        core::FunctionParameter{.name = "value", .type = core::DataTypeId{integer.id}, .ordinal = 1U});
    function.signature = signature;
    const std::string body{
        "int4 __thiscall demangle_fixture::Calculator::add(demangle_fixture::Calculator_* this_, int4 value) "
        "{ return value; }"};

    const auto header = source::GeneratedSourceTextBuilder::render_function_header(function, body, signature, context);
    EXPECT_NE(header.find("namespace demangle_fixture {\nnamespace Calculator {"), std::string::npos) << header;
    EXPECT_NE(header.find("int4 __thiscall add(::demangle_fixture::Calculator_* this_, int4 value);"),
              std::string::npos)
        << header;
    EXPECT_EQ(header.find("Calculator_1::add"), std::string::npos) << header;
}

/// Verifies standard-library types remain globally qualified inside recovered `ClassDataTypes::std` namespaces.
TEST(SourceMaterializationTypeRendering, QualifiesStandardTypesInsideRecoveredStdNamespace) {
    core::DataTypeDescriptor integer;
    integer.id = "type.int4";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;

    core::DataTypeDescriptor structure;
    structure.id = "type.std-recovered-layout";
    structure.name = "RecoveredLayout";
    structure.namespace_name = "ClassDataTypes::std";
    structure.kind = core::DataTypeKind::structure;
    structure.size = 8U;
    structure.alignment = 4U;
    structure.fields.push_back(core::DataTypeField{
        .id = "field.value", .name = "value", .type_id = integer.id, .offset = 0U, .length = 4U, .ordinal = 0U});

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{integer.id, integer},
                                                                             {structure.id, structure}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::TypeRendering::SourceNamespaceNameRenderer render_namespace = [](std::string_view name_space) {
        return source::TypeRendering::source_namespace_name(name_space);
    };
    const source::GeneratedSourceTextContext context{
        .source_namespace_name = render_namespace,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve, &render_namespace](std::string_view id) {
                return source::TypeRendering::source_spelling(id, resolve, render_namespace);
            },
        .source_type_declaration =
            [&resolve, &render_namespace](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve, render_namespace);
            },
    };
    const std::array declarations{structure};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/classdatatypes/types_000.h", context);
    const auto recovered_scope = render_namespace("ClassDataTypes");
    EXPECT_NE(header.find("namespace " + recovered_scope), std::string::npos) << header;
    EXPECT_NE(header.find("namespace std"), std::string::npos) << header;
    EXPECT_NE(header.find("::std::uint8_t recode_padding_0[4];"), std::string::npos) << header;

    const std::string templated_namespace{
        "ClassDataTypes::std::_Func_impl<std::_Callable_fun<void (__cdecl *)(void*), 0>>"};
    const auto expected_templated_namespace =
        recovered_scope + "::std::" + render_namespace("_Func_impl<std::_Callable_fun<void (__cdecl *)(void*), 0>>");
    EXPECT_EQ(render_namespace(templated_namespace), expected_templated_namespace);
}

/// Verifies function headers resolve one generic source-file owner without copying the project-wide file catalog.
TEST(SourceMaterializationTypeRendering, FunctionHeaderResolvesGenericSourceFilesOnDemand) {
    core::DataTypeDescriptor integer;
    integer.id = "type.int4";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;
    integer.signed_value = true;

    core::DataTypeDescriptor entity;
    entity.id = "type.entity";
    entity.name = "Entity";
    entity.kind = core::DataTypeKind::structure;
    entity.size = 8U;
    entity.alignment = 8U;

    core::DataTypeDescriptor entity_pointer;
    entity_pointer.id = "type.entity.pointer";
    entity_pointer.name = "EntityPointer";
    entity_pointer.kind = core::DataTypeKind::pointer;
    entity_pointer.size = 8U;
    entity_pointer.alignment = 8U;
    entity_pointer.element_type = entity.id;

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {integer.id, integer}, {entity.id, entity}, {entity_pointer.id, entity_pointer}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> primitive_files{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {integer.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = primitive_files,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
        .find_type_source_path = [&entity](std::string_view id) -> std::optional<std::string> {
            if (id == entity.id)
                return "types/ghidra/Entity.h";
            return std::nullopt;
        },
    };

    core::FunctionSnapshot function;
    function.name = "read_entity";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{integer.id};
    signature.calling_convention = {"__cdecl", "windows"};
    signature.parameters.push_back(
        core::FunctionParameter{.name = "entity", .type = core::DataTypeId{entity_pointer.id}, .ordinal = 0U});
    function.signature = signature;
    const std::string body{"int4 read_entity(Entity* entity) { return 1; }"};
    const auto entity_source_name = source::TypeRendering::source_name(entity);

    const auto header =
        source::GeneratedSourceTextBuilder::render_function_header(function, body, function.signature, context);
    EXPECT_NE(header.find("#include \"types/ghidra/Entity.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("#include \"types/builtins.h\""), std::string::npos) << header;
    EXPECT_NE(header.find(entity_source_name + "* entity"), std::string::npos) << header;
}

/// Verifies native pointer spellings include matching type declarations without a stable signature type ID.
TEST(SourceMaterializationTypeRendering, FunctionHeaderResolvesUnknownPointerTypeBySourceName) {
    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;

    const auto resolve = [&void_type](std::string_view id) -> const core::DataTypeDescriptor* {
        return id == void_type.id ? std::addressof(void_type) : nullptr;
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
        .find_type_source_path_by_source_name = [](std::string_view name) -> std::optional<std::string> {
            if (name == "_EXCEPTION_POINTERS")
                return "types/ghidra/_root/composite_data_types.h";
            return std::nullopt;
        },
    };

    core::FunctionSnapshot function;
    function.name = "filt0";
    function.namespace_name = "`__FrameHandler3::CxxCallCatchBlock'::__l1";

    const auto header = source::GeneratedSourceTextBuilder::render_function_header(
        function,
        "\nvoid `__FrameHandler3::CxxCallCatchBlock'::__l1::filt0(_EXCEPTION_POINTERS* param_1,int8 param_2)\n"
        "{\n"
        "  return;\n"
        "}\n",
        std::nullopt, context);
    EXPECT_NE(header.find("#include \"types/ghidra/_root/composite_data_types.h\""), std::string::npos)
        << header;
}

/// Verifies global declarations resolve their owning type header through the prebuilt identity-to-path index.
TEST(SourceMaterializationTypeRendering, GlobalHeaderUsesIndexedGenericFilePaths) {
    core::DataTypeDescriptor integer;
    integer.id = "type.int4";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;
    integer.signed_value = true;

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{integer.id, integer}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {integer.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };
    std::map<std::string, source::GeneratedGlobalSymbol> symbols;
    symbols.emplace("symbol.global-value", source::GeneratedGlobalSymbol{"symbol.global-value", "global_value",
                                                                         integer.id, "ram", 0x1000U, 4U});

    const auto header = source::GeneratedSourceTextBuilder::render_global_file(symbols, context);
    EXPECT_NE(header.find("#include \"types/builtins.h\""), std::string::npos) << header;
    const auto emitted_name = source::TypeRendering::source_global_identifier("global_value", "symbol.global-value");
    EXPECT_NE(header.find("inline int4 " + emitted_name + "{};"), std::string::npos) << header;
}

/// Verifies one back edge is cut per type cycle without duplicating a component into every header.
TEST(SourceMaterializationTypeRendering, BreaksCrossHeaderTypeCyclesWithoutBundling) {
    core::DataTypeDescriptor first;
    first.id = "type.cycle.first";
    first.name = "First";
    first.kind = core::DataTypeKind::structure;
    first.size = 8U;
    first.alignment = 8U;
    first.fields = {core::DataTypeField{
        .id = "field.first.second", .name = "second", .type_id = "type.cycle.second", .offset = 0U, .length = 8U}};

    core::DataTypeDescriptor second;
    second.id = "type.cycle.second";
    second.name = "Second";
    second.kind = core::DataTypeKind::structure;
    second.size = 8U;
    second.alignment = 8U;
    second.fields = {core::DataTypeField{
        .id = "field.second.first", .name = "first", .type_id = first.id, .offset = 0U, .length = 8U}};

    const std::vector<core::DataTypeDescriptor> types{first, second};
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.first", "types/first.h", {first.id}, 0U),
        type_source_file("source-file.second", "types/second.h", {second.id}, 0U),
    };
    const auto dependency_plan =
        source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, types);
    ASSERT_TRUE(dependency_plan.omitted_dependencies.contains("types/first.h"));
    EXPECT_TRUE(dependency_plan.omitted_dependencies.at("types/first.h").contains("types/second.h"));
    EXPECT_FALSE(dependency_plan.omitted_dependencies.contains("types/second.h"));

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = dependency_plan.omitted_dependencies,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };

    const std::vector<core::DataTypeDescriptor> first_type{first};
    const std::vector<core::DataTypeDescriptor> second_type{second};
    const auto first_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(first_type, "types/first.h", context);
    const auto second_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(second_type, "types/second.h", context);
    const auto first_name = source::TypeRendering::source_name(first);
    const auto second_name = source::TypeRendering::source_name(second);
    EXPECT_EQ(first_header.find("#include \"types/second.h\""), std::string::npos) << first_header;
    EXPECT_NE(first_header.find("::re::unknown_bytes<1U> second[8]"), std::string::npos) << first_header;
    EXPECT_NE(first_header.find(first_name + " {"), std::string::npos) << first_header;
    EXPECT_EQ(first_header.find("// <recode-type id=\"type.cycle.second\">"), std::string::npos) << first_header;
    EXPECT_NE(second_header.find("#include \"types/first.h\""), std::string::npos) << second_header;
    EXPECT_NE(second_header.find(first_name + " first;"), std::string::npos) << second_header;
    EXPECT_NE(second_header.find(second_name + " {"), std::string::npos) << second_header;
    EXPECT_EQ(second_header.find("// <recode-type id=\"type.cycle.first\">"), std::string::npos) << second_header;
}

/// Keeps a by-value aggregate complete when its header cycle is entered through the reverse include order.
TEST(SourceMaterializationTypeRendering, InlinesByValueTypesFromTheSameCyclicHeaderComponent) {
    core::DataTypeDescriptor uint4;
    uint4.id = "type.cycle.component.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;

    core::DataTypeDescriptor record;
    record.id = "type.cycle.component.record";
    record.name = "Record";
    record.kind = core::DataTypeKind::structure;
    record.size = 4U;
    record.alignment = 4U;
    record.fields = {core::DataTypeField{.id = "field.cycle.component.record.value",
                                         .name = "value",
                                         .type_id = uint4.id,
                                         .offset = 0U,
                                         .length = 4U}};

    core::DataTypeDescriptor owner;
    owner.id = "type.cycle.component.owner";
    owner.name = "Owner";
    owner.kind = core::DataTypeKind::structure;
    owner.size = 4U;
    owner.alignment = 4U;
    owner.fields = {core::DataTypeField{.id = "field.cycle.component.owner.record",
                                        .name = "record",
                                        .type_id = record.id,
                                        .offset = 0U,
                                        .length = 4U}};

    const std::vector<core::DataTypeDescriptor> types{uint4, record, owner};
    constexpr std::string_view record_path{"types/a_record.h"};
    constexpr std::string_view owner_path{"types/z_owner.h"};
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.record", std::string{record_path}, {record.id}, 0U),
        type_source_file("source-file.owner", std::string{owner_path}, {uint4.id, owner.id}, 0U),
    };
    const auto dependency_plan =
        source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, types);
    ASSERT_TRUE(dependency_plan.omitted_dependencies.contains(std::string{record_path}));
    EXPECT_TRUE(dependency_plan.omitted_dependencies.at(std::string{record_path}).contains(std::string{owner_path}));
    ASSERT_TRUE(dependency_plan.cyclic_header_component_by_path.contains(std::string{record_path}));
    ASSERT_TRUE(dependency_plan.cyclic_header_component_by_path.contains(std::string{owner_path}));
    EXPECT_EQ(dependency_plan.cyclic_header_component_by_path.at(std::string{record_path}),
              dependency_plan.cyclic_header_component_by_path.at(std::string{owner_path}));

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = dependency_plan.omitted_dependencies,
        .cyclic_header_component_by_path = &dependency_plan.cyclic_header_component_by_path,
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        std::span<const core::DataTypeDescriptor>{&owner, 1U}, owner_path, context);
    EXPECT_NE(header.find("#include \"types/a_record.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("// <recode-type id=\"type.cycle.component.record\">"), std::string::npos) << header;
    EXPECT_NE(header.find("Record record;"), std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes"), std::string::npos) << header;
}

/// Keeps a recovered fixed array typed when a cyclic header edge hides its complete element aggregate.
TEST(SourceMaterializationTypeRendering, InlinesOmittedByValueAggregateDependencies) {
    core::DataTypeDescriptor uint8;
    uint8.id = "type.uint8";
    uint8.name = "uint8";
    uint8.kind = core::DataTypeKind::unsigned_integer;
    uint8.size = 1U;
    uint8.alignment = 1U;

    core::DataTypeDescriptor int8;
    int8.id = "type.int8";
    int8.name = "int8";
    int8.kind = core::DataTypeKind::signed_integer;
    int8.size = 1U;
    int8.alignment = 1U;

    core::DataTypeDescriptor m128a;
    m128a.id = "ghidra.type.m128a";
    m128a.name = "_M128A";
    m128a.kind = core::DataTypeKind::structure;
    m128a.size = 16U;
    m128a.alignment = 8U;
    m128a.fields = {
        core::DataTypeField{.id = "field.m128a.low", .name = "Low", .type_id = uint8.id, .offset = 0U, .length = 8U},
        core::DataTypeField{.id = "field.m128a.high", .name = "High", .type_id = int8.id, .offset = 8U, .length = 8U},
    };

    core::DataTypeDescriptor header_array;
    header_array.id = "ghidra.type.array.m128a.2";
    header_array.kind = core::DataTypeKind::array;
    header_array.element_type = m128a.id;
    header_array.element_count = 2U;
    header_array.size = 32U;

    core::DataTypeDescriptor legacy_array = header_array;
    legacy_array.id = "ghidra.type.array.m128a.8";
    legacy_array.element_count = 8U;
    legacy_array.size = 128U;

    core::DataTypeDescriptor context;
    context.id = "ghidra.type.context";
    context.name = "_CONTEXT_u_256_s_1";
    context.namespace_name = "_CONTEXT";
    context.kind = core::DataTypeKind::structure;
    context.size = 160U;
    context.alignment = 8U;
    context.fields = {
        core::DataTypeField{.id = "field.context.header", .name = "Header", .type_id = header_array.id,
                            .offset = 0U, .length = 32U},
        core::DataTypeField{.id = "field.context.legacy", .name = "Legacy", .type_id = legacy_array.id,
                            .offset = 32U, .length = 128U},
    };

    const std::vector<core::DataTypeDescriptor> types{uint8, int8, m128a, header_array, legacy_array, context};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    constexpr std::string_view element_path{"types/ghidra/_global/part_000.h"};
    constexpr std::string_view context_path{"types/ghidra/_CONTEXT/_CONTEXT.h"};
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.m128a", std::string{element_path}, {m128a.id}),
        type_source_file("source-file.context", std::string{context_path}, {context.id}),
    };
    const source::GeneratedSourceTextContext render_context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = {{std::string{context_path}, {std::string{element_path}}}},
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const std::array declarations{context};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, context_path, render_context);
    EXPECT_NE(header.find("struct alignas(8) _M128A {"), std::string::npos) << header;
    EXPECT_NE(header.find("_M128A Header[2];"), std::string::npos) << header;
    EXPECT_NE(header.find("_M128A Legacy[8];"), std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes"), std::string::npos) << header;
    EXPECT_EQ(header.find("Header[32]"), std::string::npos) << header;
    EXPECT_EQ(header.find("Legacy[128]"), std::string::npos) << header;
}

TEST(SourceMaterializationTypeRendering, PreservesEmbeddedLayoutWhenBreakingAliasCycle) {
    core::DataTypeDescriptor owner;
    owner.id = "type.owner";
    owner.name = "Owner";
    owner.kind = core::DataTypeKind::structure;
    core::DataTypeDescriptor embedded;
    embedded.id = "type.embedded";
    embedded.name = "Embedded";
    embedded.kind = core::DataTypeKind::structure;
    owner.fields = {{.name = "embedded", .type_id = embedded.id, .length = 8U}};
    core::DataTypeDescriptor back_reference;
    back_reference.id = "type.owner-alias";
    back_reference.name = "OwnerAlias";
    back_reference.kind = core::DataTypeKind::typedef_type;
    back_reference.element_type = owner.id;

    const std::vector<core::DataTypeDescriptor> types{owner, embedded, back_reference};
    const std::vector<core::GeneratedSourceFile> files{
        type_source_file("owner", "types/a.h", {owner.id}, 0U),
        type_source_file("embedded", "types/z.h", {embedded.id, back_reference.id}, 0U),
    };
    const auto plan = source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(files, types);
    EXPECT_TRUE(plan.omitted_dependencies.empty());
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = files,
        .find_type = resolve,
        .source_type_spelling = [&](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
    };
    const auto alias_header = source::GeneratedSourceTextBuilder::render_type_declarations(
        std::span<const core::DataTypeDescriptor>{types}.subspan(1U), "types/z.h", context);
    EXPECT_NE(alias_header.find("struct Owner;"), std::string::npos) << alias_header;
    EXPECT_NE(alias_header.find("using OwnerAlias = ::Owner;"), std::string::npos) << alias_header;
    EXPECT_EQ(alias_header.find("#include \"types/a.h\""), std::string::npos) << alias_header;
}

/// Verifies an omitted imported pointer typedef is expanded to its forward-declarable aggregate target in fields.
TEST(SourceMaterializationTypeRendering, ExpandsOmittedPointerTypedefInAggregateField) {
    core::DataTypeDescriptor record;
    record.id = "ghidra.type.record";
    record.name = "RecoveredRecord";
    record.kind = core::DataTypeKind::structure;
    record.size = 8U;
    record.alignment = 8U;

    core::DataTypeDescriptor record_pointer;
    record_pointer.id = "ghidra.type.record-pointer";
    record_pointer.name = "record_pointer";
    record_pointer.kind = core::DataTypeKind::pointer;
    record_pointer.element_type = record.id;
    record_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor record_alias;
    record_alias.id = "ghidra.type.record-pointer-alias";
    record_alias.name = "PRecoveredRecord";
    record_alias.kind = core::DataTypeKind::typedef_type;
    record_alias.element_type = record_pointer.id;
    record_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor holder;
    holder.id = "ghidra.type.record-holder";
    holder.name = "RecoveredRecordHolder";
    holder.kind = core::DataTypeKind::structure;
    holder.size = 8U;
    holder.alignment = 8U;
    holder.fields = {core::DataTypeField{.id = "ghidra.field.record-holder.record",
                                         .name = "record",
                                         .type_id = record_alias.id,
                                         .offset = 0U,
                                         .length = 8U}};

    const std::vector<core::DataTypeDescriptor> types{record, record_pointer, record_alias, holder};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.record", "types/record.h", {record.id, record_pointer.id, record_alias.id}),
        type_source_file("source-file.holder", "types/holder.h", {holder.id}),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = {{"types/holder.h", {"types/record.h"}}},
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        std::span<const core::DataTypeDescriptor>{&holder, 1U}, "types/holder.h", context);
    EXPECT_NE(header.find("struct RecoveredRecord;"), std::string::npos) << header;
    EXPECT_NE(header.find("RecoveredRecord *record;"), std::string::npos) << header;
    EXPECT_EQ(header.find("std::uint8_t record[8];"), std::string::npos) << header;
}

/// Reproduces the imported CRT stream/IO-buffer header cycle that must remain compilable in standalone TUs.
TEST(SourceMaterializationTypeRendering, BreaksImportedCrtStreamAndIoBufferHeaderCycle) {
    core::DataTypeDescriptor io_buffer;
    io_buffer.id = "ghidra.type.72057594037928185";
    io_buffer.name = "_iobuf";
    io_buffer.kind = core::DataTypeKind::structure;
    io_buffer.size = 8U;
    io_buffer.alignment = 8U;
    io_buffer.fields = {core::DataTypeField{.id = "field.io_buffer.placeholder",
                                            .name = "_Placeholder",
                                            .type_id = "type.uint8",
                                            .offset = 0U,
                                            .length = 8U}};

    core::DataTypeDescriptor stream_union;
    stream_union.id = "ghidra.type.72057594037928510";
    stream_union.name = "__crt_stdio_stream_data_u_0";
    stream_union.kind = core::DataTypeKind::structure;
    stream_union.size = 8U;
    stream_union.alignment = 8U;
    stream_union.fields = {core::DataTypeField{.id = "field.stream.io_buffer",
                                               .name = "_public_file",
                                               .type_id = io_buffer.id,
                                               .offset = 0U,
                                               .length = 8U}};

    core::DataTypeDescriptor composite_owner;
    composite_owner.id = "ghidra.type.72057594037928509";
    composite_owner.name = "__crt_stdio_stream_data_";
    composite_owner.kind = core::DataTypeKind::structure;
    composite_owner.size = 64U;
    composite_owner.alignment = 8U;
    composite_owner.fields = {core::DataTypeField{.id = "field.composite.stream",
                                                  .name = "field_0",
                                                  .type_id = stream_union.id,
                                                  .offset = 0U,
                                                  .length = 8U}};

    const std::vector<core::DataTypeDescriptor> types{io_buffer, stream_union, composite_owner};
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.composite", "types/ghidra/_root/composite_data_types.h",
                         {io_buffer.id, composite_owner.id}, 0U),
        type_source_file("source-file.stream", "types/ghidra/__crt_stdio_stream_data/__crt_stdio_stream_data.h",
                         {stream_union.id}, 0U),
    };
    const auto plan = source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, types);
    ASSERT_TRUE(plan.omitted_dependencies.contains(
        "types/ghidra/__crt_stdio_stream_data/__crt_stdio_stream_data.h"));
    EXPECT_TRUE(plan.omitted_dependencies.at("types/ghidra/__crt_stdio_stream_data/__crt_stdio_stream_data.h")
                    .contains("types/ghidra/_root/composite_data_types.h"));
}

/// Expands a typedef used by a function signature when its owning header edge was removed to break a cycle.
TEST(SourceMaterializationTypeRendering, ExpandsOmittedTypedefInFunctionSignature) {
    core::DataTypeDescriptor uint4;
    uint4.id = "type.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;

    core::DataTypeDescriptor result_alias;
    result_alias.id = "type.cycle.result";
    result_alias.name = "T_RESULT";
    result_alias.kind = core::DataTypeKind::typedef_type;
    result_alias.element_type = uint4.id;
    result_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor callback;
    callback.id = "type.cycle.callback";
    callback.name = "Callback";
    callback.kind = core::DataTypeKind::function_definition;
    callback.source_archive = "ghidra.gzf";
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = result_alias.id, .calling_convention = "cdecl"};

    // This value field gives the typedef header a real dependency back to the function header; the
    // callback's expanded scalar return must not introduce a cycle in the opposite direction.
    core::DataTypeDescriptor aggregate_anchor;
    aggregate_anchor.id = "type.cycle.aggregate-anchor";
    aggregate_anchor.name = "AggregateAnchor";
    aggregate_anchor.kind = core::DataTypeKind::structure;
    aggregate_anchor.size = 1U;
    aggregate_anchor.alignment = 1U;

    core::DataTypeDescriptor holder;
    holder.id = "type.cycle.holder";
    holder.name = "CallbackHolder";
    holder.kind = core::DataTypeKind::structure;
    holder.size = 16U;
    holder.alignment = 8U;
    holder.fields = {core::DataTypeField{.id = "field.cycle.callback",
                                         .name = "callback",
                                         .type_id = callback.id,
                                         .offset = 0U,
                                         .length = 8U},
                     core::DataTypeField{.id = "field.cycle.aggregate-anchor",
                                         .name = "anchor",
                                         .type_id = aggregate_anchor.id,
                                         .offset = 8U,
                                         .length = 1U}};

    const std::vector<core::DataTypeDescriptor> types{uint4, result_alias, callback, aggregate_anchor, holder};
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.builtins", "types/builtins.h", {uint4.id}, 0U),
        type_source_file("source-file.functions", "types/a_functions.h", {callback.id, aggregate_anchor.id}, 0U),
        type_source_file("source-file.typedefs", "types/z_typedefs.h", {result_alias.id, holder.id}, 0U),
    };
    const auto plan = source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, types);
    EXPECT_TRUE(plan.omitted_dependencies.empty());

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const auto paths = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings);
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = paths,
        .omitted_header_dependencies = plan.omitted_dependencies,
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };
    const std::array function_types{callback};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        function_types, "types/a_functions.h", context);
    EXPECT_NE(header.find("using Callback = uint4 __cdecl (void);"), std::string::npos) << header;
    EXPECT_EQ(header.find("T_RESULT(*)"), std::string::npos) << header;
    EXPECT_EQ(header.find("#include \"types/z_typedefs.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("#include \"types/builtins.h\""), std::string::npos) << header;
}

/// Omitted callback-header edges still need declarations for types nested in that callback's signature.
TEST(SourceMaterializationTypeRendering, ForwardDeclaresEnumUsedByNestedFunctionPointerAcrossOmittedHeader) {
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;

    core::DataTypeDescriptor diagnostic;
    diagnostic.id = "type.diagnostic";
    diagnostic.name = "AppPolicyShowDeveloperDiagnostic";
    diagnostic.kind = core::DataTypeKind::enumeration;
    diagnostic.size = 4U;
    diagnostic.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor diagnostic_pointer;
    diagnostic_pointer.id = "type.diagnostic-pointer";
    diagnostic_pointer.kind = core::DataTypeKind::pointer;
    diagnostic_pointer.element_type = diagnostic.id;

    core::DataTypeDescriptor nested_callback;
    nested_callback.id = "type.nested-callback";
    nested_callback.name = "NestedCallback";
    nested_callback.kind = core::DataTypeKind::function_definition;
    nested_callback.source_archive = "ghidra.gzf";
    nested_callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = int4.id,
        .parameters = {{.id = "parameter.diagnostic", .name = "diagnostic", .type_id = diagnostic_pointer.id}},
        .calling_convention = "__cdecl",
    };

    core::DataTypeDescriptor nested_callback_pointer;
    nested_callback_pointer.id = "type.nested-callback-pointer";
    nested_callback_pointer.kind = core::DataTypeKind::pointer;
    nested_callback_pointer.element_type = nested_callback.id;

    core::DataTypeDescriptor owner;
    owner.id = "type.owner-callback";
    owner.name = "OwnerCallback";
    owner.kind = core::DataTypeKind::function_definition;
    owner.source_archive = "ghidra.gzf";
    owner.function_signature = core::DataTypeFunctionSignature{
        .return_type = nested_callback_pointer.id,
        .calling_convention = "__cdecl",
    };

    const std::vector<core::DataTypeDescriptor> all_types{
        int4, diagnostic, diagnostic_pointer, nested_callback, nested_callback_pointer, owner};
    const auto resolve = [&all_types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(all_types, id, &core::DataTypeDescriptor::id);
        return found == all_types.end() ? nullptr : std::addressof(*found);
    };
    const std::unordered_map<std::string, std::string> type_paths{
        {owner.id, "types/owner.h"},
        {nested_callback.id, "types/callback.h"},
        {diagnostic.id, "types/diagnostic.h"},
    };
    const std::array owner_types{owner};
    const source::GeneratedSourceTextContext context{
        .type_source_paths_by_id = type_paths,
        .omitted_header_dependencies = {{"types/owner.h", {"types/callback.h"}}},
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        owner_types, "types/owner.h", context);

    EXPECT_EQ(header.find("#include \"types/callback.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("enum class AppPolicyShowDeveloperDiagnostic : ::std::uint32_t;"), std::string::npos)
        << header;
    EXPECT_NE(header.find("AppPolicyShowDeveloperDiagnostic *"), std::string::npos) << header;
}

/// Verifies an omitted cycle include still leaves simple imported typedef aliases self-contained.
TEST(SourceMaterializationTypeRendering, ExpandsPrimitiveAliasAcrossOmittedTypeHeaderCycle) {
    core::DataTypeDescriptor void_type;
    void_type.id = "type.cycle.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;
    void_type.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor void_pointer;
    void_pointer.id = "type.cycle.void-pointer";
    void_pointer.name = "void_pointer";
    void_pointer.kind = core::DataTypeKind::pointer;
    void_pointer.element_type = void_type.id;

    core::DataTypeDescriptor handle;
    handle.id = "type.cycle.handle";
    handle.name = "HANDLE";
    handle.namespace_name = "winnt_h";
    handle.kind = core::DataTypeKind::typedef_type;
    handle.element_type = void_pointer.id;
    handle.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor hlocal;
    hlocal.id = "type.cycle.hlocal";
    hlocal.name = "HLOCAL";
    hlocal.namespace_name = "WinDef_h";
    hlocal.kind = core::DataTypeKind::typedef_type;
    hlocal.element_type = handle.id;
    hlocal.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor holder;
    holder.id = "type.cycle.holder";
    holder.name = "HandleHolder";
    holder.namespace_name = "winnt_h";
    holder.kind = core::DataTypeKind::structure;
    holder.size = 8U;
    holder.alignment = 8U;
    holder.fields = {core::DataTypeField{
        .id = "field.cycle.holder", .name = "value", .type_id = hlocal.id, .offset = 0U, .length = 8U}};

    const std::vector<core::DataTypeDescriptor> types{void_type, void_pointer, handle, hlocal, holder};
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {void_type.id}, 0U),
        type_source_file("source-file.windef", "types/windef.h", {hlocal.id}, 0U),
        type_source_file("source-file.winnt", "types/winnt.h", {handle.id, holder.id}, 0U),
    };
    const auto dependency_plan =
        source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, types);
    ASSERT_TRUE(dependency_plan.omitted_dependencies.contains("types/windef.h"));
    EXPECT_TRUE(dependency_plan.omitted_dependencies.at("types/windef.h").contains("types/winnt.h"));

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = dependency_plan.omitted_dependencies,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const std::array windef_types{hlocal};
    const std::array winnt_types{handle, holder};
    const auto windef_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(windef_types, "types/windef.h", context);
    const auto winnt_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(winnt_types, "types/winnt.h", context);
    EXPECT_EQ(windef_header.find("#include \"types/winnt.h\""), std::string::npos) << windef_header;
    EXPECT_NE(windef_header.find("using HLOCAL = void_t *;"), std::string::npos) << windef_header;
    EXPECT_NE(windef_header.find("#include \"types/builtins.h\""), std::string::npos) << windef_header;
    EXPECT_NE(winnt_header.find("#include \"types/windef.h\""), std::string::npos) << winnt_header;
}

/// Verifies aliases preserve function-versus-pointer identity when a cycle forces inline signature spelling.
TEST(SourceMaterializationTypeRendering, ExpandsFunctionAliasAcrossOmittedTypeHeaderCycle) {
    core::DataTypeDescriptor int4;
    int4.id = "type.cycle.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor context_type;
    context_type.id = "type.cycle.callback-context";
    context_type.name = "CallbackContext";
    context_type.kind = core::DataTypeKind::typedef_type;
    context_type.element_type = int4.id;
    context_type.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor packet;
    packet.id = "type.cycle.callback-packet";
    packet.name = "Packet";
    packet.kind = core::DataTypeKind::structure;

    core::DataTypeDescriptor callback_function;
    callback_function.id = "type.cycle.callback-function";
    callback_function.name = "_func___cdecl_int4_CallbackContext";
    callback_function.kind = core::DataTypeKind::function_definition;
    callback_function.source_archive = "ghidra.gzf";
    callback_function.function_signature = core::DataTypeFunctionSignature{
        packet.id, {{"parameter.callback.context", "context", context_type.id, 0U, {}, {}}},
        "cdecl", false,
        false,   false,
        false,   {}};

    core::DataTypeDescriptor callback_alias;
    callback_alias.id = "type.cycle.callback-alias";
    callback_alias.name = "EngineCallback";
    callback_alias.kind = core::DataTypeKind::typedef_type;
    callback_alias.element_type = callback_function.id;
    callback_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor callback_pointer;
    callback_pointer.id = "type.cycle.callback-pointer";
    callback_pointer.kind = core::DataTypeKind::pointer;
    callback_pointer.element_type = callback_function.id;
    auto callback_pointer_alias = callback_alias;
    callback_pointer_alias.id = "type.cycle.callback-pointer-alias";
    callback_pointer_alias.name = "EngineCallbackPointer";
    callback_pointer_alias.element_type = callback_pointer.id;

    const std::vector<core::DataTypeDescriptor> types{int4, context_type, packet, callback_function, callback_alias,
                                                       callback_pointer, callback_pointer_alias};
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/primitives.h", {int4.id}, 0U),
        type_source_file("source-file.aliases", "types/aliases.h",
                         {context_type.id, callback_alias.id, callback_pointer_alias.id}, 0U),
        type_source_file("source-file.callbacks", "types/callbacks.h", {callback_function.id}, 0U),
        type_source_file("source-file.packets", "types/packets.h", {packet.id}, 0U),
    };
    const auto dependency_plan =
        source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, types);
    // Callback declarations expand the imported CallbackContext alias, so its header is not a dependency.
    EXPECT_TRUE(dependency_plan.omitted_dependencies.empty());

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = {{"types/aliases.h", {"types/callbacks.h"}}},
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };
    const std::array alias_types{context_type, callback_alias, callback_pointer_alias};
    const std::array callback_types{callback_function};
    const auto aliases_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(alias_types, "types/aliases.h", context);
    const auto callbacks_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(callback_types, "types/callbacks.h", context);
    EXPECT_NE(aliases_header.find("#include \"types/primitives.h\""), std::string::npos) << aliases_header;
    EXPECT_EQ(aliases_header.find("#include \"types/callbacks.h\""), std::string::npos) << aliases_header;
    EXPECT_NE(aliases_header.find("using EngineCallback = ::Packet __cdecl (int4);"), std::string::npos) << aliases_header;
    EXPECT_NE(aliases_header.find("using EngineCallbackPointer = ::Packet (__cdecl *)(int4);"),
              std::string::npos) << aliases_header;
    EXPECT_EQ(callbacks_header.find("#include \"types/aliases.h\""), std::string::npos) << callbacks_header;
    for (const auto& header : {aliases_header, callbacks_header}) {
        EXPECT_NE(header.find("struct Packet;"), std::string::npos) << header;
        EXPECT_EQ(header.find("#include \"types/packets.h\""), std::string::npos) << header;
    }
}

/// Verifies namespaced globals, punctuation-heavy identifiers, incomplete arrays, and function pointers stay valid.
TEST(SourceMaterializationTypeRendering, RendersCompilableNamespacedGlobalsAndFunctionPointers) {
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.alignment = 4U;
    int4.signed_value = true;

    core::DataTypeDescriptor incomplete_array;
    incomplete_array.id = "type.incomplete-array";
    incomplete_array.name = "IncompleteInt4Array";
    incomplete_array.kind = core::DataTypeKind::array;
    incomplete_array.element_type = int4.id;
    incomplete_array.element_count = 0U;

    core::DataTypeDescriptor function_type;
    function_type.id = "type.ghidra.function";
    function_type.name = "_function_type";
    function_type.kind = core::DataTypeKind::function_definition;
    function_type.source_archive = "ghidra.gzf";
    function_type.function_signature =
        core::DataTypeFunctionSignature{int4.id, {}, "cdecl", false, false, false, false, {}};

    core::DataTypeDescriptor function_pointer;
    function_pointer.id = "type.ghidra.function-pointer";
    function_pointer.name = "FunctionPointer";
    function_pointer.kind = core::DataTypeKind::pointer;
    function_pointer.element_type = function_type.id;

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{int4.id, int4},
                                                                             {incomplete_array.id, incomplete_array},
                                                                             {function_type.id, function_type},
                                                                             {function_pointer.id, function_pointer}};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const auto find_path = [&int4, &function_type,
                            &function_pointer](std::string_view id) -> std::optional<std::string> {
        if (id == int4.id)
            return "types/builtins.h";
        if (id == function_type.id || id == function_pointer.id)
            return "types/ghidra/functions.h";
        return std::nullopt;
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {int4.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            },
        .find_type_source_path = find_path,
    };
    std::map<std::string, source::GeneratedGlobalSymbol> symbols;
    symbols.emplace("global.crt", source::GeneratedGlobalSymbol{"global.crt", ".CRT$XIA", incomplete_array.id, "ram",
                                                                0x1000U, 0U, "engine"});
    symbols.emplace("global.hook",
                    source::GeneratedGlobalSymbol{"global.hook", "$hook", function_pointer.id, "ram", 0x2000U, 8U});

    const auto header = source::GeneratedSourceTextBuilder::render_global_file(symbols, context);
    const auto crt_name = source::TypeRendering::source_global_identifier(".CRT$XIA", "global.crt");
    const auto hook_name = source::TypeRendering::source_global_identifier("$hook", "global.hook");
    const auto engine_namespace = header.find("namespace engine {");
    const auto crt_declaration = header.find("inline int4 " + crt_name + "[1]{};");
    EXPECT_NE(engine_namespace, std::string::npos) << header;
    EXPECT_NE(crt_declaration, std::string::npos) << header;
    EXPECT_LT(engine_namespace, crt_declaration) << header;
    EXPECT_NE(header.find("inline int4 (__cdecl *" + hook_name + ")(void){};"), std::string::npos) << header;
    EXPECT_EQ(header.find("extern "), std::string::npos) << header;
}

/// Verifies structure fields use the named function-pointer alias and keep the expanded ABI signature in a comment.
TEST(SourceMaterializationTypeRendering, RendersPrototypeFieldsThroughTheirNamedType) {
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.alignment = 4U;

    core::DataTypeDescriptor callback;
    callback.id = "type.callback";
    callback.name = "Callback";
    callback.kind = core::DataTypeKind::function_definition;
    callback.source_archive = "ghidra.gzf";
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = int4.id,
        .parameters = {core::DataTypeParameter{.id = "parameter.callback.value",
                                                .name = "value",
                                                .type_id = int4.id}},
        .calling_convention = "cdecl"};

    core::DataTypeDescriptor callback_pointer;
    callback_pointer.id = "type.callback-pointer";
    callback_pointer.name = "CallbackPointer";
    callback_pointer.kind = core::DataTypeKind::pointer;
    callback_pointer.element_type = callback.id;
    callback_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor callback_holder;
    callback_holder.id = "type.callback-holder";
    callback_holder.name = "CallbackHolder";
    callback_holder.kind = core::DataTypeKind::structure;
    callback_holder.size = 16U;
    callback_holder.alignment = 8U;
    callback_holder.fields = {core::DataTypeField{.id = "field.callback",
                                                  .name = "callback",
                                                  .type_id = callback.id,
                                                  .offset = 0U,
                                                  .length = 8U,
                                                  .ordinal = 0U,
                                                  .comment = "Recovered callback"},
                              core::DataTypeField{.id = "field.callback-pointer",
                                                  .name = "callback_pointer",
                                                  .type_id = callback_pointer.id,
                                                  .offset = 8U,
                                                  .length = 8U,
                                                  .ordinal = 1U}};

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {int4.id, int4}, {callback.id, callback}, {callback_pointer.id, callback_pointer},
        {callback_holder.id, callback_holder}};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/callbacks.h", "types/callbacks.h",
                         {int4.id, callback.id, callback_holder.id})};
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .target_pointer_size = 8U,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .find_type = find_type,
        .source_type_spelling = [&find_type](std::string_view id) {
            return source::TypeRendering::source_spelling(id, find_type);
        },
        .source_type_declaration = [&find_type](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
        },
    };
    const std::array declarations{int4, callback, callback_holder};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/callbacks.h", context);

    EXPECT_NE(header.find("using Callback = int4 __cdecl (int4);"), std::string::npos) << header;
    EXPECT_NE(header.find("// Prototype: int4 (__cdecl *callback)(int4)"), std::string::npos) << header;
    EXPECT_NE(header.find("// Prototype: int4 (__cdecl *callback_pointer)(int4)"), std::string::npos) << header;
    EXPECT_NE(header.find("int4 (__cdecl *callback)(int4); // offset 0 | Recovered callback"), std::string::npos)
        << header;
    EXPECT_NE(header.find("Callback* callback_pointer; // offset 8 | No comment"), std::string::npos) << header;
    EXPECT_NE(header.find("(__cdecl *callback)(int4);"), std::string::npos) << header;
}

/// Verifies a cross-header function prototype is emitted beside its owner without creating an include edge.
TEST(SourceMaterializationTypeRendering, LocalizesCrossHeaderPrototypeBesideStructureFields) {
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.alignment = 4U;

    core::DataTypeDescriptor callback;
    callback.id = "type.callback-cycle";
    callback.name = "Callback";
    callback.kind = core::DataTypeKind::function_definition;
    callback.source_archive = "ghidra.gzf";
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = int4.id,
        .parameters = {core::DataTypeParameter{.id = "parameter.callback-cycle.value",
                                                .name = "value",
                                                .type_id = int4.id}},
        .calling_convention = "cdecl"};

    core::DataTypeDescriptor callback_pointer;
    callback_pointer.id = "type.callback-cycle-pointer";
    callback_pointer.name = "CallbackPointer";
    callback_pointer.kind = core::DataTypeKind::pointer;
    callback_pointer.element_type = callback.id;
    callback_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor callback_holder;
    callback_holder.id = "type.callback-cycle-holder";
    callback_holder.name = "CallbackCycleHolder";
    callback_holder.kind = core::DataTypeKind::structure;
    callback_holder.size = 8U;
    callback_holder.alignment = 8U;
    callback_holder.fields = {core::DataTypeField{.id = "field.callback-cycle",
                                                  .name = "callback",
                                                  .type_id = callback_pointer.id,
                                                  .offset = 0U,
                                                  .length = 8U,
                                                  .ordinal = 0U}};

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {int4.id, int4}, {callback.id, callback}, {callback_pointer.id, callback_pointer},
        {callback_holder.id, callback_holder}};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/primitives.h", "types/primitives.h", {int4.id}),
        type_source_file("generated-source:types/callbacks.h", "types/callbacks.h", {callback.id}),
        type_source_file("generated-source:types/structures.h", "types/structures.h",
                         {callback_pointer.id, callback_holder.id}),
    };
    const std::array all_types{int4, callback, callback_pointer, callback_holder};
    const auto dependency_plan =
        source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, all_types);
    EXPECT_FALSE(dependency_plan.omitted_dependencies.contains("types/structures.h"));
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .target_pointer_size = 8U,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = dependency_plan.omitted_dependencies,
        .find_type = find_type,
        .source_type_spelling = [&find_type](std::string_view id) {
            return source::TypeRendering::source_spelling(id, find_type);
        },
        .source_type_declaration = [&find_type](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
        },
    };
    const std::array declarations{callback_pointer, callback_holder};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/structures.h", context);

    const auto alias = "using recode_CallbackCycleHolder_prototype_1 = int4 (__cdecl *)(int4 value);";
    const auto alias_position = header.find(alias);
    const auto structure_position = header.find("struct alignas(8) CallbackCycleHolder {");
    EXPECT_EQ(header.find("#include \"types/callbacks.h\""), std::string::npos) << header;
    ASSERT_NE(alias_position, std::string::npos) << header;
    ASSERT_NE(structure_position, std::string::npos) << header;
    EXPECT_LT(alias_position, structure_position) << header;
    EXPECT_NE(header.find("recode_CallbackCycleHolder_prototype_1 callback; // offset 0 | No comment"),
              std::string::npos)
        << header;
    EXPECT_EQ(header.find("std::uint8_t callback[8]"), std::string::npos) << header;
}

/// Verifies vtable callback aliases stay beside their owner even when the shared signature is in the same header.
TEST(SourceMaterializationTypeRendering, LocalizesSameHeaderPrototypeBesideVtableFields) {
    core::DataTypeDescriptor int4;
    int4.id = "type.vtable-int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.alignment = 4U;

    core::DataTypeDescriptor callback;
    callback.id = "type.vtable-callback";
    callback.name = "vfunction1";
    callback.namespace_name = "ClassDataTypes::VehicleTask";
    callback.kind = core::DataTypeKind::function_definition;
    callback.function_signature = core::DataTypeFunctionSignature{
        .return_type = int4.id,
        .parameters = {core::DataTypeParameter{.id = "parameter.vtable-callback.value",
                                                .name = "value",
                                                .type_id = int4.id}},
        .calling_convention = "cdecl"};

    core::DataTypeDescriptor callback_pointer;
    callback_pointer.id = "type.vtable-callback-pointer";
    callback_pointer.name = "vfunction1_pointer";
    callback_pointer.kind = core::DataTypeKind::pointer;
    callback_pointer.element_type = callback.id;

    core::DataTypeDescriptor vtable;
    vtable.id = "type.vehicle-task-vftable";
    vtable.name = "VehicleTask_vftable";
    vtable.namespace_name = callback.namespace_name;
    vtable.kind = core::DataTypeKind::structure;
    vtable.size = 8U;
    vtable.alignment = 8U;
    vtable.fields = {core::DataTypeField{.id = "field.vehicle-task-vfunction1",
                                         .name = "vfunction1",
                                         .type_id = callback_pointer.id,
                                         .offset = 0U,
                                         .length = 8U,
                                         .comment = "virtual function #1"}};

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {int4.id, int4}, {callback.id, callback}, {callback_pointer.id, callback_pointer}, {vtable.id, vtable}};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const auto header_path = "types/vehicle/VehicleTask.h";
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {int4.id}),
        type_source_file("source-file.vehicle-task", header_path, {callback.id, callback_pointer.id, vtable.id}),
    };
    const std::array all_types{int4, callback, callback_pointer, vtable};
    const auto dependency_plan = source::GeneratedSourceTextBuilder::index_cyclic_type_dependencies(bindings, all_types);
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .target_pointer_size = 8U,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .omitted_header_dependencies = dependency_plan.omitted_dependencies,
        .find_type = find_type,
        .source_type_spelling = [&find_type](std::string_view id) {
            return source::TypeRendering::source_spelling(id, find_type);
        },
        .source_type_declaration = [&find_type](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
        },
    };
    const std::array declarations{callback, callback_pointer, vtable};
    const auto header =
        source::GeneratedSourceTextBuilder::render_type_declarations(declarations, header_path, context);

    const auto alias = "using recode_VehicleTask_vftable_prototype_1 = int4(*) (int4 value);";
    const auto alias_position = header.find(alias);
    const auto vtable_position = header.find("struct alignas(8) VehicleTask_vftable {");
    ASSERT_NE(alias_position, std::string::npos) << header;
    ASSERT_NE(vtable_position, std::string::npos) << header;
    EXPECT_LT(alias_position, vtable_position) << header;
    EXPECT_NE(header.find("recode_VehicleTask_vftable_prototype_1 vfunction1;"), std::string::npos) << header;
}

/// Verifies duplicate member names are resolved in the stored descriptor and rendered without materializer suffixes.
TEST(SourceMaterializationTypeRendering, RendersPersistedResolvedMemberNames) {
    core::DataTypeDescriptor integer;
    integer.id = "type.int4";
    integer.name = "int4";
    integer.kind = core::DataTypeKind::signed_integer;
    integer.size = 4U;
    integer.alignment = 4U;

    core::DataTypeDescriptor structure;
    structure.id = "type.duplicate-fields";
    structure.name = "DuplicateFields";
    structure.kind = core::DataTypeKind::structure;
    structure.size = 8U;
    structure.alignment = 4U;
    structure.fields = {
        core::DataTypeField{
            .id = "field.first", .name = "_padding_", .type_id = integer.id, .offset = 0U, .length = 4U, .ordinal = 0U},
        core::DataTypeField{.id = "field.second",
                            .name = "_padding_",
                            .type_id = integer.id,
                            .offset = 4U,
                            .length = 4U,
                            .ordinal = 1U},
    };
    core::resolve_data_type_field_names(structure);
    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{integer.id, integer},
                                                                             {structure.id, structure}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {integer.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };
    const std::array<core::DataTypeDescriptor, 1> declarations{structure};
    const auto header =
        source::GeneratedSourceTextBuilder::render_type_declarations(declarations, "types/ghidra/DuplicateFields.h", context);

    EXPECT_NE(header.find("int4 _padding_;"), std::string::npos) << header;
    EXPECT_EQ(structure.fields[1].name, "_padding__");
    EXPECT_NE(header.find("int4 _padding__;"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_field_"), std::string::npos) << header;
    EXPECT_NE(
        header.find("offsetof(" + source::TypeRendering::source_name(structure) + ", _padding__) == 4"),
        std::string::npos)
        << header;
}

/// Verifies a reliable larger member uses the structure's trailing gap and retains the recovered ABI layout.
TEST(SourceMaterializationTypeRendering, LetsReliableFieldExtentConsumeStructurePadding) {
    core::DataTypeDescriptor uint8;
    uint8.id = "type.uint8";
    uint8.name = "uint8";
    uint8.kind = core::DataTypeKind::unsigned_integer;
    uint8.size = 8U;
    uint8.alignment = 8U;

    core::DataTypeDescriptor vehicle;
    vehicle.id = "type.vehicle-tail-gap";
    vehicle.name = "VehicleTailGap";
    vehicle.kind = core::DataTypeKind::structure;
    vehicle.size = 32U;
    vehicle.alignment = 8U;
    vehicle.fields = {core::DataTypeField{.id = "field.fuel",
                                         .name = "fuel",
                                         .type_id = uint8.id,
                                         .offset = 24U,
                                         .length = 4U,
                                         .ordinal = 0U}};

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{uint8.id, uint8},
                                                                             {vehicle.id, vehicle}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {uint8.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };
    const std::array declarations{uint8, vehicle};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/VehicleTailGap.h", context);

    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("uint8 fuel; // offset 24"), std::string::npos) << header;
    EXPECT_EQ(header.find("trailing layout gap (synthetic)"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(VehicleTailGap) == 32"), std::string::npos) << header;
    EXPECT_NE(header.find("offsetof(VehicleTailGap, fuel) == 24"), std::string::npos) << header;
}

/// Verifies source offsets create synthetic leading and trailing storage without becoming persisted structure fields.
TEST(SourceMaterializationTypeRendering, SynthesizesPaddingForImportedStructureGaps) {
    core::DataTypeDescriptor uint4;
    uint4.id = "type.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;

    core::DataTypeDescriptor player;
    player.id = "type.player-padding-gap";
    player.name = "PlayerPaddingGap";
    player.kind = core::DataTypeKind::structure;
    player.size = 40U;
    player.alignment = 8U;
    player.fields = {core::DataTypeField{.id = "field.selected-weapon",
                                         .name = "selected_weapon",
                                         .type_id = uint4.id,
                                         .offset = 32U,
                                         .length = 4U,
                                         .ordinal = 4U}};

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{uint4.id, uint4},
                                                                             {player.id, player}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {uint4.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .type_source_paths_by_id = source::GeneratedSourceTextBuilder::index_type_source_paths(bindings),
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };
    const std::array<core::DataTypeDescriptor, 1> declarations{player};
    const auto header =
        source::GeneratedSourceTextBuilder::render_type_declarations(declarations, "types/ghidra/engine/engine.h", context);

    EXPECT_NE(header.find("std::uint8_t recode_padding_0[32]; // layout gap (synthetic)"), std::string::npos)
        << header;
    EXPECT_NE(header.find("uint4 selected_weapon; // offset 32"), std::string::npos) << header;
    EXPECT_NE(header.find("std::uint8_t recode_padding_1[4]; // trailing layout gap (synthetic)"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("sizeof(PlayerPaddingGap) == 40"), std::string::npos) << header;
    EXPECT_NE(header.find("offsetof(PlayerPaddingGap, selected_weapon) == 32"), std::string::npos) << header;
    EXPECT_EQ(header.find("uint4 _padding_"), std::string::npos) << header;
}

/// Verifies pointer fields and pointer arrays use their architecture-derived C++ extent without redundant unions.
TEST(SourceMaterializationTypeRendering, InfersPointerAndPointerArrayFieldSizesFromTargetArchitecture) {
    core::DataTypeDescriptor int1;
    int1.id = "type.int1";
    int1.name = "int1";
    int1.kind = core::DataTypeKind::signed_integer;
    int1.size = 1U;
    int1.alignment = 1U;

    core::DataTypeDescriptor pointer;
    pointer.id = "type.pointer.int1";
    pointer.name = "int1_pointer";
    pointer.kind = core::DataTypeKind::pointer;
    pointer.element_type = int1.id;
    // Imported generic pointers can omit their architecture-dependent width.

    core::DataTypeDescriptor pointer_array;
    pointer_array.id = "type.array.pointer.int1.7";
    pointer_array.name = "int1_pointer_array_7";
    pointer_array.kind = core::DataTypeKind::array;
    pointer_array.element_type = pointer.id;
    pointer_array.element_count = 7U;

    core::DataTypeDescriptor structure;
    structure.id = "type.time-data-pointer-fields";
    structure.name = "TimeDataPointerFields";
    structure.kind = core::DataTypeKind::structure;
    structure.size = 64U;
    structure.alignment = 8U;
    structure.fields = {
        core::DataTypeField{
            .id = "field.name", .name = "name", .type_id = pointer.id, .offset = 0U, .length = 8U, .ordinal = 0U},
        core::DataTypeField{.id = "field.day_abbr",
                            .name = "wday_abbr",
                            .type_id = pointer_array.id,
                            .offset = 8U,
                            .length = 56U,
                            .ordinal = 1U},
    };

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {int1.id, int1}, {pointer.id, pointer}, {pointer_array.id, pointer_array}, {structure.id, structure}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {int1.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .target_pointer_size = 8U,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };

    const std::array declarations{structure};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/TimeDataPointerFields.h", context);
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("int1 *name; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("int1 *wday_abbr[7]; // offset 8"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(TimeDataPointerFields) == 64"), std::string::npos) << header;
}

/// Verifies imported wchar_t arrays use their target compiler width when the archived builtin size is inaccurate.
TEST(SourceMaterializationTypeRendering, InfersImportedWcharArraySizesFromTargetCompilerAbi) {
    core::DataTypeDescriptor wchar_type;
    wchar_type.id = "ghidra.type.wchar";
    wchar_type.name = "wchar_t";
    wchar_type.kind = core::DataTypeKind::unknown;
    wchar_type.size = 1U; // The imported GZF descriptor is one byte, while the Windows compiler spelling is two.
    wchar_type.alignment = 1U;
    wchar_type.source_archive = "ghidra.gzf";

    const auto wchar_array = [](std::string id, std::uint32_t count) {
        core::DataTypeDescriptor array;
        array.id = std::move(id);
        array.name = "wchar_t_array";
        array.kind = core::DataTypeKind::array;
        array.element_type = "ghidra.type.wchar";
        array.element_count = count;
        array.source_archive = "ghidra.gzf";
        return array;
    };
    const auto language = wchar_array("ghidra.type.wchar.array.64", 64U);
    const auto country = wchar_array("ghidra.type.wchar.array.64.country", 64U);
    const auto code_page = wchar_array("ghidra.type.wchar.array.16", 16U);
    const auto locale_name = wchar_array("ghidra.type.wchar.array.85", 85U);

    core::DataTypeDescriptor structure;
    structure.id = "ghidra.type.locale-strings";
    structure.name = "LocaleStrings";
    structure.kind = core::DataTypeKind::structure;
    structure.size = 458U;
    structure.alignment = 2U;
    structure.fields = {
        core::DataTypeField{.id = "field.locale.language",
                            .name = "szLanguage",
                            .type_id = language.id,
                            .offset = 0U,
                            .length = 128U,
                            .ordinal = 0U},
        core::DataTypeField{.id = "field.locale.country",
                            .name = "szCountry",
                            .type_id = country.id,
                            .offset = 128U,
                            .length = 128U,
                            .ordinal = 1U},
        core::DataTypeField{.id = "field.locale.code-page",
                            .name = "szCodePage",
                            .type_id = code_page.id,
                            .offset = 256U,
                            .length = 32U,
                            .ordinal = 2U},
        core::DataTypeField{.id = "field.locale.name",
                            .name = "szLocaleName",
                            .type_id = locale_name.id,
                            .offset = 288U,
                            .length = 170U,
                            .ordinal = 3U},
    };

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {wchar_type.id, wchar_type}, {language.id, language},       {country.id, country},
        {code_page.id, code_page},   {locale_name.id, locale_name}, {structure.id, structure}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    source::GeneratedSourceTextContext context{
        .generated_source_files = {type_source_file("generated-source:types/builtins.h", "types/builtins.h", {wchar_type.id}, 0U)},
        .target_pointer_size = 8U,
        .target_wchar_size = 2U,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };

    const std::array declarations{structure};
    const auto header =
        source::GeneratedSourceTextBuilder::render_type_declarations(declarations, "types/ghidra/LocaleStrings.h", context);
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_EQ(header.find("recode_padding_"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szLanguage[64]; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szCountry[64]; // offset 128"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szCodePage[16]; // offset 256"), std::string::npos) << header;
    EXPECT_NE(header.find("wchar_t szLocaleName[85]; // offset 288"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(LocaleStrings) == 458"), std::string::npos) << header;

    context.target_wchar_size = 0U;
    const auto unknown_abi_header =
        source::GeneratedSourceTextBuilder::render_type_declarations(declarations, "types/ghidra/LocaleStrings.h", context);
    EXPECT_NE(unknown_abi_header.find("union {"), std::string::npos) << unknown_abi_header;
}

/// Keeps recovered element types visible for Ghidra's zero-length flexible-array members.
TEST(SourceMaterializationTypeRendering, PreservesTypedFlexibleArrayMembers) {
    core::DataTypeDescriptor int4;
    int4.id = "type.flexible.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.alignment = 4U;
    int4.signed_value = true;

    core::DataTypeDescriptor flexible_array;
    flexible_array.id = "type.flexible.array";
    flexible_array.name = "FlexibleArray";
    flexible_array.kind = core::DataTypeKind::array;
    flexible_array.element_type = int4.id;
    flexible_array.element_count = 0U;
    flexible_array.size = 0U;

    core::DataTypeDescriptor owner;
    owner.id = "type.flexible.owner";
    owner.name = "FlexibleOwner";
    owner.kind = core::DataTypeKind::structure;
    owner.size = 8U;
    owner.alignment = 4U;
    owner.fields = {core::DataTypeField{.id = "field.flexible.values",
                                        .name = "values",
                                        .type_id = flexible_array.id,
                                        .offset = 4U,
                                        .length = 0U}};

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {int4.id, int4}, {flexible_array.id, flexible_array}, {owner.id, owner}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:flexible-array.h", "types/ghidra/FlexibleArray.h",
                         {int4.id, flexible_array.id, owner.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const std::array declarations{int4, flexible_array, owner};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/FlexibleArray.h", context);
    EXPECT_NE(header.find("using recode_flexible_array_pointer_0 = int4 (*);"), std::string::npos) << header;
    EXPECT_NE(header.find("int4 *recode_flexible_array_get_0()"), std::string::npos) << header;
    EXPECT_NE(header.find("__declspec(property(get = recode_flexible_array_get_0)) recode_flexible_array_pointer_0 values;"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("std::uint8_t recode_padding_1[4]; // trailing layout gap (synthetic)"),
              std::string::npos)
        << header;
    EXPECT_EQ(header.find("values[]"), std::string::npos) << header;
    EXPECT_NE(header.find("static_assert(sizeof(FlexibleOwner) == 8"), std::string::npos) << header;
    EXPECT_EQ(header.find("offsetof(FlexibleOwner, values)"), std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes"), std::string::npos) << header;
}

/// Renders pointer-shaped descriptors with non-native widths as fixed-width unsigned storage, independent of name.
TEST(SourceMaterializationTypeRendering, RendersNonNativePointerWidthsAsUnsignedStorage) {
    core::DataTypeDescriptor uint4;
    uint4.id = "type.relative.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;

    core::DataTypeDescriptor target;
    target.id = "type.relative.target";
    target.name = "Target";
    target.namespace_name = "RTTI";
    target.kind = core::DataTypeKind::structure;
    target.size = 8U;
    target.alignment = 4U;

    core::DataTypeDescriptor first_pointer;
    first_pointer.id = "type.relative.pointer1";
    first_pointer.kind = core::DataTypeKind::pointer;
    first_pointer.element_type = target.id;
    first_pointer.size = 4U;
    first_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor first_alias;
    first_alias.id = "type.relative.alias1";
    first_alias.name = "Target_32_relative";
    first_alias.namespace_name = "RTTI";
    first_alias.kind = core::DataTypeKind::typedef_type;
    first_alias.element_type = first_pointer.id;
    first_alias.size = 4U;
    first_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor second_pointer;
    second_pointer.id = "type.relative.pointer2";
    second_pointer.kind = core::DataTypeKind::pointer;
    second_pointer.element_type = first_alias.id;
    second_pointer.size = 4U;
    second_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor second_alias;
    second_alias.id = "type.relative.alias2";
    second_alias.name = "Target_32_relative_32_relative";
    second_alias.namespace_name = "RTTI";
    second_alias.kind = core::DataTypeKind::typedef_type;
    second_alias.element_type = second_pointer.id;
    second_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor owner;
    owner.id = "type.relative.owner";
    owner.name = "Hierarchy";
    owner.kind = core::DataTypeKind::structure;
    owner.size = 16U;
    owner.alignment = 4U;
    owner.fields = {
        core::DataTypeField{.id = "field.relative.signature", .name = "signature", .type_id = uint4.id,
                            .offset = 0U, .length = 4U},
        core::DataTypeField{.id = "field.relative.attributes", .name = "attributes", .type_id = uint4.id,
                            .offset = 4U, .length = 4U},
        core::DataTypeField{.id = "field.relative.count", .name = "count", .type_id = uint4.id,
                            .offset = 8U, .length = 4U},
        core::DataTypeField{.id = "field.relative.array", .name = "pBaseClassArray", .type_id = second_alias.id,
                            .offset = 12U, .length = 4U},
    };

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {uint4.id, uint4}, {target.id, target}, {first_pointer.id, first_pointer}, {first_alias.id, first_alias},
        {second_pointer.id, second_pointer}, {second_alias.id, second_alias}, {owner.id, owner}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    source::GeneratedSourceTextContext context;
    context.target_pointer_size = 8U;
    context.generated_source_files = {
        type_source_file("generated-source:relative-pointers.h", "types/ghidra/Hierarchy.h",
                         {uint4.id, target.id, first_pointer.id, first_alias.id, second_pointer.id, second_alias.id,
                          owner.id})};
    context.find_type = resolve;
    context.source_type_spelling = [&resolve](std::string_view id) {
        return source::TypeRendering::source_spelling(id, resolve, {}, {}, 8U);
    };
    context.source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
        return source::TypeRendering::source_declaration(id, std::move(declarator), resolve, {}, {}, 8U);
    };

    const std::array declarations{uint4, target, first_pointer, first_alias, second_pointer, second_alias, owner};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/Hierarchy.h", context);

    EXPECT_EQ(source::TypeRendering::source_object_size(second_alias.id, resolve, 8U, 2U), 4U);
    EXPECT_NE(header.find("using Target_32_relative = uint4;"), std::string::npos) << header;
    EXPECT_NE(header.find("using Target_32_relative_32_relative = uint4;"), std::string::npos) << header;
    EXPECT_NE(header.find("::RTTI::Target_32_relative_32_relative pBaseClassArray;"),
              std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes"), std::string::npos) << header;
}

/// Chooses storage spellings from descriptor width alone across integer and byte-array widths.
TEST(SourceMaterializationTypeRendering, SelectsNonNativePointerStorageByWidth) {
    constexpr std::array cases{
        std::pair{1U, std::string_view{"uint1"}},
        std::pair{2U, std::string_view{"uint2"}},
        std::pair{3U, std::string_view{"::re::unknown_bytes<3U>"}},
        std::pair{4U, std::string_view{"uint4"}},
        std::pair{16U, std::string_view{"::re::unknown_bytes<16U>"}},
    };

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    for (const auto& [width, expected] : cases) {
        static_cast<void>(expected);
        core::DataTypeDescriptor pointer;
        pointer.id = "type.pointer_width_" + std::to_string(width);
        pointer.kind = core::DataTypeKind::pointer;
        pointer.size = width;
        types.emplace(pointer.id, std::move(pointer));
    }
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };

    for (const auto& [width, expected] : cases) {
        const auto id = "type.pointer_width_" + std::to_string(width);
        EXPECT_EQ(source::TypeRendering::source_spelling(id, resolve, {}, {}, 8U), expected);
        EXPECT_EQ(source::TypeRendering::source_declaration(id, "storage", resolve, {}, {}, 8U),
                  std::string{expected} + " storage");
    }
}

/// Keeps a pointer member typed when its included alias header names an aggregate with an omitted definition header.
TEST(SourceMaterializationTypeRendering, KeepsPointerThroughVisibleTypedefToCycleOmittedAggregate) {
    constexpr std::string_view owner_path{"types/ghidra/_global/part_000.h"};
    constexpr std::string_view alias_path{"types/ghidra/RTTI/RTTI.h"};
    constexpr std::string_view pointee_path{"types/ghidra/_global/part_001.h"};
    constexpr std::string_view inner_pointer_path{"types/ghidra/_global/part_002.h"};

    core::DataTypeDescriptor target;
    target.id = "type.relative.target";
    target.name = "Target";
    target.namespace_name = "RTTI";
    target.kind = core::DataTypeKind::structure;
    target.size = 28U;
    target.alignment = 4U;

    core::DataTypeDescriptor base_alias;
    base_alias.id = "type.relative.base_alias";
    base_alias.name = "BaseClassDescriptor_";
    base_alias.namespace_name = "RTTI";
    base_alias.kind = core::DataTypeKind::typedef_type;
    base_alias.element_type = target.id;
    base_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor inner_pointer;
    inner_pointer.id = "type.relative.pointer1";
    inner_pointer.kind = core::DataTypeKind::pointer;
    inner_pointer.element_type = base_alias.id;
    inner_pointer.size = 4U;
    inner_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor inner_alias;
    inner_alias.id = "type.relative.alias1";
    inner_alias.name = "BaseClassDescriptor_32_relative";
    inner_alias.namespace_name = "RTTI";
    inner_alias.kind = core::DataTypeKind::typedef_type;
    inner_alias.element_type = inner_pointer.id;
    inner_alias.size = 4U;
    inner_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor outer_pointer;
    outer_pointer.id = "type.relative.pointer2";
    outer_pointer.kind = core::DataTypeKind::pointer;
    outer_pointer.element_type = inner_alias.id;
    outer_pointer.size = 4U;
    outer_pointer.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor outer_alias;
    outer_alias.id = "type.relative.alias2";
    outer_alias.name = "BaseClassDescriptor_32_relative_32_relative";
    outer_alias.namespace_name = "RTTI";
    outer_alias.kind = core::DataTypeKind::typedef_type;
    outer_alias.element_type = outer_pointer.id;
    outer_alias.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor uint4;
    uint4.id = "type.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;

    core::DataTypeDescriptor owner;
    owner.id = "type.relative.owner";
    owner.name = "Hierarchy";
    owner.kind = core::DataTypeKind::structure;
    owner.size = 16U;
    owner.alignment = 4U;
    owner.fields = {
        core::DataTypeField{.id = "field.relative.signature", .name = "signature", .type_id = uint4.id,
                            .offset = 0U, .length = 4U},
        core::DataTypeField{.id = "field.relative.attributes", .name = "attributes", .type_id = uint4.id,
                            .offset = 4U, .length = 4U},
        core::DataTypeField{.id = "field.relative.count", .name = "numBaseClasses", .type_id = uint4.id,
                            .offset = 8U, .length = 4U},
        core::DataTypeField{.id = "field.relative.array", .name = "pBaseClassArray", .type_id = outer_alias.id,
                            .offset = 12U, .length = 4U},
    };

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {target.id, target},       {base_alias.id, base_alias},   {inner_pointer.id, inner_pointer},
        {inner_alias.id, inner_alias}, {outer_pointer.id, outer_pointer}, {outer_alias.id, outer_alias},
        {uint4.id, uint4},         {owner.id, owner},
    };
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };

    source::GeneratedSourceTextContext context;
    context.target_pointer_size = 8U;
    context.generated_source_files = {
        type_source_file("generated-source:owner.h", std::string{owner_path}, {outer_pointer.id, owner.id}),
        type_source_file("generated-source:rtti.h", std::string{alias_path},
                         {base_alias.id, inner_alias.id, outer_alias.id}),
        type_source_file("generated-source:pointee.h", std::string{pointee_path}, {target.id}),
        type_source_file("generated-source:pointer.h", std::string{inner_pointer_path}, {inner_pointer.id}),
    };
    context.omitted_header_dependencies.emplace(
        std::string{owner_path}, std::unordered_set<std::string>{std::string{pointee_path}});
    context.find_type = resolve;
    context.source_type_spelling = [&resolve](std::string_view id) {
        return source::TypeRendering::source_spelling(id, resolve, {}, {}, 8U);
    };
    context.source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
        return source::TypeRendering::source_declaration(id, std::move(declarator), resolve, {}, {}, 8U);
    };

    const std::array declarations{outer_pointer, uint4, owner};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(declarations, owner_path, context);

    EXPECT_NE(header.find("#include \"types/ghidra/RTTI/RTTI.h\""), std::string::npos) << header;
    EXPECT_NE(header.find("::RTTI::BaseClassDescriptor_32_relative_32_relative pBaseClassArray;"),
              std::string::npos) << header;
    EXPECT_EQ(header.find("unknown_bytes"), std::string::npos) << header;
}

/// Verifies overlapping archived fields use union storage and unusable by-value types fall back to sized bytes.
TEST(SourceMaterializationTypeRendering, RendersOverlappingAndUnavailableFieldsAsCompilableStorage) {
    core::DataTypeDescriptor byte_type;
    byte_type.id = "type.uint1";
    byte_type.name = "uint1";
    byte_type.kind = core::DataTypeKind::unsigned_integer;
    byte_type.size = 1U;
    byte_type.alignment = 1U;

    core::DataTypeDescriptor integer_type;
    integer_type.id = "type.uint4";
    integer_type.name = "uint4";
    integer_type.kind = core::DataTypeKind::unsigned_integer;
    integer_type.size = 4U;
    integer_type.alignment = 4U;

    core::DataTypeDescriptor void_type;
    void_type.id = "type.void";
    void_type.name = "void_t";
    void_type.kind = core::DataTypeKind::void_type;

    core::DataTypeDescriptor structure;
    structure.id = "type.overlap-and-unknown-fields";
    structure.name = "OverlapAndUnknownFields";
    structure.kind = core::DataTypeKind::structure;
    structure.size = 10U;
    structure.alignment = 1U;
    structure.fields = {
        core::DataTypeField{
            .id = "field.wide", .name = "wide", .type_id = integer_type.id, .offset = 0U, .length = 8U, .ordinal = 0U},
        core::DataTypeField{.id = "field.narrow",
                            .name = "narrow",
                            .type_id = integer_type.id,
                            .offset = 0U,
                            .length = 4U,
                            .ordinal = 1U},
        core::DataTypeField{.id = "field.void",
                            .name = "void_storage",
                            .type_id = void_type.id,
                            .offset = 8U,
                            .length = 1U,
                            .ordinal = 2U},
        core::DataTypeField{.id = "field.unresolved",
                            .name = "unresolved_storage",
                            .type_id = "type.missing",
                            .offset = 9U,
                            .length = 1U,
                            .ordinal = 3U},
    };

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{byte_type.id, byte_type},
                                                                       {integer_type.id, integer_type},
                                                                       {void_type.id, void_type},
                                                                       {structure.id, structure}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {byte_type.id, integer_type.id, void_type.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };

    const std::array declarations{byte_type, integer_type, void_type, structure};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/OverlapAndUnknownFields.h", context);
    EXPECT_NE(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("uint4 wide;"), std::string::npos) << header;
    EXPECT_NE(header.find("uint4 narrow;"), std::string::npos) << header;
    EXPECT_NE(header.find("uint4 wide; // offset 0 | No comment"), std::string::npos) << header;
    EXPECT_NE(header.find("uint4 narrow; // offset 0 | No comment"), std::string::npos) << header;
    EXPECT_NE(header.find("alternative extent (synthetic)"), std::string::npos) << header;
    EXPECT_NE(header.find("::re::unknown_bytes<1U> void_storage[1];"), std::string::npos) << header;
    EXPECT_NE(header.find("::re::unknown_bytes<1U> unresolved_storage[1];"), std::string::npos) << header;
    EXPECT_EQ(header.find("\n    \n#if defined(RECODE_STRICT_MATERIALIZED_EXECUTION)"), std::string::npos) << header;
    EXPECT_EQ(header.find("void void_storage;"), std::string::npos) << header;
    EXPECT_EQ(header.find("using float ="), std::string::npos) << header;
    EXPECT_EQ(source::TypeRendering::source_spelling("type.missing", resolve), "::re::unknown_bytes<1U>");
}

/// Verifies overlap components combine disjoint recovered fields into one struct alternative and size-pad short branches.
TEST(SourceMaterializationTypeRendering, GroupsPartialOverlapsAndSynthesizesAlternativePadding) {
    core::DataTypeDescriptor int2;
    int2.id = "type.int2";
    int2.name = "int2";
    int2.kind = core::DataTypeKind::signed_integer;
    int2.size = 2U;
    int2.alignment = 2U;
    int2.signed_value = true;
    core::DataTypeDescriptor uint2;
    uint2.id = "type.uint2";
    uint2.name = "uint2";
    uint2.kind = core::DataTypeKind::unsigned_integer;
    uint2.size = 2U;
    uint2.alignment = 2U;
    core::DataTypeDescriptor int4 = int2;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.size = 4U;
    int4.alignment = 4U;

    core::DataTypeDescriptor partial;
    partial.id = "type.partial-overlap";
    partial.name = "PartialOverlap";
    partial.kind = core::DataTypeKind::structure;
    partial.size = 20U;
    partial.alignment = 1U;
    partial.fields = {
        {"field.low", "low", int2.id, 16U, 2U, 0U, 0U, 0U, {}},
        {"field.high", "high", uint2.id, 18U, 2U, 0U, 0U, 1U, {}},
        {"field.whole", "whole", int4.id, 16U, 4U, 0U, 0U, 2U, {}},
    };

    core::DataTypeDescriptor short_long;
    short_long.id = "type.short-long-overlap";
    short_long.name = "ShortLongOverlap";
    short_long.kind = core::DataTypeKind::structure;
    short_long.size = 20U;
    short_long.alignment = 1U;
    short_long.fields = {{"field.short", "short_value", int2.id, 16U, 2U, 0U, 0U, 0U, {}},
                         {"field.long", "long_value", int4.id, 16U, 4U, 0U, 0U, 1U, {}}};

    core::DataTypeDescriptor nested;
    nested.id = "type.nested-overlap";
    nested.name = "NestedOverlap";
    nested.kind = core::DataTypeKind::structure;
    nested.size = 20U;
    nested.alignment = 1U;
    nested.fields = {{"field.inner", "inner", short_long.id, 0U, 20U, 0U, 0U, 0U, {}},
                     {"field.outer", "outer", int4.id, 0U, 4U, 0U, 0U, 1U, {}}};

    core::DataTypeDescriptor overlapping_bitfields;
    overlapping_bitfields.id = "type.overlapping-bitfields";
    overlapping_bitfields.name = "OverlappingBitfields";
    overlapping_bitfields.kind = core::DataTypeKind::structure;
    overlapping_bitfields.size = 4U;
    overlapping_bitfields.alignment = 4U;
    overlapping_bitfields.fields = {
        {"field.first-bits", "first_bits", int4.id, 0U, 4U, 0U, 3U, 0U, {}},
        {"field.second-bits", "second_bits", int4.id, 0U, 4U, 2U, 2U, 1U, {}},
    };

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    for (const auto& type : {int2, uint2, int4, partial, short_long, nested, overlapping_bitfields})
        types.emplace(type.id, type);
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };
    const std::array declarations{int2, uint2, int4, partial, short_long, nested, overlapping_bitfields};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/OverlayLayouts.h", context);

    EXPECT_NE(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("int2 low; // offset 16"), std::string::npos) << header;
    EXPECT_NE(header.find("uint2 high; // offset 18"), std::string::npos) << header;
    EXPECT_NE(header.find("int4 whole; // offset 16"), std::string::npos) << header;
    EXPECT_NE(header.find("        int4 long_value; // offset 16"), std::string::npos) << header;
    EXPECT_EQ(header.find("            int4 long_value; // offset 16"), std::string::npos) << header;
    EXPECT_NE(header.find("std::uint8_t recode_padding_") , std::string::npos) << header;
    EXPECT_NE(header.find("[2]; // alternative extent (synthetic)"), std::string::npos) << header;
    EXPECT_NE(header.find("[16]; // alternative extent (synthetic)"), std::string::npos) << header;
    EXPECT_NE(header.find("first_bits : 3;"), std::string::npos) << header;
    EXPECT_NE(header.find("second_bits : 2;"), std::string::npos) << header;
    const auto low_member = header.find("int2 low; // offset 16");
    const auto high_member = header.find("uint2 high; // offset 18");
    const auto whole_member = header.find("int4 whole; // offset 16");
    ASSERT_NE(low_member, std::string::npos) << header;
    ASSERT_NE(high_member, std::string::npos) << header;
    ASSERT_NE(whole_member, std::string::npos) << header;
    EXPECT_LT(low_member, high_member) << header;
    EXPECT_LT(high_member, header.find("};", low_member)) << header;
    EXPECT_LT(header.find("};", low_member), whole_member) << header;
    const auto first_union = header.find("union {");
    ASSERT_NE(first_union, std::string::npos) << header;
    EXPECT_NE(header.find("union {", first_union + 1U), std::string::npos) << header;
    std::size_t union_count{};
    for (auto position = header.find("union {"); position != std::string::npos;
         position = header.find("union {", position + 1U))
        ++union_count;
    EXPECT_EQ(union_count, 2U) << header;
    EXPECT_NE(header.find("ShortLongOverlap inner;"), std::string::npos) << header;
}

/// Root structures whose complete storage is one overlay are emitted as C++ unions, with matching forward declarations.
TEST(SourceMaterializationTypeRendering, EmitsRootUnionOnlyWhenItCoversAllRootStorage) {
    core::DataTypeDescriptor int2;
    int2.id = "type.union-int2";
    int2.name = "int2";
    int2.kind = core::DataTypeKind::signed_integer;
    int2.size = 2U;
    int2.alignment = 2U;
    int2.signed_value = true;
    core::DataTypeDescriptor uint2 = int2;
    uint2.id = "type.union-uint2";
    uint2.name = "uint2";
    uint2.kind = core::DataTypeKind::unsigned_integer;
    uint2.signed_value = false;
    core::DataTypeDescriptor int4 = int2;
    int4.id = "type.union-int4";
    int4.name = "int4";
    int4.size = 4U;
    int4.alignment = 4U;

    core::DataTypeDescriptor byte;
    byte.id = "type.union-byte";
    byte.name = "uint1";
    byte.kind = core::DataTypeKind::unsigned_integer;
    byte.size = 1U;
    byte.alignment = 1U;

    core::DataTypeDescriptor root_overlay;
    root_overlay.id = "type.root-overlay";
    root_overlay.name = "RootOverlay";
    root_overlay.kind = core::DataTypeKind::structure;
    root_overlay.size = 4U;
    root_overlay.alignment = 1U;
    root_overlay.fields = {{"field.low", "low", int2.id, 0U, 2U, 0U, 0U, 0U, {}},
                           {"field.high", "high", uint2.id, 2U, 2U, 0U, 0U, 1U, {}},
                           {"field.whole", "whole", int4.id, 0U, 4U, 0U, 0U, 2U, {}}};

    core::DataTypeDescriptor sibling;
    sibling.id = "type.root-overlay-sibling";
    sibling.name = "RootOverlayWithSibling";
    sibling.kind = core::DataTypeKind::structure;
    sibling.size = 8U;
    sibling.alignment = 1U;
    sibling.fields = {{"field.narrow", "narrow", int2.id, 0U, 2U, 0U, 0U, 0U, {}},
                      {"field.wide", "wide", int4.id, 0U, 4U, 0U, 0U, 1U, {}},
                      {"field.tail", "tail", int4.id, 4U, 4U, 0U, 0U, 2U, {}}};

    core::DataTypeDescriptor bitfield_overlay;
    bitfield_overlay.id = "type.root-bitfield-overlay";
    bitfield_overlay.name = "RootBitfieldOverlay";
    bitfield_overlay.kind = core::DataTypeKind::structure;
    bitfield_overlay.size = 1U;
    bitfield_overlay.alignment = 1U;
    bitfield_overlay.fields = {{"field.flag", "flag", byte.id, 0U, 1U, 0U, 1U, 0U, {}},
                               {"field.value", "value", byte.id, 0U, 1U, 0U, 0U, 1U, {}}};

    core::DataTypeDescriptor leading_padding;
    leading_padding.id = "type.root-overlay-padding";
    leading_padding.name = "RootOverlayWithPadding";
    leading_padding.kind = core::DataTypeKind::structure;
    leading_padding.size = 5U;
    leading_padding.alignment = 1U;
    leading_padding.fields = {{"field.narrow", "narrow", int2.id, 1U, 2U, 0U, 0U, 0U, {}},
                              {"field.wide", "wide", int4.id, 1U, 4U, 0U, 0U, 1U, {}}};

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    for (const auto& type : {int2, uint2, int4, byte, root_overlay, sibling, bitfield_overlay, leading_padding})
        types.emplace(type.id, type);
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) {
            return source::TypeRendering::source_spelling(id, resolve);
        },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };
    const std::array declarations{int2, uint2, int4, byte, root_overlay, sibling, bitfield_overlay, leading_padding};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/RootOverlay.h", context);

    EXPECT_NE(header.find("union RootOverlay;"), std::string::npos) << header;
    EXPECT_NE(header.find("union alignas(1) RootOverlay {"), std::string::npos) << header;
    EXPECT_NE(header.find("int2 low; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("uint2 high; // offset 2"), std::string::npos) << header;
    EXPECT_NE(header.find("int4 whole; // offset 0"), std::string::npos) << header;
    EXPECT_NE(header.find("union RootBitfieldOverlay;"), std::string::npos) << header;
    EXPECT_NE(header.find("union alignas(1) RootBitfieldOverlay {"), std::string::npos) << header;
    EXPECT_NE(header.find("struct RootOverlayWithSibling;"), std::string::npos) << header;
    EXPECT_NE(header.find("struct alignas(1) RootOverlayWithSibling {"), std::string::npos) << header;
    EXPECT_NE(header.find("struct RootOverlayWithPadding;"), std::string::npos) << header;
    EXPECT_NE(header.find("struct alignas(1) RootOverlayWithPadding {"), std::string::npos) << header;
    for (const auto root_name : {"RootOverlay", "RootBitfieldOverlay"}) {
        const auto root_start = header.find(std::string{"union alignas(1) "} + root_name + " {");
        ASSERT_NE(root_start, std::string::npos) << header;
        const auto root_end = header.find("#pragma pack(pop)", root_start);
        ASSERT_NE(root_end, std::string::npos) << header;
        const auto nested_union = header.find("union {", root_start);
        EXPECT_TRUE(nested_union == std::string::npos || nested_union >= root_end) << header;
    }
}

/// Keeps the imported LARGE_INTEGER storage layout while supporting its scalar conversions in recovered C code.
TEST(SourceMaterializationTypeRendering, AddsAbiPreservingScalarConversionsToLargeIntegerUnion) {
    core::DataTypeDescriptor int8;
    int8.id = "type.large-integer-int8";
    int8.name = "int8";
    int8.kind = core::DataTypeKind::signed_integer;
    int8.size = 8U;
    int8.alignment = 8U;

    core::DataTypeDescriptor large_integer;
    large_integer.id = "type.large-integer";
    large_integer.name = "_LARGE_INTEGER";
    large_integer.namespace_name = "winnt_h";
    large_integer.kind = core::DataTypeKind::structure;
    large_integer.size = 8U;
    large_integer.alignment = 8U;
    large_integer.fields = {core::DataTypeField{.id = "field.large-integer.QuadPart",
                                                 .name = "QuadPart",
                                                 .type_id = int8.id,
                                                 .offset = 0U,
                                                 .length = 8U},
                            core::DataTypeField{.id = "field.large-integer.raw",
                                                 .name = "raw",
                                                 .type_id = int8.id,
                                                 .offset = 0U,
                                                 .length = 8U,
                                                 .ordinal = 1U}};
    const std::array types{int8, large_integer};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = std::ranges::find(types, id, &core::DataTypeDescriptor::id);
        return found == types.end() ? nullptr : std::addressof(*found);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = resolve,
        .source_type_spelling = [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration = [&resolve](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
        },
    };

    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        std::span<const core::DataTypeDescriptor>{types}.subspan(1U), "types/ghidra/winnt/winnt.h", context);

    EXPECT_NE(header.find("union alignas(8) _LARGE_INTEGER"), std::string::npos) << header;
    EXPECT_NE(header.find("constexpr _LARGE_INTEGER() noexcept {}"), std::string::npos) << header;
    EXPECT_NE(header.find("constexpr _LARGE_INTEGER(Value value) noexcept : QuadPart(static_cast<decltype(QuadPart)>(value)) {}"),
              std::string::npos)
        << header;
    EXPECT_NE(header.find("constexpr operator decltype(QuadPart)() const noexcept { return QuadPart; }"),
              std::string::npos)
        << header;
}

/// Verifies imported bitfield ranges render as named fields without overlapping ordinary-byte union alternatives.
TEST(SourceMaterializationTypeRendering, RendersGzfBitfieldsWithoutRedundantUnions) {
    core::DataTypeDescriptor base_type;
    base_type.id = "ghidra.type.118";
    base_type.name = "uint";
    base_type.kind = core::DataTypeKind::unsigned_integer;
    base_type.size = 4U;
    base_type.alignment = 4U;
    base_type.source_archive = "ghidra.gzf";

    core::DataTypeDescriptor packet_control_flags;
    packet_control_flags.id = "ghidra.type.72057594037928002";
    packet_control_flags.name = "PacketControlFlags";
    packet_control_flags.kind = core::DataTypeKind::structure;
    packet_control_flags.size = 4U;
    packet_control_flags.alignment = 4U;
    packet_control_flags.source_archive = "ghidra.gzf";
    packet_control_flags.fields = {
        core::DataTypeField{.id = "ghidra.field.enabled",
                            .name = "enabled",
                            .type_id = base_type.id,
                            .offset = 0U,
                            .length = 1U,
                            .bit_offset = 0U,
                            .bit_size = 1U,
                            .ordinal = 0U},
        core::DataTypeField{.id = "ghidra.field.mode",
                            .name = "mode",
                            .type_id = base_type.id,
                            .offset = 0U,
                            .length = 1U,
                            .bit_offset = 1U,
                            .bit_size = 3U,
                            .ordinal = 1U},
        core::DataTypeField{.id = "ghidra.field.retry_count",
                            .name = "retry_count",
                            .type_id = base_type.id,
                            .offset = 0U,
                            .length = 1U,
                            .bit_offset = 4U,
                            .bit_size = 4U,
                            .ordinal = 2U},
        core::DataTypeField{.id = "ghidra.field.payload_class",
                            .name = "payload_class",
                            .type_id = base_type.id,
                            .offset = 1U,
                            .length = 1U,
                            .bit_offset = 0U,
                            .bit_size = 8U,
                            .ordinal = 3U},
    };

    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{
        {base_type.id, base_type}, {packet_control_flags.id, packet_control_flags}};
    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files =
            {
                type_source_file("source-file.ghidra.builtins", "types/ghidra/builtins.h", {base_type.id}, 0U),
                type_source_file("source-file.ghidra.composites", "types/ghidra/composite_data_types.h", {packet_control_flags.id}, 0U),
            },
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };

    const std::array declarations{packet_control_flags};
    const auto header = source::GeneratedSourceTextBuilder::render_type_declarations(
        declarations, "types/ghidra/composite_data_types.h", context);
    EXPECT_EQ(header.find("union {"), std::string::npos) << header;
    EXPECT_NE(header.find("std::uint8_t enabled : 1;"), std::string::npos) << header;
    EXPECT_NE(header.find("std::uint8_t mode : 3;"), std::string::npos) << header;
    EXPECT_NE(header.find("std::uint8_t retry_count : 4;"), std::string::npos) << header;
    EXPECT_NE(header.find("std::uint8_t payload_class : 8;"), std::string::npos) << header;
    EXPECT_NE(header.find("std::uint8_t recode_padding_0[2];"), std::string::npos) << header;
    EXPECT_EQ(header.find("enabled[1]"), std::string::npos) << header;
    EXPECT_NE(header.find("sizeof(PacketControlFlags) == 4"), std::string::npos) << header;
}

/// Verifies string classification does not hide typed storage when no complete literal initializer is available.
TEST(SourceMaterializationTypeRendering, EmitsStringBackedGlobalsWithoutLiteralInitializers) {
    core::DataTypeDescriptor unknown_string_type;
    unknown_string_type.id = "type.terminated-c-string";
    unknown_string_type.name = "TerminatedCString";
    unknown_string_type.kind = core::DataTypeKind::unknown;
    unknown_string_type.size = 1U;

    core::DataTypeDescriptor integer_type;
    integer_type.id = "type.uint4";
    integer_type.name = "uint4";
    integer_type.kind = core::DataTypeKind::unsigned_integer;
    integer_type.size = 4U;

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{unknown_string_type.id, unknown_string_type},
                                                                       {integer_type.id, integer_type}};
    /// Supplies an unresolved string label and an ordinary type so only address metadata controls string filtering.
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            },
        .is_string_data_at_address = [](std::string_view space,
                                        std::uint64_t address) { return space == "ram" && address == 0x2000U; },
    };
    std::map<std::string, source::GeneratedGlobalSymbol> symbols;
    symbols.emplace("global.string-type", source::GeneratedGlobalSymbol{"global.string-type", "s_format_string",
                                                                        unknown_string_type.id, "ram", 0x1000U, 1U});
    symbols.emplace("global.string-value", source::GeneratedGlobalSymbol{"global.string-value", "s_saved_literal",
                                                                         integer_type.id, "ram", 0x2000U, 4U});
    symbols.emplace("global.counter",
                    source::GeneratedGlobalSymbol{"global.counter", "counter", integer_type.id, "ram", 0x3000U, 4U});

    const auto header = source::GeneratedSourceTextBuilder::render_global_file(symbols, context);

    EXPECT_NE(header.find("s_format_string"), std::string::npos) << header;
    EXPECT_NE(header.find("s_saved_literal"), std::string::npos) << header;
    const auto emitted_counter = source::TypeRendering::source_global_identifier("counter", "global.counter");
    EXPECT_NE(header.find("inline uint4 " + emitted_counter + "{};"), std::string::npos) << header;
    EXPECT_TRUE(source::TypeRendering::is_string_type_name("TerminatedCString"));
    EXPECT_TRUE(source::TypeRendering::is_c_string_type_name("TerminatedCString"));
    EXPECT_TRUE(source::TypeRendering::is_string_type_name("unicode"));
    EXPECT_TRUE(source::TypeRendering::is_unicode_string_type_name("Unicode"));
    EXPECT_TRUE(source::TypeRendering::is_unicode_string_type_name("UTF-16 string"));
    EXPECT_FALSE(source::TypeRendering::is_unicode_string_type_name("TerminatedCString"));
    EXPECT_FALSE(source::TypeRendering::is_c_string_type_name("UnicodeString"));
}

TEST(SourceMaterializationTypeRendering, EmitsInitializedExternStringStorageWhenACompleteSnapshotExists) {
    core::DataTypeDescriptor string_type;
    string_type.id = "type.terminated-c-string";
    string_type.name = "TerminatedCString";
    string_type.kind = core::DataTypeKind::unknown;

    std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{string_type.id, string_type}};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const source::GeneratedSourceTextContext context{
        .find_type = find_type,
        .source_type_spelling = [&find_type](std::string_view id) {
            return source::TypeRendering::source_spelling(id, find_type);
        },
        .source_type_declaration = [&find_type](std::string_view id, std::string declarator) {
            return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
        },
    };
    std::map<std::string, source::GeneratedGlobalSymbol> symbols;
    symbols.emplace("global.string", source::GeneratedGlobalSymbol{"global.string", "s__", string_type.id,
                                                                   "ram", 0x1000U, 0U});
    symbols.emplace("global.string_bytes", source::GeneratedGlobalSymbol{"global.string_bytes", "s_bytes",
                                                                           string_type.id, "ram", 0x1001U, 0U});
    const std::map<std::string, std::string> initializers{{"global.string", "\"\\137\""},
                                                          {"global.string_bytes",
                                                           "{static_cast<int1>(65), static_cast<int1>(66)}"}};

    const auto declarations = source::GeneratedSourceTextBuilder::render_global_file(
        symbols, context, {}, {}, {}, nullptr, initializers, {}, true);
    const auto definitions = source::GeneratedSourceTextBuilder::render_global_file(
        symbols, context, {}, {}, {}, nullptr, initializers, {}, false, "globals/default.h", false);

    EXPECT_NE(declarations.find("extern const char s__[sizeof(\"\\137\")];"), std::string::npos) << declarations;
    EXPECT_NE(declarations.find("extern const char s_bytes[2];"), std::string::npos) << declarations;
    EXPECT_EQ(declarations.find("sizeof({"), std::string::npos) << declarations;
    EXPECT_NE(definitions.find("const char s__[] = \"\\137\";"), std::string::npos) << definitions;
    EXPECT_NE(definitions.find("const char s_bytes[] = {static_cast<int1>(65), static_cast<int1>(66)};"),
              std::string::npos) << definitions;
}

/// Verifies a global CRT aggregate can retain nested PDB fields and that its generated type and function headers link.
TEST(SourceMaterializationTypeRendering, EmitsUnderscoredPdbAggregateAndIncludesNestedFieldTypes) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    core::DataTypeDescriptor int4;
    int4.id = "type.int4";
    int4.name = "int4";
    int4.kind = core::DataTypeKind::signed_integer;
    int4.size = 4U;
    int4.alignment = 4U;
    int4.signed_value = true;
    types.emplace(int4.id, int4);

    core::DataTypeDescriptor uint4;
    uint4.id = "type.uint4";
    uint4.name = "uint4";
    uint4.kind = core::DataTypeKind::unsigned_integer;
    uint4.size = 4U;
    uint4.alignment = 4U;
    types.emplace(uint4.id, uint4);

    core::DataTypeDescriptor boolean;
    boolean.id = "type.pdb.bool";
    boolean.name = "bool";
    boolean.kind = core::DataTypeKind::boolean;
    boolean.size = 1U;
    boolean.alignment = 1U;
    types.emplace(boolean.id, boolean);

    core::DataTypeDescriptor errno_cache;
    errno_cache.id = "type.pdb.nested.cached-int";
    errno_cache.name = "PdbNestedType_4573";
    errno_cache.kind = core::DataTypeKind::structure;
    errno_cache.size = 8U;
    errno_cache.alignment = 4U;
    errno_cache.comment = "PDB nested declaration: __crt_cached_ptd_host::cached<int>";
    errno_cache.fields = {
        core::DataTypeField{.id = errno_cache.id + ".field._value",
                            .name = "_value",
                            .type_id = int4.id,
                            .offset = 0U,
                            .length = 4U,
                            .ordinal = 0U},
        core::DataTypeField{.id = errno_cache.id + ".field._valid",
                            .name = "_valid",
                            .type_id = boolean.id,
                            .offset = 4U,
                            .length = 1U,
                            .ordinal = 1U},
    };
    types.emplace(errno_cache.id, errno_cache);

    core::DataTypeDescriptor doserrno_cache;
    doserrno_cache.id = "type.pdb.nested.cached-uint";
    doserrno_cache.name = "PdbNestedType_4581";
    doserrno_cache.kind = core::DataTypeKind::structure;
    doserrno_cache.size = 8U;
    doserrno_cache.alignment = 4U;
    doserrno_cache.comment = "PDB nested declaration: __crt_cached_ptd_host::cached<unsigned long>";
    doserrno_cache.fields = {
        core::DataTypeField{.id = doserrno_cache.id + ".field._value",
                            .name = "_value",
                            .type_id = uint4.id,
                            .offset = 0U,
                            .length = 4U,
                            .ordinal = 0U},
        core::DataTypeField{.id = doserrno_cache.id + ".field._valid",
                            .name = "_valid",
                            .type_id = boolean.id,
                            .offset = 4U,
                            .length = 1U,
                            .ordinal = 1U},
    };
    types.emplace(doserrno_cache.id, doserrno_cache);

    core::DataTypeDescriptor host;
    host.id = "type.pdb.named.crt-cached-ptd-host";
    host.name = "__crt_cached_ptd_host";
    host.kind = core::DataTypeKind::structure;
    host.size = 64U;
    host.alignment = 8U;
    host.fields = {
        core::DataTypeField{.id = host.id + ".field._current_errno",
                            .name = "_current_errno",
                            .type_id = errno_cache.id,
                            .offset = 44U,
                            .length = 8U,
                            .ordinal = 0U},
        core::DataTypeField{.id = host.id + ".field._current_doserrno",
                            .name = "_current_doserrno",
                            .type_id = doserrno_cache.id,
                            .offset = 52U,
                            .length = 8U,
                            .ordinal = 1U},
    };
    types.emplace(host.id, host);

    core::DataTypeDescriptor host_pointer;
    host_pointer.id = "type.pdb.pointer.crt-cached-ptd-host";
    host_pointer.name = "PdbPointer";
    host_pointer.kind = core::DataTypeKind::pointer;
    host_pointer.size = 8U;
    host_pointer.alignment = 8U;
    host_pointer.element_type = host.id;
    types.emplace(host_pointer.id, host_pointer);

    const auto resolve = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("source-file.pdb.crt-cached-ptd-host", "types/pdb/__crt_cached_ptd_host_cce5a78de624.h", {host.id}, 0U),
        type_source_file("source-file.pdb.cached-int", "types/pdb/PdbNestedType_4573.h", {errno_cache.id}, 0U),
        type_source_file("source-file.pdb.cached-uint", "types/pdb/PdbNestedType_4581.h", {doserrno_cache.id}, 0U),
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {int4.id, uint4.id, boolean.id}, 0U),
    };
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .find_type = resolve,
        .source_type_spelling =
            [&resolve](std::string_view id) { return source::TypeRendering::source_spelling(id, resolve); },
        .source_type_declaration =
            [&resolve](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), resolve);
            },
    };

    const std::array<core::DataTypeDescriptor, 1> host_declaration{host};
    const auto host_header = source::GeneratedSourceTextBuilder::render_type_declarations(
        host_declaration, "types/pdb/__crt_cached_ptd_host_cce5a78de624.h", context);
    EXPECT_NE(host_header.find("struct alignas(8) " + source::TypeRendering::source_name(host) + " {"),
              std::string::npos)
        << host_header;
    EXPECT_NE(host_header.find("_current_errno"), std::string::npos) << host_header;
    EXPECT_NE(host_header.find("_current_doserrno"), std::string::npos) << host_header;
    EXPECT_NE(host_header.find("#include \"types/pdb/PdbNestedType_4573.h\""), std::string::npos) << host_header;
    EXPECT_NE(host_header.find("#include \"types/pdb/PdbNestedType_4581.h\""), std::string::npos) << host_header;

    core::FunctionSnapshot fclose_function;
    fclose_function.name = "_fclose_internal";
    core::FunctionSignature signature;
    signature.return_type = core::DataTypeId{int4.id};
    signature.calling_convention = {"__cdecl", "windows"};
    signature.parameters.push_back(
        core::FunctionParameter{.name = "param_2", .type = core::DataTypeId{host_pointer.id}, .ordinal = 0U});
    fclose_function.signature = signature;
    const std::string fclose_source{"int4 __cdecl _fclose_internal(" + source::TypeRendering::source_name(host) +
                                    "* param_2) { "
                                    "return param_2->_current_errno._value; }"};
    const auto fclose_header = source::GeneratedSourceTextBuilder::render_function_header(
        fclose_function, fclose_source, fclose_function.signature, context);
    EXPECT_NE(fclose_header.find("#include \"types/pdb/__crt_cached_ptd_host_cce5a78de624.h\""), std::string::npos)
        << fclose_header;
    EXPECT_NE(fclose_header.find(source::TypeRendering::source_name(host) + "* param_2"), std::string::npos)
        << fclose_header;
}
/// Verifies automatic and manual global order plus namespace grouping are owned by the physical generated file.
TEST(SourceMaterializationTypeRendering, AppliesGeneratedGlobalFileLayoutOrderAndNamespaceGrouping) {
    core::DataTypeDescriptor integer;
    integer.id = "type.uint4";
    integer.name = "uint4";
    integer.kind = core::DataTypeKind::unsigned_integer;
    integer.size = 4U;
    const std::map<std::string, core::DataTypeDescriptor, std::less<>> types{{integer.id, integer}};
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };
    const std::vector<core::GeneratedSourceFile> bindings{
        type_source_file("generated-source:types/builtins.h", "types/builtins.h", {integer.id}, 0U)};
    const source::GeneratedSourceTextContext context{
        .generated_source_files = bindings,
        .find_type = find_type,
        .source_type_spelling =
            [&find_type](std::string_view id) { return source::TypeRendering::source_spelling(id, find_type); },
        .source_type_declaration =
            [&find_type](std::string_view id, std::string declarator) {
                return source::TypeRendering::source_declaration(id, std::move(declarator), find_type);
            }};
    std::map<std::string, source::GeneratedGlobalSymbol> symbols;
    symbols.emplace("global.alpha",
                    source::GeneratedGlobalSymbol{"global.alpha", "alpha", integer.id, "ram", 0x1000U, 4U, "my_ns"});
    symbols.emplace("global.beta",
                    source::GeneratedGlobalSymbol{"global.beta", "beta", integer.id, "ram", 0x2000U, 4U, "my_ns"});
    symbols.emplace("global.zeta",
                    source::GeneratedGlobalSymbol{"global.zeta", "zeta", integer.id, "ram", 0x3000U, 4U, "other_ns"});
    core::GeneratedSourceFile layout;
    layout.id = "global-layout";
    layout.relative_path = "globals/custom.h";
    layout.kind = core::GeneratedSourceFileKind::header;
    layout.order_mode = core::GeneratedSourceOrderMode::automatic;
    layout.group_by_namespace = true;
    for (const auto& [id, unused] : symbols) {
        static_cast<void>(unused);
        layout.members.push_back(
            {core::GeneratedSourceEntityKind::global, id, core::GeneratedSourceEntityRole::declaration});
    }

    const auto automatic =
        source::GeneratedSourceTextBuilder::render_global_file(symbols, context, {}, {}, {}, &layout);
    EXPECT_NE(automatic.find("namespace my_ns {"), std::string::npos);
    EXPECT_EQ(automatic.find("namespace my_ns {"), automatic.rfind("namespace my_ns {"));
    EXPECT_LT(automatic.find("global id=\"global.alpha\""), automatic.find("global id=\"global.beta\""));
    EXPECT_LT(automatic.find("global id=\"global.beta\""), automatic.find("global id=\"global.zeta\""));
    EXPECT_NE(automatic.find("namespace other_ns {"), std::string::npos);

    std::map<std::string, source::GeneratedGlobalSymbol> nested_symbols;
    nested_symbols.emplace("global.entity", source::GeneratedGlobalSymbol{"global.entity", "entity_vftable", integer.id,
                                                                          "ram", 0x4000U, 4U, "engine::Entity"});
    nested_symbols.emplace("global.ped", source::GeneratedGlobalSymbol{"global.ped", "ped_vftable", integer.id, "ram",
                                                                       0x5000U, 4U, "engine::Ped"});
    nested_symbols.emplace("global.vehicle",
                           source::GeneratedGlobalSymbol{"global.vehicle", "vehicle_vftable", integer.id, "ram",
                                                         0x6000U, 4U, "engine::Vehicle"});
    auto nested_layout = layout;
    nested_layout.members = {
        {core::GeneratedSourceEntityKind::global, "global.entity", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::global, "global.ped", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::global, "global.vehicle", core::GeneratedSourceEntityRole::declaration},
    };
    const auto nested =
        source::GeneratedSourceTextBuilder::render_global_file(nested_symbols, context, {}, {}, {}, &nested_layout);
    const auto count_text = [](std::string_view text, std::string_view needle) {
        std::size_t count{};
        for (auto offset = text.find(needle); offset != std::string_view::npos;
             offset = text.find(needle, offset + needle.size()))
            ++count;
        return count;
    };
    EXPECT_EQ(count_text(nested, "namespace engine {"), 1U) << nested;
    EXPECT_EQ(count_text(nested, "} // namespace engine"), 1U) << nested;
    EXPECT_EQ(count_text(nested, "namespace Entity {"), 1U) << nested;
    EXPECT_EQ(count_text(nested, "namespace Ped {"), 1U) << nested;
    EXPECT_EQ(count_text(nested, "namespace Vehicle {"), 1U) << nested;
    EXPECT_EQ(nested.find("} // namespace engine\nnamespace engine {"), std::string::npos) << nested;

    layout.group_by_namespace = false;
    const auto adjacent_grouped =
        source::GeneratedSourceTextBuilder::render_global_file(symbols, context, {}, {}, {}, &layout);
    EXPECT_EQ(adjacent_grouped.find("namespace my_ns {"), adjacent_grouped.rfind("namespace my_ns {"))
        << adjacent_grouped;

    layout.order_mode = core::GeneratedSourceOrderMode::manual;
    layout.members = {
        {core::GeneratedSourceEntityKind::global, "global.beta", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::global, "global.zeta", core::GeneratedSourceEntityRole::declaration},
        {core::GeneratedSourceEntityKind::global, "global.alpha", core::GeneratedSourceEntityRole::declaration},
    };
    layout.group_by_namespace = true; // A stale Manual grouping option must not reorder declarations.
    const auto manual = source::GeneratedSourceTextBuilder::render_global_file(symbols, context, {}, {}, {}, &layout);
    EXPECT_LT(manual.find("global id=\"global.beta\""), manual.find("global id=\"global.alpha\""));
    EXPECT_LT(manual.find("global id=\"global.zeta\""), manual.find("global id=\"global.alpha\""));
}
/// Repairs a flattened member only when the parameter type graph identifies one unique nested aggregate path.
TEST(SourceMaterializationTypeRendering, QualifiesFlattenedNestedAggregateMembersInFunctionBodies) {
    std::map<std::string, core::DataTypeDescriptor, std::less<>> types;
    types.emplace("bits", core::DataTypeDescriptor{
                              .id = "bits",
                              .name = "Flags",
                              .kind = core::DataTypeKind::structure,
                              .fields = {core::DataTypeField{.id = "has-alignment",
                                                             .name = "HasAlignment",
                                                             .type_id = "type.uint1",
                                                             .offset = 0U,
                                                             .length = 1U,
                                                             .bit_offset = 2U,
                                                             .bit_size = 1U}}});
    types.emplace("storage", core::DataTypeDescriptor{
                                 .id = "storage",
                                 .name = "Storage",
                                 .kind = core::DataTypeKind::union_type,
                                 .fields = {core::DataTypeField{.id = "bits-member",
                                                                .name = "Bits",
                                                                .type_id = "bits",
                                                                .length = 4U},
                                            core::DataTypeField{.id = "cookie-offset",
                                                                .name = "CookieOffset",
                                                                .type_id = "type.int4",
                                                                .length = 4U}}});
    types.emplace("handler", core::DataTypeDescriptor{
                                .id = "handler",
                                .name = "HandlerData",
                                .kind = core::DataTypeKind::structure,
                                .fields = {core::DataTypeField{.id = "storage-member",
                                                               .name = "u",
                                                               .type_id = "storage",
                                                               .length = 4U}}});
    types.emplace("handler-pointer", core::DataTypeDescriptor{.id = "handler-pointer",
                                                               .name = "HandlerDataPointer",
                                                               .kind = core::DataTypeKind::pointer,
                                                               .element_type = "handler"});
    const auto find_type = [&types](std::string_view id) -> const core::DataTypeDescriptor* {
        const auto found = types.find(id);
        return found == types.end() ? nullptr : std::addressof(found->second);
    };

    core::FunctionSignature signature;
    signature.parameters.push_back(core::FunctionParameter{.name = "param_3",
                                                           .type = core::DataTypeId{"handler-pointer"}});
    core::FunctionSnapshot function;
    function.name = "inspect_handler";
    function.signature = signature;
    const std::string input =
        "void inspect_handler(HandlerData* param_3) {\n"
        "  if (param_3->HasAlignment != 0) { return; }\n"
        "  // Keep a textual example unchanged: param_3->HasAlignment\n"
        "}\n";
    const source::GeneratedSourceTextContext context{.find_type = find_type};

    const auto rendered = source::GeneratedSourceTextBuilder::render_function_definition(
        function, input, signature, context);

    EXPECT_NE(rendered.find("param_3->u.Bits.HasAlignment"), std::string::npos) << rendered;
    EXPECT_NE(rendered.find("// Keep a textual example unchanged: param_3->HasAlignment"), std::string::npos)
        << rendered;
    EXPECT_EQ(rendered.find("param_3->HasAlignment != 0"), std::string::npos) << rendered;

    const std::string already_rendered =
        "// <recode-function id=\"FUN_1\">\n"
        "namespace recovered {\n"
        "void inspect_handler(HandlerData* param_3) {\n"
        "  if (param_3->HasAlignment != 0) { return; }\n"
        "}\n"
        "}\n";
    const auto rewritten = source::GeneratedSourceTextBuilder::rewrite_nested_parameter_member_paths_in_function(
        already_rendered, signature, context);
    EXPECT_NE(rewritten.find("param_3->u.Bits.HasAlignment"), std::string::npos) << rewritten;
    EXPECT_NE(rewritten.find("namespace recovered"), std::string::npos) << rewritten;
}

} // namespace
} // namespace recode::services::source_materialization::tests
